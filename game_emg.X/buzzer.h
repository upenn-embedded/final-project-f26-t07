#ifndef BUZZER_H
#define BUZZER_H

#include <stdint.h>

// Timer2 TOP values, frequency = 16 MHz / (2 * 64 * (1 + top))
#define BUZZER_HIT_TOP 61  // about 2 kHz, short beep when the player loses health
#define BUZZER_END_TOP 124 // about 1 kHz, long beep when the game ends

void buzzer_init(void);
void buzzer_beep(uint8_t top, uint16_t duration_ms);
void buzzer_update(void);

#endif
