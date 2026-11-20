#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include "uart.h"
#include "emg.h"

// SRS-04: prints the new direction and how long it took after the input changed
void test_response_time(void) {
    int8_t input_dir = emg_get_raw_direction();
    int8_t output_dir = emg_get_direction();
    uint32_t change_time = emg_get_time_ms();

    printf("Change the inputs, each new direction is printed with its delay\r\n");
    while (1) {
        int8_t new_input = emg_get_raw_direction();
        if (new_input != input_dir) {
            input_dir = new_input;
            change_time = emg_get_time_ms();
        }

        int8_t new_output = emg_get_direction();
        if (new_output != output_dir) {
            output_dir = new_output;
            uint32_t delay = emg_get_time_ms() - change_time;
            printf("direction %d after %lu ms\r\n", output_dir, delay);
        }
    }
}

int main(void) {
    uart_init();
    emg_init();
    sei();

    emg_calibrate();
    test_response_time();
}
