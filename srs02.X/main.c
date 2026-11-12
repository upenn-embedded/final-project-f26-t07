#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include <stdlib.h>
#include "uart.h"

#define WINDOW 50 // average 50 samples, so one smoothed value every 50 ms

volatile uint32_t time_ms = 0;
volatile uint16_t raw_val = 0;
volatile uint16_t smooth_val = 0;
volatile uint8_t smooth_ready = 0;

// random noise from -40 to +39
int16_t get_noise(void) {
    int16_t noise = rand() % 80;
    return noise - 40;
}

// test signal: 2 s relaxed (410), then 2 s contracted (600), plus noise
uint16_t get_test_signal(void) {
    uint32_t period = time_ms / 2000;
    uint16_t level;
    if (period % 2 == 0) {
        level = 410;
    } else {
        level = 600;
    }
    int16_t noise = get_noise();
    return level + noise;
}

void timer1_init(void) {
    TCCR1A = 0;
    TCCR1B = (1 << WGM12) | (1 << CS11) | (1 << CS10); // CTC mode, prescaler 64
    OCR1A = 249; // 250 counts at 250 kHz = 1 ms
    TIMSK1 = (1 << OCIE1A);
}

ISR(TIMER1_COMPA_vect) {
    static uint32_t sum = 0;
    static uint8_t count = 0;

    time_ms++;
    raw_val = get_test_signal(); // will be replaced by the ADC reading
    sum += raw_val;
    count++;

    if (count == WINDOW) {
        smooth_val = sum / WINDOW;
        sum = 0;
        count = 0;
        smooth_ready = 1;
    }
}

int main(void) {
    uart_init();
    timer1_init();
    sei();

    printf("time_ms,raw,smooth\r\n");

    while (1) {
        if (smooth_ready) {
            cli();
            uint32_t time_copy = time_ms;
            uint16_t raw_copy = raw_val;
            uint16_t smooth_copy = smooth_val;
            smooth_ready = 0;
            sei();

            printf("%lu,%u,%u\r\n", time_copy, raw_copy, smooth_copy);
        }
    }
}
