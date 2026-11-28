#ifndef RIDE_HUD_H
#define RIDE_HUD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    RIDE_PROMPT_NONE,
    RIDE_PROMPT_RIDING,
    RIDE_PROMPT_HOLD,
    RIDE_PROMPT_LEGACY,
    RIDE_PROMPT_RIDING_READY,
    RIDE_PROMPT_HOLD_READY,
    RIDE_PROMPT_LEGACY_READY,
    RIDE_PROMPT_MOUNT,
} RidePrompt;

void init_ride_hud(uint32_t base);
void update_ride_hud(RidePrompt prompt);
void set_finisher_hud(float gauge, bool playing);

#endif
