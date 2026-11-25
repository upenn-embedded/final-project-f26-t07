#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include "uart.h"
#include "emg.h"

// which test runs after calibration:
// 1 = print both values and the direction every 100 ms (demo)
// 0 = print each new direction with its delay (SRS-04 response time)
#define SHOW_LIVE_VALUES 1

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

// debug: prints both smoothed values and the direction every 100 ms,
// to see why a held contraction is not detected
void test_live_values(void) {
    uint8_t count = 0;

    printf("Hold one arm, values are printed every 100 ms\r\n");
    while (1) {
        if (emg_has_new_value()) {
            count++;
            if (count == 2) {
                count = 0;
                uint16_t left_val = emg_get_left();
                uint16_t right_val = emg_get_right();
                int8_t direction = emg_get_direction();
                printf("L %u  R %u  dir %d\r\n", left_val, right_val, direction);
            }
        }
    }
}

int main(void) {
    uart_init();
    emg_init();
    sei();

    emg_calibrate();
    if (SHOW_LIVE_VALUES) {
        test_live_values();
    } else {
        test_response_time();
    }
}
