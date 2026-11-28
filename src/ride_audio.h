#ifndef RIDE_AUDIO_H
#define RIDE_AUDIO_H

#include <stdbool.h>
#include <stdint.h>

void load_ride_audio(uint32_t base);
void play_ride_impact(uint32_t base, uint32_t sound, bool wall, const float *point, uint32_t area);

#endif
