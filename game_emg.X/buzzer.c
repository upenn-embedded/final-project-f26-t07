#include <avr/io.h>

#include "buzzer.h"
#include "emg.h"

// the beep stops when the time in ms reaches this value
static uint32_t stop_time = 0;
static uint8_t playing = 0;

void buzzer_init(void) {
    // PD3 is OC2B, the Timer2 output pin that drives the buzzer
    DDRD |= (1 << PD3);
    PORTD &= ~(1 << PD3);

    // Timer2 stays off until the first beep
    TCCR2A = 0;
    TCCR2B = 0;
}

// starts a beep and returns at once, buzzer_update() stops it later
void buzzer_beep(uint8_t top, uint16_t duration_ms) {
    // CTC mode, Timer2 counts from 0 to OCR2A and then starts again
    OCR2A = top;
    // OC2B toggles each time Timer2 passes 0, so one period is two counts to TOP
    OCR2B = 0;
    TCNT2 = 0;
    TCCR2A = (1 << COM2B0) | (1 << WGM21);
    // prescaler 64: 16 MHz / 64 = 250 kHz timer clock
    TCCR2B = (1 << CS22);

    stop_time = emg_get_time_ms() + duration_ms;
    playing = 1;
}

// call often, turns the buzzer off when the beep time is over
void buzzer_update(void) {
    if (!playing) {
        return;
    }

    if (emg_get_time_ms() >= stop_time) {
        // stop Timer2, disconnect it from PD3 and leave the pin low
        TCCR2B = 0;
        TCCR2A = 0;
        PORTD &= ~(1 << PD3);
        playing = 0;
    }
}
