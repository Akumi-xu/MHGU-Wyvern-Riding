#include "ride_audio.h"
#include "ride_config.h"

#define READ(type, at) (*(volatile type *)(uintptr_t)(at))

extern void *fopen(const char *, const char *);
extern int fclose(void *);
extern void forge_log(int, const char *, ...);

enum {
    RESOURCE_MANAGER = 0x2126a64, ARC_TYPE = 0x2124df0, REQUEST_VTABLE = 0x1794210,
    RESOURCE_FLAGS = 0x50, ARC_CHILDREN = 0x64, ARC_CHILD_COUNT = 0x68,
    RESOURCE_LOADED = 1, RESOURCE_FAILED = 0x50,
    HIT_VARIANTS = 3, WALL_REQUEST = HIT_VARIANTS,
    REQUEST_COUNT = 0x68, REQUEST_ROWS = 0x6c, REQUEST_SIZE = 132,
    REQUEST_LEVEL = 36, REQUEST_AUX_LEVEL = 40,
};

typedef uint32_t (*LoadArchiveFn)(uint32_t, uint32_t, const char *, uint32_t);
typedef void (*LocalRequestFn)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
typedef void (*CommonRequestFn)(uint32_t, uint32_t, const float *, uint32_t);

static uint32_t archive, request_bank;
static bool unavailable;
static unsigned next_hit;

void load_ride_audio(uint32_t base)
{
    if (request_bank || unavailable)
        return;
    if (!archive) {
        uint32_t manager = READ(uint32_t, base + RESOURCE_MANAGER);
        if (!manager)
            return;
        void *file = fopen("app:/nativeNX/arc/forge/ride_audio.arc", "rb");
        if (!file) {
            unavailable = true;
            return;
        }
        fclose(file);
        uint32_t vtable = READ(uint32_t, manager);
        LoadArchiveFn load = (LoadArchiveFn)(uintptr_t)READ(uint32_t, vtable + 0x30);
        archive = load(manager, base + ARC_TYPE, "arc/forge/ride_audio", 1);
        if (!archive) {
            unavailable = true;
            return;
        }
    }
    uint8_t flags = READ(uint8_t, archive + RESOURCE_FLAGS);
    if (flags & RESOURCE_FAILED) {
        unavailable = true;
        forge_log(2, "[rathian-ride] Rise impact archive unavailable");
        return;
    }
    if (!(flags & RESOURCE_LOADED))
        return;
    uint32_t children = READ(uint32_t, archive + ARC_CHILDREN);
    uint32_t count = READ(uint32_t, archive + ARC_CHILD_COUNT);
    if (!children || count != HIT_VARIANTS + 3) {
        unavailable = true;
        return;
    }
    uint32_t bank = 0;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t child = READ(uint32_t, children + 4 * i);
        if (!child)
            return;
        flags = READ(uint8_t, child + RESOURCE_FLAGS);
        if (flags & RESOURCE_FAILED) {
            unavailable = true;
            return;
        }
        if (!(flags & RESOURCE_LOADED))
            return;
        if (READ(uint32_t, child) == base + REQUEST_VTABLE)
            bank = child;
    }
    uint32_t rows = bank ? READ(uint32_t, bank + REQUEST_ROWS) : 0;
    if (!rows || READ(uint32_t, bank + REQUEST_COUNT) != HIT_VARIANTS + 1) {
        unavailable = true;
        return;
    }
    for (uint32_t i = 0; i <= WALL_REQUEST; ++i) {
        if (READ(uint16_t, rows + REQUEST_SIZE * i) != i) {
            unavailable = true;
            return;
        }
    }
    for (uint32_t i = 0; i <= WALL_REQUEST; ++i) {
        uint32_t row = rows + REQUEST_SIZE * i;
        float gain = i == WALL_REQUEST ? ride_config.wall_impact_gain_db : ride_config.hit_impact_gain_db;
        READ(float, row + REQUEST_LEVEL) += gain;
        READ(float, row + REQUEST_AUX_LEVEL) += gain;
    }
    request_bank = bank;
    forge_log(1, "[rathian-ride] Rise impact bank ready (%08x)", bank);
}

void play_ride_impact(uint32_t base, uint32_t sound, bool wall, const float *point, uint32_t area)
{
    if (request_bank) {
        unsigned request = wall ? WALL_REQUEST : next_hit;
        if (!wall)
            next_hit = (next_hit + 1) % HIT_VARIANTS;
        // The rider's confirmation cue uses GU's non-positional SE path.
        ((LocalRequestFn)(base + 0x4ee900))(sound, 4, request_bank, request, 0, 0);
        forge_log(0, "[rathian-ride] Rise %s sound %d", wall ? "wall" : "hit", request);
    } else {
        ((CommonRequestFn)(base + 0x4ef098))(sound, wall ? 244 : 130, point, area);
        forge_log(0, "[rathian-ride] GU %s sound fallback", wall ? "wall" : "hit");
    }
}
