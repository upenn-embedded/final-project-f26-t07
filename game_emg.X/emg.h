#ifndef EMG_H
#define EMG_H

#include <stdint.h>

#define DIR_LEFT -1
#define DIR_STOP 0
#define DIR_RIGHT 1

void emg_init(void);
void emg_calibrate(void);
uint8_t emg_has_new_value(void);
uint16_t emg_get_left(void);
uint16_t emg_get_right(void);
int8_t emg_get_direction(void);
int8_t emg_get_raw_direction(void);
uint32_t emg_get_time_ms(void);

// calibration steps, so main.c can show each step on the LCD
void emg_wait_for_button(void);
uint16_t emg_measure_average(uint8_t channel);
uint8_t emg_set_threshold(uint8_t channel, uint16_t relaxed, uint16_t contracted);

#endif
