#ifndef NEOPIXEL_H
#define NEOPIXEL_H

#include <stdbool.h>
#include <stdint.h>

void neopixel_init(void);
void neopixel_update_clock(void);
void neopixel_update_audio_rate(uint32_t sample_rate);
bool neopix_rgb(uint8_t red, uint8_t green, uint8_t blue);

#endif
