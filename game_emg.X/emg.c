#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdio.h>
#include "emg.h"

#define WINDOW 50 // 50 samples per average, one smoothed value every 50 ms
#define CAL_COUNT 20 // 20 smoothed values = 1 s of recording
#define MIN_DIFF 20 // contracted must be at least this much above relaxed

// button: SW0 on the Xplained Mini
#define BUTTON_DDR DDRB
#define BUTTON_PORT PORTB
#define BUTTON_PINS PINB
#define BUTTON_BIT PB7

volatile uint32_t time_ms = 0;
volatile uint16_t raw_left = 0;
volatile uint16_t raw_right = 0;
volatile uint16_t smooth_left = 0;
volatile uint16_t smooth_right = 0;
volatile uint8_t smooth_ready = 0;

uint16_t threshold_left = 0;
uint16_t threshold_right = 0;
// a side that is on only turns off again below its release level
uint16_t release_left = 0;
uint16_t release_right = 0;
// whether each side currently counts as contracted
uint8_t left_active = 0;
uint8_t right_active = 0;

uint16_t adc_read(uint8_t channel) {
    ADMUX = (1 << REFS0) | channel; // AVcc reference
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) {
    }
    return ADC;
}

void emg_init(void) {
    // ADC: prescaler 128, 125 kHz ADC clock
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
    DIDR0 = (1 << ADC0D) | (1 << ADC1D);

    // Timer1: CTC, prescaler 64, 250 counts = 1 ms
    TCCR1A = 0;
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10);
    OCR1A = 249;
    TIMSK1 = (1 << OCIE1A);

    DDRD |= (1 << PD4); // PD4 pulse on every sample, for the oscilloscope

    BUTTON_DDR &= ~(1 << BUTTON_BIT);
    BUTTON_PORT |= (1 << BUTTON_BIT); // pull-up, pressed reads 0
}

ISR(TIMER1_COMPA_vect) {
    static uint32_t sum_left = 0;
    static uint32_t sum_right = 0;
    static uint8_t count = 0;

    PORTD |= (1 << PD4);
    uint16_t left_val = adc_read(0);
    uint16_t right_val = adc_read(1);
    PORTD &= ~(1 << PD4);

    time_ms++;
    raw_left = left_val;
    raw_right = right_val;
    sum_left += left_val;
    sum_right += right_val;
    count++;

    if (count == WINDOW) {
        smooth_left = sum_left / WINDOW;
        smooth_right = sum_right / WINDOW;
        sum_left = 0;
        sum_right = 0;
        count = 0;
        smooth_ready = 1;
    }
}

uint8_t emg_has_new_value(void) {
    if (smooth_ready) {
        smooth_ready = 0;
        return 1;
    }
    return 0;
}

uint16_t emg_get_left(void) {
    cli();
    uint16_t value = smooth_left;
    sei();
    return value;
}

uint16_t emg_get_right(void) {
    cli();
    uint16_t value = smooth_right;
    sei();
    return value;
}

uint32_t emg_get_time_ms(void) {
    cli();
    uint32_t value = time_ms;
    sei();
    return value;
}

void emg_wait_for_button(void) {
    while (BUTTON_PINS & (1 << BUTTON_BIT)) {
    }
    _delay_ms(50);
    while (!(BUTTON_PINS & (1 << BUTTON_BIT))) {
    }
    _delay_ms(50);
}

void countdown(void) {
    printf("3\r\n");
    _delay_ms(1000);
    printf("2\r\n");
    _delay_ms(1000);
    printf("1\r\n");
    _delay_ms(1000);
}

// average of 1 s of smoothed values, channel 0 is left, 1 is right
uint16_t emg_measure_average(uint8_t channel) {
    uint32_t sum = 0;
    uint8_t count = 0;
    smooth_ready = 0;

    while (count < CAL_COUNT) {
        if (emg_has_new_value()) {
            uint16_t value;
            if (channel == 0) {
                value = emg_get_left();
            } else {
                value = emg_get_right();
            }
            sum += value;
            count++;
        }
    }
    return sum / CAL_COUNT;
}

// sets the threshold and release level of one arm, channel 0 is left, 1 is right,
// returns 0 if relaxed and contracted are too close and the arm has to be measured again
uint8_t emg_set_threshold(uint8_t channel, uint16_t relaxed, uint16_t contracted) {
    if (contracted <= relaxed + MIN_DIFF) {
        return 0;
    }

    uint16_t diff = contracted - relaxed;
    // turn on a quarter of the way up from relaxed, so a light contraction counts
    uint16_t threshold = relaxed + diff / 4;
    // turn off only an eighth of the way up, so small dips while holding do not count
    uint16_t release = relaxed + diff / 8;

    if (channel == 0) {
        threshold_left = threshold;
        release_left = release;
    } else {
        threshold_right = threshold;
        release_right = release;
    }
    return 1;
}

// calibrates one arm over UART, repeats until the two levels are far enough apart
void calibrate_arm(uint8_t channel, const char *arm) {
    while (1) {
        printf("%s RELAX\r\n", arm);
        countdown();
        uint16_t relaxed = emg_measure_average(channel);

        printf("%s CONTRACT\r\n", arm);
        countdown();
        uint16_t contracted = emg_measure_average(channel);

        printf("relaxed %u, contracted %u\r\n", relaxed, contracted);

        if (emg_set_threshold(channel, relaxed, contracted)) {
            return;
        }
        printf("Try again\r\n");
    }
}

// UART only version, the game uses the LCD version in main.c
void emg_calibrate(void) {
    printf("Press button to calibrate\r\n");
    emg_wait_for_button();

    calibrate_arm(0, "LEFT");
    calibrate_arm(1, "RIGHT");

    printf("L: %u, R: %u\r\n", threshold_left, threshold_right);
    printf("Press button to start\r\n");
    emg_wait_for_button();
}

// left only is LEFT, right only is RIGHT, both or neither is STOP
int8_t direction_from(uint16_t left_val, uint16_t right_val) {
    uint8_t left_on = 0;
    uint8_t right_on = 0;

    if (left_val > threshold_left) {
        left_on = 1;
    }
    if (right_val > threshold_right) {
        right_on = 1;
    }

    if (left_on && !right_on) {
        return DIR_LEFT;
    }
    if (right_on && !left_on) {
        return DIR_RIGHT;
    }
    return DIR_STOP;
}

// a side turns on above its threshold and turns off below its release level,
// in between it keeps its current state
uint8_t update_active(uint8_t active, uint16_t value, uint16_t threshold, uint16_t release) {
    if (active) {
        if (value < release) {
            return 0;
        }
        return 1;
    }
    if (value > threshold) {
        return 1;
    }
    return 0;
}

// direction from the smoothed values with hysteresis, this is what the game uses
int8_t emg_get_direction(void) {
    uint16_t left_val = emg_get_left();
    uint16_t right_val = emg_get_right();
    left_active = update_active(left_active, left_val, threshold_left, release_left);
    right_active = update_active(right_active, right_val, threshold_right, release_right);

    if (left_active && !right_active) {
        return DIR_LEFT;
    }
    if (right_active && !left_active) {
        return DIR_RIGHT;
    }
    return DIR_STOP;
}

// direction from the latest raw samples, only used to time the response
int8_t emg_get_raw_direction(void) {
    cli();
    uint16_t left_val = raw_left;
    uint16_t right_val = raw_right;
    sei();
    int8_t direction = direction_from(left_val, right_val);
    return direction;
}
