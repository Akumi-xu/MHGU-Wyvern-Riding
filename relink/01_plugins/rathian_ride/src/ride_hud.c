#include "ride_hud.h"
#include "ride_config.h"

#include <stdbool.h>

#define READ(type, address) (*(volatile type *)(uintptr_t)(address))

typedef struct { void *target, *replacement, *trampoline, *context; void **context_cell; bool has_context; } Hook;
extern Hook forge_hook_create(void *, void *, void **);
extern void forge_log(int, const char *, ...);

typedef const char *(*MessageFn)(uint32_t, int32_t, int32_t, uint32_t);
typedef uint32_t (*FindUIFn)(uint32_t, uint32_t);
typedef int32_t (*QueueNoticeFn)(uint32_t, uint32_t, uint32_t);

typedef struct { float x, y; } Vec2;
typedef struct { uint32_t id, flags; Vec2 pos, size; } Viewport;
extern const Viewport *igGetMainViewport(void);
extern void *igGetFont(void);
extern void *igGetForegroundDrawList_Nil(void);
extern void ImDrawList_AddRectFilled(void *, Vec2, Vec2, uint32_t, float, uint32_t);
extern void ImDrawList_AddText_Vec2(void *, Vec2, uint32_t, const char *, const char *);
extern void ImDrawList_AddText_FontPtr(void *, void *, float, Vec2, uint32_t,
                                       const char *, const char *, float, const void *);
extern void ImDrawList_AddCircleFilled(void *, Vec2, float, uint32_t, int);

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
#define FINISHER_READY "<ICON PAD_R>+<ICON PAD_X> 御龙绝技"

static const char *const labels[] = {
    "",
    "<ICON ANALOG> 移动   " RIDE_CAMERA "\n" RIDE_ATTACKS,
    HOLD_MOVE "   " RIDE_CAMERA "\n" RIDE_ATTACKS,
    HOLD_MOVE "\n" RIDE_ATTACKS,
    FINISHER_READY "   " RIDE_CAMERA "\n" RIDE_ATTACKS,
    FINISHER_READY "   " HOLD_MOVE "\n" RIDE_ATTACKS,
    FINISHER_READY "   " HOLD_MOVE "\n" RIDE_ATTACKS,
};

static MessageFn original_message;
static uint32_t main_base;
static uint32_t panel;
static int32_t guide_id = -1;
static RidePrompt shown;
static uint32_t moved_node;
static float original_transform[3], applied_transform[3];
static float finisher_gauge = -1.0f;
static bool finisher_playing;
static bool mount_prompt_visible;

void set_finisher_hud(float gauge, bool playing)
{
    finisher_gauge = gauge;
    finisher_playing = playing;
}

__attribute__((visibility("default"))) void forge_onImGuiFreeRender(void)
{
    if (!mount_prompt_visible && finisher_gauge < 0.0f)
        return;
    const Viewport *view = igGetMainViewport();
    if (!view || view->size.x < 100.0f || view->size.y < 100.0f)
        return;
    void *draw = igGetForegroundDrawList_Nil();
    if (!draw)
        return;
    float scale = view->size.y / 720.0f;
    if (mount_prompt_visible) {
        float x = view->pos.x + view->size.x * 0.5f;
        float y = view->pos.y + view->size.y * 0.68f;
        void *font = igGetFont();
        ImDrawList_AddRectFilled(draw, (Vec2){x - 43.0f * scale, y - 20.0f * scale},
            (Vec2){x + 43.0f * scale, y + 20.0f * scale}, 0xe622201c, 5.0f * scale, 0);
        ImDrawList_AddCircleFilled(draw, (Vec2){x - 27.0f * scale, y}, 11.5f * scale, 0xfff7ecdb, 0);
        ImDrawList_AddText_FontPtr(draw, font, 19.0f * scale,
            (Vec2){x - 33.0f * scale, y - 9.5f * scale}, 0xff21201f, "A", 0, 0.0f, 0);
        ImDrawList_AddText_FontPtr(draw, font, 28.0f * scale,
            (Vec2){x - 9.0f * scale, y - 14.0f * scale}, 0xfff7ecdb, "御龙", 0, 0.0f, 0);
    }
    if (finisher_gauge < 0.0f)
        return;
    float width = 150.0f * scale;
    float x = view->pos.x + view->size.x * 0.065f;
    float y = view->pos.y + view->size.y * 0.87f;
    bool ready = finisher_gauge >= 100.0f;
    uint32_t color = (ready || finisher_playing) ? 0xff59ccff : 0xffcbb151;
    const char *label = finisher_playing ? "御龙绝技释放中" : "御龙绝技";
    ImDrawList_AddText_Vec2(draw, (Vec2){x, y}, 0xff171717, label, 0);
    ImDrawList_AddText_Vec2(draw, (Vec2){x - 1.0f, y - 1.0f}, 0xfff7ecdb, label, 0);
    y += 23.0f * scale;
    ImDrawList_AddRectFilled(draw, (Vec2){x, y}, (Vec2){x + width, y + 8.0f * scale}, 0xd921201e, 2.0f, 0);
    if (finisher_gauge > 0.0f)
        ImDrawList_AddRectFilled(draw, (Vec2){x + 1.0f, y + 1.0f},
            (Vec2){x + 1.0f + (width - 2.0f) * finisher_gauge / 100.0f, y + 8.0f * scale - 1.0f}, color, 2.0f, 0);
}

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
    // The interaction label is frame driven. Do not enqueue a quest notice.
    mount_prompt_visible = prompt == RIDE_PROMPT_MOUNT && ride_config.show_prompts >= 1.0f;
    if (prompt == RIDE_PROMPT_MOUNT)
        prompt = RIDE_PROMPT_NONE;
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
    position_ride_guide(info, owns_notice && shown >= RIDE_PROMPT_RIDING && shown <= RIDE_PROMPT_LEGACY_READY);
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
