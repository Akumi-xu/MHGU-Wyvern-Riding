#ifndef RIDE_HUD_H
#define RIDE_HUD_H

#include <stdint.h>

typedef enum {
    RIDE_PROMPT_NONE,
    RIDE_PROMPT_RIDING,
    RIDE_PROMPT_HOLD,
    RIDE_PROMPT_LEGACY,
    RIDE_PROMPT_NEARBY,
    RIDE_PROMPT_MOUNT,
} RidePrompt;

void init_ride_hud(uint32_t base);
void update_ride_hud(RidePrompt prompt);

#endif
