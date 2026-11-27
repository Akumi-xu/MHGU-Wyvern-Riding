#include "ride_hud.h"

#include <stdbool.h>

#define READ(type, address) (*(volatile type *)(uintptr_t)(address))

typedef struct { void *target, *replacement, *trampoline, *context; void **context_cell; bool has_context; } Hook;
extern Hook forge_hook_create(void *, void *, void **);
extern void forge_log(int, const char *, ...);

typedef const char *(*MessageFn)(uint32_t, int32_t, int32_t, uint32_t);
typedef uint32_t (*FindUIFn)(uint32_t, uint32_t);
typedef int32_t (*QueueNoticeFn)(uint32_t, uint32_t, uint32_t);

enum {
    UI_MANAGER = 0x1899458, INFO_WINDOW = 1,
    INFO_GUI = 0x24, GUI_ROOT_NODES = 0xf8, GUI_ROOT_COUNT = 0x298,
    NODE_FLAGS = 0x54, NODE_Y = 0x94, NODE_SCALE_X = 0xa0, NODE_SCALE_Y = 0xa4,
    NODE_TRANSFORM_DIRTY = 0x10000,
    INFO_STATE = 76, INFO_PHASE = 80, INFO_TICKS = 84, INFO_DEFAULT_TICKS = 100,
    INFO_CURRENT = 112, INFO_QUEUE_LENGTH = 5832, NOTICE_ID = 8,
    GUIDE_ID_BASE = 0xffe0,
};

static const float riding_guide_scale = 0.82f;
static const float riding_guide_y_offset = 320.0f;

#define RIDE_ATTACKS "<ICON PAD_X> 主攻击   <ICON PAD_Y> 副攻击   <ICON PAD_ZR> 冲撞   <ICON PAD_B> 下马"
#define RIDE_CAMERA "<ICON ANALOG_RS> 环顾   <ICON PAD_L> 镜头回正"
#define HOLD_MOVE "<ICON PAD_R>+<ICON ANALOG> 移动"

static const char *const labels[] = {
    "",
    "<ICON ANALOG> 移动   " RIDE_CAMERA "\n" RIDE_ATTACKS,
    HOLD_MOVE "   " RIDE_CAMERA "\n" RIDE_ATTACKS,
    HOLD_MOVE "\n" RIDE_ATTACKS,
    "<ICON PAD_A> 靠近后御龙",
    "<ICON PAD_A> 御龙",
};

static MessageFn original_message;
static uint32_t main_base;
static uint32_t panel;
static int32_t guide_id = -1;
static RidePrompt shown;
static uint32_t moved_node;
static float original_transform[3], applied_transform[3];

static void position_ride_guide(uint32_t info, bool compact)
{
    if (!compact && !moved_node)
        return;
    uint32_t gui = READ(uint32_t, info + INFO_GUI);
    uint32_t nodes = gui ? READ(uint32_t, gui + GUI_ROOT_NODES) : 0;
    uint32_t root = nodes && READ(uint32_t, gui + GUI_ROOT_COUNT) ? READ(uint32_t, nodes) : 0;
    if (moved_node != root)
        moved_node = 0;
    if (!root || (!compact && !moved_node))
        return;

    const uint32_t fields[] = {NODE_Y, NODE_SCALE_X, NODE_SCALE_Y};
    bool changed = false;
    for (uint32_t i = 0; i < 3; ++i) {
        float current = READ(float, root + fields[i]);
        // Keep native animation updates and restore the last unmodified transform.
        if (!moved_node || current != applied_transform[i])
            original_transform[i] = current;
        float original = original_transform[i];
        float next = original;
        if (compact)
            next = i == 0 ? original + riding_guide_y_offset : original * riding_guide_scale;
        applied_transform[i] = next;
        if (current != next) {
            READ(float, root + fields[i]) = next;
            changed = true;
        }
    }
    if (changed)
        READ(uint32_t, root + NODE_FLAGS) |= NODE_TRANSFORM_DIRTY;
    moved_node = compact ? root : 0;
}

static const char *game_message(uint32_t messages, int32_t layer, int32_t bank, uint32_t index)
{
    if (layer == 2 && bank == 2 && index > GUIDE_ID_BASE
            && index < GUIDE_ID_BASE + sizeof(labels) / sizeof(labels[0]))
        return labels[index - GUIDE_ID_BASE];
    return original_message(messages, layer, bank, index);
}

void init_ride_hud(uint32_t base)
{
    uint32_t message_entry = READ(uint32_t, base + 0x55bac0);
    // Forge chains Free Transmog's text detour through original_message.
    if ((message_entry != 0xe92d4070 && message_entry != 0xe51ff004)
            || READ(uint32_t, base + 0x65dd68) != 0xe92d4070) {
        forge_log(2, "[rathian-ride] native prompt unavailable: unsupported UI code");
        return;
    }
    forge_hook_create((void *)(base + 0x55bac0), game_message, (void **)&original_message);
    if (original_message)
        main_base = base;
}

void update_ride_hud(RidePrompt prompt)
{
    if (!main_base || (prompt == RIDE_PROMPT_NONE && guide_id < 0))
        return;
    FindUIFn scene_ui = (FindUIFn)(main_base + 0x55d2b4);
    FindUIFn ui_layer = (FindUIFn)(main_base + 0x65cb3c);
    uint32_t manager = READ(uint32_t, main_base + UI_MANAGER);
    uint32_t scene = manager ? scene_ui(manager, 0) : 0;
    uint32_t info = scene ? ui_layer(scene, INFO_WINDOW) : 0;
    if (panel != info) {
        panel = info;
        guide_id = -1;
        moved_node = 0;
    }
    if (!info)
        return;
    uint32_t current = READ(uint32_t, info + INFO_CURRENT);
    uint32_t queued = READ(uint32_t, info + INFO_QUEUE_LENGTH);
    bool owns_notice = guide_id >= 0 && current && READ(int32_t, current + NOTICE_ID) == guide_id;
    position_ride_guide(info, owns_notice && shown >= RIDE_PROMPT_RIDING && shown <= RIDE_PROMPT_LEGACY);
    if (owns_notice) {
        if (READ(uint32_t, info + INFO_PHASE) == 1) {
            // Keep the native panel open while it is ours. Yield to real quest notices.
            READ(float, info + INFO_TICKS) = (prompt == shown && !queued)
                ? READ(float, info + INFO_DEFAULT_TICKS) : 0.0f;
        }
        return;
    }
    if (!current && !queued && READ(uint32_t, info + INFO_STATE) == 1) {
        guide_id = -1;
        if (prompt != RIDE_PROMPT_NONE) {
            QueueNoticeFn queue = (QueueNoticeFn)(main_base + 0x65dd68);
            guide_id = queue(1, GUIDE_ID_BASE + prompt, 0);
            if (guide_id >= 0)
                shown = prompt;
        }
    }
}
