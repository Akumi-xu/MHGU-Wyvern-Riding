#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ride_actions.h"
#include "ride_config.h"
#include "ride_hud.h"

typedef struct { uint16_t major, minor, patch; char name[64]; } PluginInitParam;
typedef struct { void *target, *replacement, *trampoline, *context; void **context_cell; bool has_context; } Hook;
extern uint32_t forge_mem_getMainTextAddr(void);
extern Hook forge_hook_create(void *, void *, void **);
extern bool forge_input_isDown(uint32_t);
extern void forge_input_getStickL(float *, float *);
extern void forge_input_getStickR(float *, float *);
extern void forge_log(int, const char *, ...);

#define EXPORT __attribute__((visibility("default")))
#define READ(type, at) (*(volatile type *)(uintptr_t)(at))

enum {
    ENEMY_MANAGER = 0x1851fe0, PLAYER_MANAGER = 0x1885b58, NETWORK = 0x18843f0,
    COLLISION_MANAGER = 0x1857830, SOUND_MANAGER = 0x1896f5c,
    COMMON_HIT_PEL = 0x2834, COMMON_HIT_PTS = 0x2838,
    AREA = 0x188ca48, QUEST = 0x188ad90, STAGE = 0x18977a0,
    PLAYER_GROUP = 0x2506, PLAYER_ACTION = 0x250a,
    PLAYER_ATTACHED = 0x3274, PLAYER_RIDE_ID = 0x327c, PLAYER_STRUGGLE = 0x3284,
    PLAYER_RIDE_REACTION = 0x3288, MOUNTED_IDLE = 37,
    DISMOUNT_GROUP = 4, DISMOUNT_ACTION = 12,
    MOUNT_CHAIN_IDLE = 1043, MOUNT_CHAIN_BRACE = 1044, MOUNT_CHAIN_REACTION = 1045,
    EMPTY_MOVE_CHAIN = 9999,
    PLAYER_AIR_FLAGS = 0x2514, PLAYER_AIRBORNE = 0x400, PLAYER_SLOT = 0x1051,
    PLAYER_FLOOR_Y = 0x10f0, PLAYER_EQUIPMENT = 0x13c4, EQUIPMENT_WEAPON_TYPE = 0x4d4,
    ENEMY_STATUS = 0x1428, ENEMY_ID = 0x1b6, ENEMY_SPECIES = 0xb5f4,
    ENEMY_SUBSPECIES = 0xb5f5, ENEMY_ACTION = 0x73e0, ENEMY_HP = 0x17b0, ROOT_MOTION_SCALE = 47088,
    ACTOR_AREA = 0x1054, ENEMY_RIDE_READY = 30086,
    NATIVE_CHARGE_ACTION = 0x0007, IDLE_ACTION = 0x0001, WALL_TOPPLE_ACTION = 0xbd0a,
    BUTTON_A = 0, BUTTON_B = 1, BUTTON_X = 2, BUTTON_Y = 3, BUTTON_L = 6, BUTTON_R = 7, BUTTON_ZR = 9,
    CAMERA_MANAGER = 0x184d750, CAMERA_ACTIVE = 0x54, CAMERA_FOLLOW_ACTOR = 0x85c,
    CAMERA_FOV = 0x3c, CAMERA_EYE = 0x40, CAMERA_TARGET = 0x60, CAMERA_MOUNT_MODE = 0x470,
    ENEMY_ACTION_PHASE = 417, MOUNT_PENDING = 1244, MOUNT_THRESHOLD = 23964,
    ANIMATION_ID = 0x4b4, ANIMATION_FLAGS = 0x4b6, ANIMATION_FRAME = 0x500,
    ACTOR_FRAME_DELTA = 0x1c,
    ATTACK_ACTOR = 0x0c, ATTACK_ACTOR_KIND = 0x10, ATTACK_KIND = 0x6d,
    ATTACK_SHOOTER_KIND = 0x6e, ATTACK_SHOOTER = 0x70,
    MONSTER_ACTOR_KIND = 1, MONSTER_ATTACK_KIND = 2, HUNTER_ATTACK_KIND = 1,
    PROJECTILE_ACTOR_KIND = 2, SHELL_SETUP = 0x136c,
    BULLET_VTABLE = 0x1760820, ARROW_VTABLE = 0x1761870,
    ATTACK_POWER = 56, ATTACK_TYPE = 58, ATTACK_FLAGS = 64,
    ENEMY_SLOTS = 10, ENEMY_LOADED = 46585, ENEMY_COLLIDABLE = 30290,
    HURT_ENABLED = 416, HURT_PENDING = 1092, HURT_YAW = 1158, HURT_INVULNERABLE = 1452,
    BODY_RECORD_SIZE = 44,
    ENEMY_MOUNT_TIMER = 30092, ENEMY_MOUNT_LOCK = 30081, MOUNT_OWNER = 564,
    MOUNT_WAIT_GROUND = 0xbb0a, MOUNT_WAIT_AIR = 0xbf0a,
    MOUNT_WAIT_TICKS = 444,
    MOUNT_BUFFER_FRAMES = 24, RELAY_PREP_FRAMES = 480,
};

typedef uint32_t (*ActionFn)(uint32_t, uint32_t, uint32_t, uint32_t);
typedef void (*MoveChainFn)(uint32_t, uint32_t, int32_t);
typedef uint32_t (*ActorFn)(uint32_t);
typedef uint32_t (*CameraCollisionFn)(uint32_t, uint32_t, float *, float *);
typedef uint32_t (*TerrainRayFn)(uint32_t, const float *, const float *, uint32_t,
                                 float *, float *, uint32_t, uint32_t);
typedef uint32_t (*QuestFn)(uint32_t, uint32_t, uint32_t);
typedef uint32_t (*MonsterHitFn)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
typedef uint32_t (*HunterHitFn)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
typedef int32_t (*DamageFn)(uint32_t, uint32_t, int32_t, uint32_t);
typedef uint32_t (*MountBuildupFn)(uint32_t, const void *, int16_t, uint32_t);
typedef float (__attribute__((pcs("aapcs-vfp"))) *JumpPointsFn)(uint32_t, uint32_t);
typedef uint32_t (*SkillFn)(uint32_t, uint32_t);
typedef uint32_t (*BodyTransformFn)(uint32_t, uint32_t, const void *, void *);
typedef uint32_t (*BodyContactFn)(const void *, const void *, void *);
typedef void (*EffectRequestFn)(void *);
typedef uint32_t (*HitEffectFn)(uint32_t, uint32_t, uint32_t, void *, uint32_t);
typedef void (*HitSoundFn)(uint32_t, uint32_t, const float *, uint32_t);

typedef struct {
    _Alignas(16) float a[4], b[4];
    float radius;
} BodyShape;

typedef struct {
    uint16_t bone_a, bone_b, shape, flags;
    float radius;
    _Alignas(16) float a[4], b[4];
    uint32_t use_actor_scale;
    float scale;
} BodyTransform;

_Static_assert(offsetof(BodyShape, radius) == 32, "GU world body layout");
_Static_assert(offsetof(BodyTransform, a) == 16 && offsetof(BodyTransform, scale) == 52,
               "GU body transform layout");

typedef struct {
    uint32_t target;
    bool damaged;
} HunterHit;

typedef struct {
    uint32_t target;
    int32_t bonus;
    bool ram, damaged;
} MountedHit;

typedef struct {
    uint32_t actor, status;
    uint16_t id;
    float fraction;
} BuildupRemainder;

typedef struct {
    uint32_t camera;
    float yaw, pitch, drive_yaw;
    float target[3], offset[3], fov;
    int32_t wall_side;
} RideView;

typedef struct {
    uint32_t actor, status, player;
    uint16_t id;
    float prep_ticks;
    bool armed;
    bool was_ready;
} MountRelay;

typedef struct {
    uint32_t actor, status;
    uint16_t id, action;
} MountWindow;

#define DEGREES_TO_RADIANS 0.01745329252f
#define ANGLE_TO_HEADING 10430.37835f
#define PI 3.14159265359f

static uint32_t main_base;
static uint32_t rider;
static uint32_t mount;
static uint32_t local_hunter;
static float ride_ticks;
static bool rise_mount;
static RideView ride_view;
static float ride_step = 1.0f;
static bool walking;
static float walking_speed;
static float walking_turn_rate;
static float walking_scale;
static float native_walking_scale;
static bool pilot_attack_done;
static uint16_t queued_attack;
static float queued_attack_ticks;
static uint16_t active_attack;
static bool charge_active;
static bool native_charge;
static float charge_motion_scale;
static float charge_applied_scale;
static float charge_start_speed;
static float attack_ticks;
static float charge_position[2];
static float charge_heading[2];
static uint16_t charge_yaw;
static float charge_travel;
static float charge_stall_ticks;
static bool ram_impact_pending;
static MountRelay relay;
static uint32_t mount_request;
static uint32_t buffered_mount;
static float mount_buffer_ticks;
static MountWindow mount_windows[ENEMY_SLOTS];
static bool issuing_action;
static bool zr_held;
static bool x_held;
static bool y_held;
static bool b_held;
static bool a_held;
static MountedHit *current_monster_hit;
static uint32_t widened_camera;
static float original_fov;
static ActionFn original_action;
static MoveChainFn original_move_chain;
static ActorFn original_attachment;
static ActorFn original_mount_reaction;
static ActorFn original_mount_camera;
static MonsterHitFn original_monster_hit;
static DamageFn original_monster_damage;
static HunterHitFn original_hunter_hit;
static SkillFn original_mount_candidate;
static HunterHit *current_hunter_hit;
static BuildupRemainder remainders[10];

static bool actor_address(uint32_t pointer)
{
    return pointer >= 0x08000000 && pointer < 0xa8000000 && (pointer & 3) == 0;
}

static bool native_mount_input(uint32_t group, uint32_t action)
{
    if (group == 16)
        return (action >= 803 && action <= 805) || action == 810;
    if (group != 1)
        return false;
    switch (action) {
    case 50: case 51: case 52: case 54:
        return true;
    default:
        return false;
    }
}

static bool riding_action(uint32_t player)
{
    uint16_t group = READ(uint16_t, player + PLAYER_GROUP);
    uint16_t action = READ(uint16_t, player + PLAYER_ACTION);
    return (group == 1 && action == MOUNTED_IDLE) || native_mount_input(group, action);
}

static uint32_t hunt_player(void)
{
    uint32_t network = READ(uint32_t, main_base + NETWORK);
    uint32_t players = READ(uint32_t, main_base + PLAYER_MANAGER);
    uint32_t area = READ(uint32_t, main_base + AREA);
    uint32_t stage = READ(uint32_t, main_base + STAGE);
    uint32_t quest = READ(uint32_t, main_base + QUEST);
    if (!actor_address(network) || !actor_address(players) || !actor_address(area)
            || !actor_address(stage) || !actor_address(quest))
        return 0;
    if (READ(uint8_t, network + 1598) != 0 || READ(uint8_t, players + 40028) > 1
            || READ(uint32_t, quest) != main_base + 0x1753b30
            || (READ(uint32_t, stage + 420) & 2) != 0)
        return 0;
    ActorFn is_quest = (ActorFn)(main_base + 0x3f8634);
    QuestFn is_finished = (QuestFn)(main_base + 0x3a5ed0);
    if (is_quest(area) != 1 || is_finished(quest, 5, 1) != 0)
        return 0;
    uint32_t count = 0;
    for (uint32_t slot = 0; slot < 4; ++slot)
        count += actor_address(READ(uint32_t, players + 28 + 4 * slot));
    uint32_t slot = READ(uint32_t, area + 0x30);
    if (count != 1 || slot >= 4)
        return 0;
    uint32_t player = READ(uint32_t, players + 28 + 4 * slot);
    return actor_address(player) && READ(int16_t, player + 0x13d6) > 0 ? player : 0;
}

static const RideActions *actions_for(uint32_t enemy)
{
    uint8_t species = READ(uint8_t, enemy + ENEMY_SPECIES);
    if (species >= sizeof(ride_actions) / sizeof(ride_actions[0]) || !ride_actions[species].enabled)
        return 0;
    return &ride_actions[species];
}

static uint32_t mounted_monster(uint32_t player)
{
    if (!riding_action(player) || !READ(uint8_t, player + PLAYER_ATTACHED))
        return 0;
    uint16_t id = READ(uint16_t, player + PLAYER_RIDE_ID);
    uint32_t manager = READ(uint32_t, main_base + ENEMY_MANAGER);
    if (id >= 10000 || !actor_address(manager))
        return 0;
    uint8_t area = READ(uint8_t, player + ACTOR_AREA);
    for (uint32_t slot = 0; slot < 10; ++slot) {
        uint32_t enemy = READ(uint32_t, manager + 28 + 4 * slot);
        if (!actor_address(enemy)
                || READ(uint8_t, enemy + 0xd) != 0x4c
                || READ(uint8_t, enemy + ACTOR_AREA) != area
                || READ(int32_t, enemy + ENEMY_HP) <= 0 || !actions_for(enemy))
            continue;
        uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
        if (actor_address(status) && READ(uint16_t, status + ENEMY_ID) == id)
            return enemy;
    }
    return 0;
}

static uint32_t select_monster_action(uint32_t enemy, uint32_t group, uint32_t action, uint32_t mode)
{
    // Leave initialization, damage, mounting reactions and death on the native path.
    bool owns_motion = walking || (charge_active && !native_charge);
    if (mount == enemy && !issuing_action && group <= 9 && (group != 0 || owns_motion)) {
        if (rise_mount && active_attack && !charge_active && attack_ticks >= 18.0f
                && (group == 1 || group == 2) && (READ(uint16_t, enemy + ENEMY_ACTION) & 255) == 7)
            pilot_attack_done = true;
        return 0;
    }
    return original_action(enemy, group, action, mode);
}

static uint32_t check_mount_attachment(uint32_t player)
{
    // While controlled, the original rider still uses the monster's back transform.
    if (mount && rider == player && mounted_monster(player) == mount)
        return mount;
    return original_attachment(player);
}

static void select_mount_chain(uint32_t player, uint32_t chain, int32_t start_frame)
{
    if (mount && player == rider && READ(uint8_t, player + PLAYER_ATTACHED)
            && (chain == MOUNT_CHAIN_IDLE || chain == MOUNT_CHAIN_BRACE || chain == MOUNT_CHAIN_REACTION))
        chain = EMPTY_MOVE_CHAIN;
    original_move_chain(player, chain, start_frame);
}

static uint32_t mount_reaction(uint32_t enemy)
{
    // One native six-word reaction record with no flags or struggle gain.
    static const int32_t calm[6] = {-1, 0, 0, 0, 0, 0};
    if (mount == enemy && rider && READ(uint8_t, rider + PLAYER_ATTACHED))
        return (uint32_t)(uintptr_t)calm;
    return original_mount_reaction(enemy);
}

static float fit_camera_eye(uint32_t camera, float eye[4], const float target[4])
{
    _Alignas(16) float look[4] = {target[0], target[1], target[2], 0.0f};
    float x = eye[0], y = eye[1], z = eye[2];
    CameraCollisionFn check_terrain = (CameraCollisionFn)(main_base + 0x26934);
    check_terrain(camera, 2, eye, look);
    bool clipped = x != eye[0] || y != eye[1] || z != eye[2];
    float distance_squared = 0.0f;
    for (uint32_t i = 0; i < 3; ++i) {
        float delta = (eye[i] - target[i]) * (clipped ? 0.92f : 1.0f);
        eye[i] = target[i] + delta;
        distance_squared += delta * delta;
    }
    return distance_squared;
}

static float clamp_value(float value, float minimum, float maximum)
{
    return value < minimum ? minimum : (value > maximum ? maximum : value);
}

static float approach(float value, float target, float step)
{
    return value + clamp_value(target - value, -step, step);
}

static float smooth_fraction(float value)
{
    value = clamp_value(value, 0.0f, 1.0f);
    return value * value * (3.0f - 2.0f * value);
}

static float square_root(float value)
{
    float result;
    __asm__("vsqrt.f32 %0, %1" : "=t"(result) : "t"(value));
    return result;
}

static float ride_sin(float angle)
{
    const float turn = 2.0f * PI;
    angle -= (float)(int32_t)(angle / turn) * turn;
    if (angle > PI)
        angle -= turn;
    if (angle < -PI)
        angle += turn;
    if (angle > 0.5f * PI)
        angle = PI - angle;
    if (angle < -0.5f * PI)
        angle = -PI - angle;
    float squared = angle * angle;
    // Ninth-order sine on [-pi/2, pi/2].
    return angle * (1.0f + squared * (-1.0f / 6.0f + squared * (1.0f / 120.0f
                    + squared * (-1.0f / 5040.0f + squared / 362880.0f))));
}

static float view_heading(float x, float z)
{
    float ax = x < 0.0f ? -x : x;
    float az = z < 0.0f ? -z : z;
    float major = ax > az ? ax : az;
    if (major == 0.0f)
        return 0.0f;
    float ratio = (ax > az ? az : ax) / major;
    // Bounded atan approximation in the first octant. Exact on the stick axes and diagonals.
    float angle = ratio * (0.25f * PI + 0.273f * (1.0f - ratio));
    if (ax > az)
        angle = 0.5f * PI - angle;
    if (z < 0.0f)
        angle = PI - angle;
    return x < 0.0f ? -angle : angle;
}

static float orbit_candidate(uint32_t camera, const float target[4], float yaw, float horizontal,
                             float height, float eye[4])
{
    eye[0] = target[0] - ride_sin(yaw) * horizontal;
    eye[1] = target[1] + height;
    eye[2] = target[2] - ride_sin(yaw + 0.5f * PI) * horizontal;
    eye[3] = 0.0f;
    return fit_camera_eye(camera, eye, target);
}

static void update_ride_view(uint32_t camera, uint8_t size)
{
    RideView *view = &ride_view;
    bool starting = view->camera != camera;
    static const struct { float distance, height, center; } framing[] = {
        [VIEW_SMALL] = {1110.0f, 85.0f, 195.0f},
        [VIEW_MEDIUM] = {1260.0f, 120.0f, 225.0f},
        [VIEW_LARGE] = {1550.0f, 230.0f, 310.0f},
        [VIEW_HUGE] = {1900.0f, 355.0f, 470.0f},
    };
    float distance = framing[size].distance * (ride_config.camera_distance / 2.4f);
    float base_height = ride_config.camera_height + framing[size].height;
    float center[3] = {
        READ(float, mount + 0x40), READ(float, mount + 0x44) + framing[size].center,
        READ(float, mount + 0x48),
    };

    if (starting) {
        uint32_t status = READ(uint32_t, mount + ENEMY_STATUS);
        view->camera = camera;
        view->yaw = (float)READ(uint16_t, status + 0x54) / ANGLE_TO_HEADING;
        view->pitch = 0.0f;
        view->drive_yaw = view->yaw;
        view->fov = ride_config.camera_fov;
        view->wall_side = 0;
        for (uint32_t i = 0; i < 3; ++i)
            view->target[i] = center[i];
    }

    float alpha = ride_step * ride_config.camera_response / (60.0f + ride_step * ride_config.camera_response);
    float dx = center[0] - view->target[0], dz = center[2] - view->target[2];
    float position_alpha = dx * dx + dz * dz > distance * distance ? 1.0f : alpha;
    _Alignas(16) float target[4] = {0};
    for (uint32_t i = 0; i < 3; ++i) {
        view->target[i] += (center[i] - view->target[i]) * position_alpha;
        target[i] = view->target[i];
    }

    float height = clamp_value(base_height + ride_sin(view->pitch) * distance, 220.0f, 1650.0f);
    _Alignas(16) float eye[4];
    float reach = orbit_candidate(camera, target, view->yaw, distance, height, eye);
    float side_threshold = clamp_value(ride_config.camera_side_distance, 0.0f, distance * 0.92f);
    if (reach < side_threshold * side_threshold) {
        // Lift behind the rider first. Keep the previous side while it still has room.
        reach = orbit_candidate(camera, target, view->yaw, distance, height + 420.0f, eye);
        int32_t best_side = 0;
        const int32_t directions[] = {-1, 1};
        for (uint32_t i = 0; i < 2; ++i) {
            int32_t side = view->wall_side != 0 ? (i == 0 ? view->wall_side : -view->wall_side) : directions[i];
            _Alignas(16) float alternate[4];
            float alternate_reach = orbit_candidate(camera, target,
                view->yaw + (float)side * (40.0f * DEGREES_TO_RADIANS), distance, height + 320.0f, alternate);
            float margin = side == view->wall_side ? 1.01f : 1.20f;
            if (alternate_reach > reach * margin) {
                reach = alternate_reach;
                best_side = side;
                for (uint32_t j = 0; j < 3; ++j)
                    eye[j] = alternate[j];
            }
        }
        view->wall_side = best_side;
    } else {
        view->wall_side = 0;
    }

    for (uint32_t i = 0; i < 3; ++i) {
        float desired = eye[i] - target[i];
        view->offset[i] = starting ? desired : view->offset[i] + (desired - view->offset[i]) * alpha;
        eye[i] = target[i] + view->offset[i];
    }
    // Collision is checked again on the interpolated view so a wall retracts immediately.
    reach = fit_camera_eye(camera, eye, target);
    for (uint32_t i = 0; i < 3; ++i) {
        view->offset[i] = eye[i] - target[i];
        READ(float, camera + CAMERA_EYE + 4 * i) = eye[i];
        READ(float, camera + CAMERA_TARGET + 4 * i) = target[i];
    }
    float flat = view->offset[0] * view->offset[0] + view->offset[2] * view->offset[2];
    if (flat > 40000.0f)
        view->drive_yaw = view_heading(-view->offset[0], -view->offset[2]);
    float fov = reach < ride_config.camera_fov_distance * ride_config.camera_fov_distance
              ? ride_config.camera_wall_fov : ride_config.camera_fov;
    view->fov += (fov - view->fov) * alpha;
    original_fov = READ(float, camera + CAMERA_FOV);
    READ(float, camera + CAMERA_FOV) = view->fov;
    widened_camera = camera;
}

static uint32_t update_mount_camera(uint32_t camera)
{
    if (widened_camera && camera == widened_camera) {
        READ(float, camera + CAMERA_FOV) = original_fov;
        widened_camera = 0;
    }
    uint32_t result = original_mount_camera(camera);
    if (!mount)
        return result;
    uint32_t manager = READ(uint32_t, main_base + CAMERA_MANAGER);
    if (!actor_address(manager) || READ(uint32_t, manager + CAMERA_ACTIVE) != camera)
        return result;
    if (!READ(uint8_t, camera + CAMERA_MOUNT_MODE)
            || READ(uint32_t, camera + CAMERA_FOLLOW_ACTOR) != rider
            || !READ(uint8_t, rider + PLAYER_ATTACHED))
        return result;
    const RideActions *actions = actions_for(mount);
    if (rise_mount && actions) {
        update_ride_view(camera, actions->view_size);
        return result;
    }

    _Alignas(16) float target[4] = {0};
    _Alignas(16) float eye[4] = {0};
    float offset[3];
    for (uint32_t i = 0; i < 3; ++i) {
        target[i] = READ(float, camera + CAMERA_TARGET + 4 * i);
        offset[i] = (READ(float, camera + CAMERA_EYE + 4 * i) - target[i]) * ride_config.camera_distance;
        eye[i] = target[i] + offset[i];
    }
    eye[1] += ride_config.camera_height;
    float reach = fit_camera_eye(camera, eye, target);
    // Near a wall, try high and side views that have room to see over the wings.
    if (reach < ride_config.camera_side_distance * ride_config.camera_side_distance) {
        float qy = READ(float, mount + 0x54), qw = READ(float, mount + 0x5c);
        float fx = 2.0f * qy * qw, fz = 1.0f - 2.0f * qy * qy;
        const float bearings[][2] = {{-950, -900}, {-950, 900}, {650, -1100}, {650, 1100}, {200, 0}};
        for (uint32_t candidate = 0; candidate < sizeof(bearings) / sizeof(bearings[0]); ++candidate) {
            float forward = bearings[candidate][0], side = bearings[candidate][1];
            _Alignas(16) float alternate[4] = {
                target[0] + fx * forward + fz * side,
                target[1] + (side == 0.0f ? 1550.0f : 1140.0f),
                target[2] + fz * forward - fx * side, 0.0f,
            };
            float candidate_reach = fit_camera_eye(camera, alternate, target);
            if (candidate_reach > reach) {
                reach = candidate_reach;
                for (uint32_t i = 0; i < 3; ++i)
                    eye[i] = alternate[i];
            }
        }
    }
    for (uint32_t i = 0; i < 3; ++i)
        READ(float, camera + CAMERA_EYE + 4 * i) = eye[i];
    original_fov = READ(float, camera + CAMERA_FOV);
    float minimum_fov = reach < ride_config.camera_fov_distance * ride_config.camera_fov_distance
                      ? ride_config.camera_wall_fov : ride_config.camera_fov;
    if (original_fov < minimum_fov) {
        READ(float, camera + CAMERA_FOV) = minimum_fov;
        widened_camera = camera;
    }
    return result;
}

static uint32_t large_monster_status(uint32_t target)
{
    if (!actor_address(target) || target == mount
            || READ(uint8_t, target + ACTOR_AREA) != READ(uint8_t, mount + ACTOR_AREA)
            || READ(int32_t, target + ENEMY_HP) <= 0)
        return 0;
    uint32_t status = READ(uint32_t, target + ENEMY_STATUS);
    return actor_address(status) && READ(uint16_t, status + ENEMY_ID) < 10000 ? status : 0;
}

static bool other_large_monster(uint32_t target)
{
    uint32_t manager = READ(uint32_t, main_base + ENEMY_MANAGER);
    if (!actor_address(manager) || !large_monster_status(target))
        return false;
    for (uint32_t slot = 0; slot < ENEMY_SLOTS; ++slot) {
        if (READ(uint32_t, manager + 28 + 4 * slot) == target)
            return true;
    }
    return false;
}

static void play_mount_hit(uint32_t target, const float point[4], bool ram)
{
    uint32_t area = READ(uint8_t, target + ACTOR_AREA);
    uint32_t collisions = READ(uint32_t, main_base + COLLISION_MANAGER);
    uint32_t effect = 0;
    if (actor_address(collisions)) {
        uint32_t pel = READ(uint32_t, collisions + COMMON_HIT_PEL);
        if (pel) {
            _Alignas(16) uint8_t request[0x110];
            ((EffectRequestFn)(main_base + 0x40b10))(request);
            // Common hunt blood burst, placed at the collision point in world space.
            READ(uint32_t, request + 0x08) = 3;
            READ(uint8_t, request + 0x0c) = area;
            READ(uint32_t, request + 0x14) |= 0x400c0002;
            READ(uint32_t, request + 0x1c) |= 1;
            READ(float, request + 0x30) = 60.0f;
            float dx = point[0] - READ(float, mount + 0x40);
            float dz = point[2] - READ(float, mount + 0x48);
            READ(float, request + 0x34) = view_heading(dx, dz) / DEGREES_TO_RADIANS;
            for (uint32_t i = 0; i < 3; ++i) {
                READ(float, request + 0x40 + 4 * i) = ram ? 1.5f : 1.25f;
                READ(float, request + 0xc0 + 4 * i) = point[i];
            }
            // Use the blood emitters without the full-screen hit flash.
            READ(uint32_t, request + 0x68) = 2;
            READ(uint32_t, request + 0x6c) = 4;
            effect = ((HitEffectFn)(main_base + 0x40978))(pel, 2, 0, request,
                                       READ(uint32_t, collisions + COMMON_HIT_PTS));
            ((EffectRequestFn)(main_base + 0x40b50))(request);
        }
    }
    uint32_t sound = READ(uint32_t, main_base + SOUND_MANAGER);
    if (actor_address(sound))
        ((HitSoundFn)(main_base + 0x4ef098))(sound, 130, point, area);
    forge_log(0, "[rathian-ride] hit feedback target %08x effect %08x sound %d", target, effect,
              actor_address(sound) ? 130 : 0);
}

static void record_ram(uint32_t target, uint32_t status, int32_t damage, bool stock_hit)
{
    ram_impact_pending = true;
    relay.actor = 0;
    bool survives = damage < READ(int32_t, target + ENEMY_HP);
    if (survives && actions_for(target) && READ(int16_t, status + MOUNT_THRESHOLD) > 0) {
        relay = (MountRelay){.actor = target, .status = status, .player = rider,
                            .id = READ(uint16_t, status + ENEMY_ID),
                            .prep_ticks = RELAY_PREP_FRAMES};
    }
    ActorFn flinch = (ActorFn)(main_base + 0x9e5e4);
    if (survives && (READ(uint16_t, target + ENEMY_ACTION) & 255) < 10) {
        READ(uint16_t, status + HURT_YAW) = charge_yaw + 0x8000;
        flinch(target);
    }
    forge_log(1, "[rathian-ride] ram impact actor %08x target %08x queued %d native %d",
              mount, target, damage, stock_hit);
}

static uint32_t monster_hit(uint32_t manager, uint32_t attack, uint32_t target,
                            uint32_t point, uint32_t normal, uint32_t direction, uint32_t part)
{
    MountedHit hit = {0};
    MountedHit *previous = current_monster_hit;
    bool charge_body = false;
    if (mount && READ(uint8_t, rider + PLAYER_ATTACHED)
            && READ(uint8_t, attack + ATTACK_KIND) == MONSTER_ATTACK_KIND) {
        bool body = READ(uint8_t, attack + ATTACK_ACTOR_KIND) == MONSTER_ACTOR_KIND
            && READ(uint32_t, attack + ATTACK_ACTOR) == mount;
        bool projectile = READ(uint32_t, attack + ATTACK_ACTOR) != mount
            && READ(uint8_t, attack + ATTACK_SHOOTER_KIND) == MONSTER_ACTOR_KIND
            && READ(uint32_t, attack + ATTACK_SHOOTER) == mount;
        if (((body && active_attack) || projectile) && other_large_monster(target)) {
            charge_body = body && charge_active;
            if (charge_body && ram_impact_pending)
                return 0;
            hit.target = target;
            hit.bonus = (int32_t)(projectile ? ride_config.projectile_bonus : charge_body
                ? ride_config.charge_bonus + ride_config.charge_impact_damage : ride_config.melee_bonus);
            hit.ram = charge_body && ride_config.charge_impact_damage >= 1.0f;
        }
    }
    current_monster_hit = hit.target ? &hit : 0;
    uint32_t result = original_monster_hit(manager, attack, target, point, normal, direction, part);
    current_monster_hit = previous;
    if (hit.damaged && point)
        play_mount_hit(target, (const float *)(uintptr_t)point, charge_body);
    return result;
}

static int32_t register_monster_damage(uint32_t target, uint32_t part, int32_t amount, uint32_t flags)
{
    if (current_hunter_hit && current_hunter_hit->target == target && part < 8 && amount > 0)
        current_hunter_hit->damaged = true;
    MountedHit *hit = current_monster_hit;
    if (!hit || target != hit->target || part >= 8 || amount <= 0)
        return original_monster_damage(target, part, amount, flags);
    int32_t result = original_monster_damage(target, part, amount + hit->bonus, flags);
    if (result > 0) {
        hit->damaged = true;
        if (hit->ram && !ram_impact_pending)
            record_ram(target, READ(uint32_t, target + ENEMY_STATUS), result, true);
    }
    if (hit->bonus)
        forge_log(1, "[rathian-ride] monster damage target %08x base %d bonus %d queued %d",
                  target, amount, hit->bonus, result);
    return result;
}

static int32_t standard_jump_buildup(uint32_t player)
{
    JumpPointsFn jump_points = (JumpPointsFn)(main_base + 0x2a357c);
    SkillFn has_skill = (SkillFn)(main_base + 0x2864c4);
    SkillFn has_effect = (SkillFn)(main_base + 0x2864d4);
    float base = ride_config.jump_reference > 0.0f ? ride_config.jump_reference : jump_points(player, 36);
    if (!(base > 0.0f && base <= 255.0f))
        base = 30.0f;
    float multiplier = 1.0f;
    if (has_skill(player, 197) || has_skill(player, 285))
        multiplier = 1.25f;
    else if (has_skill(player, 198))
        multiplier = 0.9f;
    if (has_skill(player, 199))
        multiplier *= 1.1f;
    uint32_t equipment = READ(uint32_t, player + PLAYER_EQUIPMENT);
    if (actor_address(equipment) && READ(uint8_t, equipment + EQUIPMENT_WEAPON_TYPE) == 13) {
        uint32_t vtable = READ(uint32_t, player);
        ActionFn extracts = (ActionFn)READ(uint32_t, vtable + 440);
        SkillFn weapon_data = (SkillFn)(main_base + 0xdf814);
        SkillFn weapon_has_effect = (SkillFn)(main_base + 0xdd4c4);
        if (extracts(player, 0, 0x40000, 0) == 1 && weapon_has_effect(weapon_data(equipment + 4, 0), 18))
            multiplier *= 1.1f;
    }
    if (has_effect(player, 59))
        multiplier *= 1.125f;
    int32_t points = (int32_t)(base * (multiplier > 1.4f ? 1.4f : multiplier));
    return points > 0 ? points : 1;
}

static void add_ground_buildup(uint32_t player, uint32_t target, uint32_t status, uint32_t part)
{
    uint32_t manager = READ(uint32_t, main_base + ENEMY_MANAGER);
    if (!actor_address(manager) || READ(int16_t, status + MOUNT_THRESHOLD) <= 0)
        return;
    uint16_t id = READ(uint16_t, status + ENEMY_ID);
    if (id >= 10000 || READ(uint16_t, part + 8) >= 8)
        return;
    for (uint32_t slot = 0; slot < 10; ++slot) {
        if (READ(uint32_t, manager + 28 + 4 * slot) != target)
            continue;
        BuildupRemainder *saved = &remainders[slot];
        if (saved->actor != target || saved->status != status || saved->id != id) {
            saved->actor = target;
            saved->status = status;
            saved->id = id;
            saved->fraction = 0.0f;
        }
        int32_t reference = standard_jump_buildup(player);
        float total = saved->fraction + (float)reference * (ride_config.ground_mount_percent * 0.01f);
        int32_t points = (int32_t)(total + 0.0001f);
        // Keep the native mounting eligibility checks. A local copy makes any hitzone
        // eligible for the ground buildup without changing its actual hit flags.
        uint32_t hit_part[3] = {READ(uint32_t, part), READ(uint32_t, part + 4),
                               READ(uint32_t, part + 8) | (0x600u << 16)};
        MountBuildupFn add_mount = (MountBuildupFn)(main_base + 0x9dc98);
        uint32_t owner = points ? READ(uint8_t, player + PLAYER_SLOT) : 255;
        if (READ(int16_t, status + MOUNT_PENDING) <= 30000 - points
                && add_mount(target, hit_part, (int16_t)points, owner)) {
            saved->fraction = total >= (float)points ? total - (float)points : 0.0f;
            if (ride_config.log_buildup && points)
                forge_log(1, "[rathian-ride] ground buildup %d from jump %d, monster %d:%d, pending %d",
                          points, reference, READ(uint8_t, target + ENEMY_SPECIES),
                          READ(uint8_t, target + ENEMY_SUBSPECIES), READ(int16_t, status + MOUNT_PENDING));
        }
        return;
    }
}

static bool ordinary_hunter_attack(uint32_t player, uint32_t attack)
{
    if (READ(uint8_t, attack + ATTACK_KIND) != HUNTER_ATTACK_KIND
            || READ(int16_t, attack + ATTACK_POWER) <= 0)
        return false;
    uint32_t actor = READ(uint32_t, attack + ATTACK_ACTOR);
    uint8_t kind = READ(uint8_t, attack + ATTACK_ACTOR_KIND);
    if (kind == 0)
        return actor == player;
    if (ride_config.ground_shots < 1.0f || kind != PROJECTILE_ACTOR_KIND || !actor_address(actor)
            || READ(uint8_t, attack + ATTACK_SHOOTER_KIND) != 0
            || READ(uint32_t, attack + ATTACK_SHOOTER) != player)
        return false;
    uint32_t vtable = READ(uint32_t, actor);
    if (vtable == main_base + BULLET_VTABLE)
        return true;
    if (vtable != main_base + ARROW_VTABLE)
        return false;
    uint32_t setup = READ(uint32_t, actor + SHELL_SETUP);
    return actor_address(setup) && READ(uint8_t, setup + 0x10) == 0;
}

static uint32_t hunter_hit(uint32_t manager, uint32_t attack, uint32_t target,
                           uint32_t point, uint32_t normal, uint32_t direction, uint32_t part, uint32_t mode)
{
    HunterHit *previous = current_hunter_hit;
    uint32_t player = local_hunter;
    bool eligible = player && !mount && !READ(uint8_t, player + PLAYER_ATTACHED)
        && (ride_config.ground_mount_percent > 0.0f || ride_config.log_buildup)
        && ordinary_hunter_attack(player, attack)
        && READ(uint8_t, target + 0xd) == 0x4c && actions_for(target)
        && READ(uint8_t, target + ACTOR_AREA) == READ(uint8_t, player + ACTOR_AREA);
    uint32_t status = eligible ? READ(uint32_t, target + ENEMY_STATUS) : 0;
    uint8_t type = READ(uint8_t, attack + ATTACK_TYPE);
    bool aerial = (READ(uint32_t, attack + ATTACK_FLAGS) & 0x80000000)
                  || (type >= 34 && type <= 36) || type == 73;
    bool grounded = eligible && !(READ(uint32_t, player + PLAYER_AIR_FLAGS) & PLAYER_AIRBORNE)
        && READ(float, player + 0x44) - READ(float, player + PLAYER_FLOOR_Y) <= 12.0f;
    HunterHit hit = {target, false};
    current_hunter_hit = actor_address(status) ? &hit : 0;
    int16_t old_buildup = current_hunter_hit ? READ(int16_t, status + MOUNT_PENDING) : 0;
    uint32_t result = original_hunter_hit(manager, attack, target, point, normal, direction, part, mode);
    current_hunter_hit = previous;
    if (hit.damaged && READ(uint32_t, target + ENEMY_STATUS) == status
            && READ(int32_t, target + ENEMY_HP) > 0) {
        if (ride_config.log_buildup)
            forge_log(1, "[rathian-ride] hit probe action %d:%d type %d air %d grounded %d source %d native %d",
                      READ(uint16_t, player + PLAYER_GROUP), READ(uint16_t, player + PLAYER_ACTION), type,
                      aerial, grounded, READ(uint8_t, attack + ATTACK_ACTOR_KIND),
                      READ(int16_t, status + MOUNT_PENDING) - old_buildup);
        if (grounded && !aerial && ride_config.ground_mount_percent > 0.0f)
            add_ground_buildup(player, target, status, part);
    }
    return result;
}

static void issue_action(uint32_t enemy, uint16_t action)
{
    issuing_action = true;
    original_action(enemy, action & 255, action >> 8, 1);
    issuing_action = false;
}

static void move_goal(uint32_t enemy, float x, float y)
{
    uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
    float yaw = (float)(int16_t)READ(uint16_t, status + 0x54) / ANGLE_TO_HEADING;
    float fx = ride_sin(yaw);
    float fz = ride_sin(yaw + 0.5f * PI);
    READ(float, status + 464) = READ(float, enemy + 0x40) + ride_config.move_goal_distance * (fx * y + fz * x);
    READ(float, status + 468) = READ(float, enemy + 0x44);
    READ(float, status + 472) = READ(float, enemy + 0x48) + ride_config.move_goal_distance * (fz * y - fx * x);
    READ(float, status + 476) = 0.0f;
}

static void drive_goal(uint32_t enemy)
{
    move_goal(enemy, 0.0f, 1.0f);
    uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
    uint32_t target = READ(uint32_t, status + 520);
    // Native single-point paths cache the distance independently of the coordinates.
    if (target == status + 480) {
        for (uint32_t i = 0; i < 4; ++i)
            READ(float, target + 4 * i) = READ(float, status + 464 + 4 * i);
    }
    if (target == status + 464 || target == status + 480)
        READ(float, status + 496) = ride_config.move_goal_distance;
}

static void update_orbit(uint32_t enemy)
{
    if (!ride_view.camera)
        return;
    if (forge_input_isDown(BUTTON_L)) {
        uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
        ride_view.yaw = (float)READ(uint16_t, status + 0x54) / ANGLE_TO_HEADING;
        ride_view.pitch = 0.0f;
        return;
    }
    float x = 0.0f, y = 0.0f;
    forge_input_getStickR(&x, &y);
    float step = ride_config.orbit_speed * DEGREES_TO_RADIANS * (ride_step / 60.0f);
    if (x > 0.13f || x < -0.13f) {
        // Screen-right is forward cross up, opposite positive world yaw.
        ride_view.yaw -= x * step;
        if (ride_view.yaw > 6.28318531f)
            ride_view.yaw -= 6.28318531f;
        if (ride_view.yaw < 0.0f)
            ride_view.yaw += 6.28318531f;
    }
    if (y > 0.13f || y < -0.13f)
        ride_view.pitch = clamp_value(ride_view.pitch - y * step * 0.62f, -0.25f, 0.72f);
}

static float steer_mount(uint32_t enemy, float x, float y)
{
    uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
    uint16_t heading = READ(uint16_t, status + 0x54);
    float basis = ride_view.camera ? ride_view.drive_yaw : (float)heading / ANGLE_TO_HEADING;
    int32_t desired = (int32_t)((basis + view_heading(-x, y)) * ANGLE_TO_HEADING);
    int32_t difference = (int16_t)(desired - heading);
    float maximum = ride_config.steering_speed * (65536.0f / (360.0f * 60.0f));
    float target = clamp_value(0.24f * (float)difference, -maximum, maximum);
    walking_turn_rate = approach(walking_turn_rate, target, maximum * (ride_step / 4.0f));
    float error = (float)(difference < 0 ? -difference : difference);
    int32_t step = (int32_t)clamp_value(walking_turn_rate * ride_step, -error, error);
    if (error < 24.0f) {
        step = difference;
        walking_turn_rate = 0.0f;
    }
    uint16_t next = (uint16_t)(heading + step);
    float half = (float)(int16_t)next * (0.5f / ANGLE_TO_HEADING);
    READ(uint16_t, status + 0x54) = next;
    READ(uint32_t, enemy + 0xfec) = next;
    READ(float, enemy + 0x54) = ride_sin(half);
    READ(float, enemy + 0x5c) = ride_sin(half + 0.5f * PI);
    return 0.20f + 0.80f * clamp_value(ride_sin(0.5f * PI + error / ANGLE_TO_HEADING), 0.0f, 1.0f);
}

static void restore_walk_scale(uint32_t enemy)
{
    if (walking && READ(float, enemy + ROOT_MOTION_SCALE) == walking_scale)
        READ(float, enemy + ROOT_MOTION_SCALE) = native_walking_scale;
}

static void stop_walk(uint32_t enemy)
{
    restore_walk_scale(enemy);
    walking = false;
    walking_speed = 0.0f;
    walking_turn_rate = 0.0f;
    walking_scale = 0.0f;
}

static bool has_move_input(float magnitude_squared)
{
    float deadzone = ride_config.stick_deadzone;
    return magnitude_squared > deadzone * deadzone
        && (ride_config.hold_r_to_move == 0.0f || forge_input_isDown(BUTTON_R));
}

static void drive_rise_mount(uint32_t enemy, uint16_t action, uint16_t move_action, float x, float y)
{
    float deadzone = ride_config.stick_deadzone;
    float magnitude_squared = x * x + y * y;
    bool grounded_move = (action & 255) == 2;
    bool moving = has_move_input(magnitude_squared);
    if (!moving && (!walking || !grounded_move)) {
        stop_walk(enemy);
        return;
    }
    float throttle = 0.0f;
    if (moving) {
        float amount = (square_root(magnitude_squared) - deadzone) / (1.0f - deadzone);
        throttle = clamp_value(amount, 0.0f, 1.0f) * steer_mount(enemy, x, y);
    } else {
        walking_turn_rate = 0.0f;
    }
    drive_goal(enemy);
    // A native movement can remap its index or advance into another group 2 phase.
    if (!walking || !grounded_move) {
        restore_walk_scale(enemy);
        issue_action(enemy, move_action);
        walking = (READ(uint16_t, enemy + ENEMY_ACTION) & 255) == 2;
        native_walking_scale = READ(float, enemy + ROOT_MOTION_SCALE);
    }
    if (walking) {
        float ramp = throttle > walking_speed ? ride_config.walk_accel_frames : ride_config.walk_brake_frames;
        walking_speed = approach(walking_speed, throttle, ride_step / ramp);
        if (!moving && walking_speed <= 0.0f) {
            stop_walk(enemy);
            issue_action(enemy, IDLE_ACTION);
            return;
        }
        walking_scale = walking_speed * native_walking_scale;
        READ(float, enemy + ROOT_MOTION_SCALE) = walking_scale;
    }
}

static void aim_charge(uint32_t enemy)
{
    uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
    // Leave terrain pitch at +0x50 under native control.
    READ(uint16_t, status + 0x54) = charge_yaw;
    READ(uint32_t, enemy + 0xfec) = charge_yaw;
    READ(float, enemy + 0x54) = charge_heading[0];
    READ(float, enemy + 0x5c) = charge_heading[1];
    if (native_charge)
        move_goal(enemy, 0.0f, 1.0f);
    else
        drive_goal(enemy);
}

static float forward_wall_distance(uint32_t enemy, float fx, float fz, float height, float reach)
{
    uint32_t zone = READ(uint8_t, enemy + ACTOR_AREA);
    if (zone >= 32)
        return -1.0f;
    _Alignas(16) float start[4] = {
        READ(float, enemy + 0x40), READ(float, enemy + 0x44) + height, READ(float, enemy + 0x48), 0.0f,
    };
    _Alignas(16) float end[4] = {start[0] + reach * fx, start[1], start[2] + reach * fz, 0.0f};
    _Alignas(16) float hit[4] = {0};
    _Alignas(16) float normal[4] = {0};
    TerrainRayFn ray = (TerrainRayFn)(main_base + 0x49d00);
    if (ray(enemy, start, end, zone, hit, normal, 0, 16) != 1
            && ray(enemy, end, start, zone, hit, normal, 0, 16) != 1)
        return -1.0f;
    float facing = normal[0] * fx + normal[2] * fz;
    if (normal[1] > 0.55f || normal[1] < -0.55f || (facing > -0.45f && facing < 0.45f))
        return -1.0f;
    return (hit[0] - start[0]) * fx + (hit[2] - start[2]) * fz;
}

static bool charge_hit_wall(uint32_t enemy)
{
    float x = READ(float, enemy + 0x40), z = READ(float, enemy + 0x48);
    float yaw = (float)(int16_t)charge_yaw / ANGLE_TO_HEADING;
    float fx = ride_sin(yaw), fz = ride_sin(yaw + 0.5f * PI);
    float advance = (x - charge_position[0]) * fx + (z - charge_position[1]) * fz;
    charge_position[0] = x;
    charge_position[1] = z;
    if (advance > 0.0f && advance < 150.0f)
        charge_travel += advance;
    if (advance > 1.5f * clamp_value(ride_step, 0.5f, 4.0f)) {
        charge_stall_ticks = 0.0f;
        return false;
    }
    // The original attack begins advancing after its windup. At point-blank
    // range it may reach that frame without any forward displacement.
    bool committed = native_charge
        ? READ(uint16_t, enemy + ANIMATION_ID) == 513
          && (READ(float, enemy + ANIMATION_FRAME) >= 56.0f || charge_travel >= 75.0f)
        : attack_ticks >= 14.0f || charge_travel >= 45.0f;
    if (!committed)
        return false;
    charge_stall_ticks += ride_step;
    if (charge_stall_ticks < 3.0f)
        return false;
    // The body can stop before the nose reaches the terrain mesh.
    float contact_distance = native_charge ? ride_config.rath_wall_distance : ride_config.wall_distance;
    float chest = forward_wall_distance(enemy, fx, fz, 225.0f, contact_distance + 60.0f);
    if (chest < 0.0f || chest > contact_distance)
        return false;
    float lower = forward_wall_distance(enemy, fx, fz, 75.0f, contact_distance + 60.0f);
    float difference = chest - lower;
    if (lower < 0.0f || lower > contact_distance || difference > 105.0f || difference < -105.0f)
        return false;
    forge_log(1, "[rathian-ride] wall contact actor %08x travel %d chest %d lower %d",
              enemy, (int32_t)charge_travel, (int32_t)chest, (int32_t)lower);
    return true;
}

static uint32_t world_body_shape(uint32_t enemy, uint32_t record, BodyShape *out)
{
    uint16_t flags = READ(uint16_t, record + 10);
    // GU excludes these records from ordinary monster hit checks.
    if (flags & 0x8152)
        return 0;
    BodyTransformFn transform = (BodyTransformFn)(main_base + 0x16de70);
    BodyTransform body = {
        .bone_a = READ(uint16_t, record), .bone_b = READ(uint16_t, record + 2),
        .shape = READ(uint16_t, record + 4), .flags = (flags >> 12) & 1,
        .radius = READ(float, record + 16), .use_actor_scale = 1, .scale = 1.0f,
    };
    for (uint32_t axis = 0; axis < 3; ++axis) {
        body.a[axis] = READ(float, record + 20 + axis * 4);
        body.b[axis] = READ(float, record + 32 + axis * 4);
    }
    return transform(body.flags, enemy, &body, out);
}

static bool charge_nose(uint32_t enemy, float fx, float fz, BodyShape *nose)
{
    ActorFn body_records = (ActorFn)(main_base + 0x710b0);
    uint32_t record = body_records(enemy);
    if (!actor_address(record))
        return false;
    float x = READ(float, enemy + 0x40), z = READ(float, enemy + 0x48);
    float best = 0.0f;
    for (uint32_t i = 0; i < 96 && READ(uint16_t, record) != 0xffff; ++i, record += BODY_RECORD_SIZE) {
        BodyShape shape;
        uint32_t kind = world_body_shape(enemy, record, &shape);
        if (kind < 1 || kind > 3 || !(shape.radius >= 30.0f && shape.radius <= 900.0f))
            continue;
        for (uint32_t end = 0; end < (kind == 1 ? 1u : 2u); ++end) {
            const float *center = end ? shape.b : shape.a;
            float dx = center[0] - x, dz = center[2] - z;
            float side = dx * fz - dz * fx;
            float radius = clamp_value(shape.radius, 115.0f, 325.0f);
            float front = dx * fx + dz * fz + radius;
            if (side * side > radius * radius || front <= best)
                continue;
            best = front;
            for (uint32_t axis = 0; axis < 3; ++axis)
                nose->a[axis] = center[axis];
            nose->radius = radius;
        }
    }
    return best > 0.0f;
}

static int32_t ram_body_part(uint32_t enemy, const BodyShape *nose, float contact[16])
{
    ActorFn body_records = (ActorFn)(main_base + 0x710b0);
    BodyContactFn contacts[] = {
        (BodyContactFn)(main_base + 0x167f64), // capsule against sphere
        (BodyContactFn)(main_base + 0x167b5c), // capsule against capsule
        (BodyContactFn)(main_base + 0x1682f8), // capsule against cylinder
    };
    uint32_t record = body_records(enemy);
    if (!actor_address(record))
        return -1;
    for (uint32_t i = 0; i < 96 && READ(uint16_t, record) != 0xffff; ++i, record += BODY_RECORD_SIZE) {
        uint32_t part = READ(uint8_t, record + 8);
        BodyShape shape;
        uint32_t kind = world_body_shape(enemy, record, &shape);
        if (part < 8 && kind >= 1 && kind <= 3 && contacts[kind - 1](nose, &shape, contact))
            return (int32_t)part;
    }
    return -1;
}

static void charge_hit_monsters(uint32_t enemy, float last_x, float last_z)
{
    int32_t damage = (int32_t)ride_config.charge_impact_damage;
    bool advancing = native_charge
        ? READ(uint16_t, enemy + ANIMATION_ID) == 513
          && (READ(float, enemy + ANIMATION_FRAME) >= 49.0f || charge_travel >= 50.0f)
        : attack_ticks >= 14.0f || charge_travel >= 45.0f;
    uint32_t manager = READ(uint32_t, main_base + ENEMY_MANAGER);
    if (!damage || !advancing || !actor_address(manager))
        return;
    float yaw = (float)(int16_t)charge_yaw / ANGLE_TO_HEADING;
    float fx = ride_sin(yaw), fz = ride_sin(yaw + 0.5f * PI);
    float x = READ(float, enemy + 0x40), z = READ(float, enemy + 0x48);
    BodyShape nose = {0};
    ActorFn ignores_hits = (ActorFn)(main_base + 0x7e11c);
    for (uint32_t slot = 0; slot < ENEMY_SLOTS; ++slot) {
        uint32_t target = READ(uint32_t, manager + 28 + 4 * slot);
        uint32_t status = large_monster_status(target);
        if (!status || !READ(uint8_t, target + ENEMY_LOADED) || READ(uint8_t, target + ENEMY_COLLIDABLE) != 1
                || !READ(uint8_t, status + HURT_ENABLED) || READ(uint8_t, status + HURT_INVULNERABLE)
                || READ(uint8_t, status + HURT_PENDING) || ignores_hits(target))
            continue;
        float dx = READ(float, target + 0x40) - x, dz = READ(float, target + 0x48) - z;
        float distance_squared = dx * dx + dz * dz;
        if (distance_squared > 2800.0f * 2800.0f || dx * fx + dz * fz <= 0.0f)
            continue;
        if (!nose.radius) {
            if (!charge_nose(enemy, fx, fz, &nose))
                return;
            // Cover the distance traveled since the previous update and the gap
            // left when stock actor collision stops the root before the bodies meet.
            float step = clamp_value((x - last_x) * fx + (z - last_z) * fz, 0.0f, 150.0f);
            nose.b[0] = nose.a[0] + 60.0f * fx;
            nose.b[1] = nose.a[1];
            nose.b[2] = nose.a[2] + 60.0f * fz;
            nose.a[0] -= step * fx;
            nose.a[2] -= step * fz;
        }
        _Alignas(16) float contact[16];
        int32_t part = ram_body_part(target, &nose, contact);
        if (part < 0)
            continue;
        float reach = square_root(distance_squared);
        float wall = forward_wall_distance(enemy, dx / reach, dz / reach,
                                           nose.a[1] - READ(float, enemy + 0x44), reach);
        if (wall >= 0.0f && wall < reach)
            continue;
        READ(uint8_t, status + HURT_PENDING) = 1;
        int32_t queued = original_monster_damage(target, (uint32_t)part, damage, 0);
        if (queued > 0) {
            play_mount_hit(target, contact, true);
            record_ram(target, status, queued, false);
            return;
        }
    }
}

static void accelerate_charge(uint32_t enemy, bool moving)
{
    float ramp = ride_config.charge_ramp_frames;
    float cruise = charge_start_speed + (ride_config.charge_scale - charge_start_speed)
                 * smooth_fraction(attack_ticks / ramp);
    float exit_speed = moving ? clamp_value(ride_config.charge_scale, 0.0f, 1.0f) : 0.18f;
    float tail = smooth_fraction((ride_config.charge_frames - attack_ticks) / ramp);
    charge_applied_scale = charge_motion_scale * (exit_speed + (cruise - exit_speed) * tail);
    READ(float, enemy + ROOT_MOTION_SCALE) = charge_applied_scale;
}

static void stop_charge(uint32_t enemy)
{
    if (charge_active && !native_charge && READ(float, enemy + ROOT_MOTION_SCALE) == charge_applied_scale)
        READ(float, enemy + ROOT_MOTION_SCALE) = charge_motion_scale;
    charge_active = false;
}

static void release(void)
{
    if (mount)
        forge_log(1, "[rathian-ride] AI released actor %08x", mount);
    rider = 0;
    mount = 0;
    rise_mount = false;
    ride_view.camera = 0;
    walking = false;
    walking_speed = 0.0f;
    walking_turn_rate = 0.0f;
    walking_scale = 0.0f;
    pilot_attack_done = false;
    queued_attack = 0;
    ride_ticks = 0.0f;
    active_attack = 0;
    charge_active = false;
    ram_impact_pending = false;
    attack_ticks = 0.0f;
    charge_travel = 0.0f;
    charge_stall_ticks = 0.0f;
}

static void finish_ram(uint32_t player, uint32_t enemy)
{
    ActionFn player_action = (ActionFn)(main_base + 0x2ab670);
    stop_charge(enemy);
    release();
    player_action(player, DISMOUNT_GROUP, DISMOUNT_ACTION, 0);
    forge_log(1, "[rathian-ride] ram dismount actor %08x, relay target %08x", enemy, relay.actor);
}

static bool player_can_mount(uint32_t player)
{
    return !READ(uint8_t, player + PLAYER_ATTACHED)
        && !(READ(uint32_t, player + PLAYER_AIR_FLAGS) & PLAYER_AIRBORNE)
        && READ(uint16_t, player + PLAYER_GROUP) == 1
        && READ(uint16_t, player + PLAYER_ACTION) < MOUNTED_IDLE;
}

static float mount_distance_squared(uint32_t enemy, uint32_t player)
{
    float dx = READ(float, enemy + 0x40) - READ(float, player + 0x40);
    float dy = READ(float, enemy + 0x44) - READ(float, player + 0x44);
    float dz = READ(float, enemy + 0x48) - READ(float, player + 0x48);
    float distance_squared = dx * dx + dz * dz;
    if (distance_squared > ride_config.relay_distance * ride_config.relay_distance
            || dy < -260.0f || dy > 330.0f)
        return -1.0f;
    if (distance_squared <= 1.0f)
        return distance_squared;
    float reach = square_root(distance_squared);
    return forward_wall_distance(enemy, -dx / reach, -dz / reach, 100.0f, reach) < 0.0f
        ? distance_squared : -1.0f;
}

static bool ready_for_mount(uint32_t target, uint32_t status, uint32_t player)
{
    uint16_t action = READ(uint16_t, target + ENEMY_ACTION);
    return (action == MOUNT_WAIT_GROUND || action == MOUNT_WAIT_AIR)
        && READ(float, target + ENEMY_MOUNT_TIMER) > 0.0f
        && !READ(uint8_t, target + ENEMY_MOUNT_LOCK)
        && (READ(uint8_t, status + 424) & 1)
        && READ(uint8_t, status + 560) == 1
        && READ(uint8_t, status + MOUNT_OWNER) == READ(uint8_t, player + PLAYER_SLOT);
}

static uint32_t ready_status(uint32_t enemy, uint32_t player)
{
    if (!actor_address(enemy) || !READ(uint8_t, enemy + ENEMY_LOADED) || !actions_for(enemy)
            || READ(uint8_t, enemy + ACTOR_AREA) != READ(uint8_t, player + ACTOR_AREA)
            || READ(int32_t, enemy + ENEMY_HP) <= 0)
        return 0;
    uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
    return actor_address(status) && READ(uint16_t, status + ENEMY_ID) < 10000
        && ready_for_mount(enemy, status, player) ? status : 0;
}

static void update_mount_windows(uint32_t player)
{
    uint32_t manager = player ? READ(uint32_t, main_base + ENEMY_MANAGER) : 0;
    for (uint32_t slot = 0; slot < ENEMY_SLOTS; ++slot) {
        MountWindow *window = &mount_windows[slot];
        uint32_t enemy = actor_address(manager) ? READ(uint32_t, manager + 28 + 4 * slot) : 0;
        uint32_t status = ready_status(enemy, player);
        if (!status) {
            window->actor = 0;
            continue;
        }
        uint16_t id = READ(uint16_t, status + ENEMY_ID);
        uint16_t action = READ(uint16_t, enemy + ENEMY_ACTION);
        if (window->actor != enemy || window->status != status || window->id != id || window->action != action) {
            *window = (MountWindow){enemy, status, id, action};
            READ(float, status + MOUNT_WAIT_TICKS) = ride_config.ready_seconds * 60.0f;
        }
    }
}

static uint32_t mount_candidate(uint32_t manager, uint32_t player)
{
    if (player == local_hunter && mount_request)
        return mount_request;
    uint32_t candidate = original_mount_candidate(manager, player);
    return player == local_hunter && candidate && actions_for(candidate) ? 0 : candidate;
}

static void update_relay(uint32_t player)
{
    if (!relay.actor)
        return;
    relay.prep_ticks -= ride_step;
    uint32_t target = relay.actor;
    uint32_t manager = READ(uint32_t, main_base + ENEMY_MANAGER);
    bool present = false;
    if (actor_address(manager)) {
        for (uint32_t slot = 0; slot < ENEMY_SLOTS; ++slot)
            present |= READ(uint32_t, manager + 28 + 4 * slot) == target;
    }
    if (!player || player != relay.player || !present
            || READ(uint32_t, target + ENEMY_STATUS) != relay.status
            || READ(uint16_t, relay.status + ENEMY_ID) != relay.id
            || READ(uint8_t, target + ACTOR_AREA) != READ(uint8_t, player + ACTOR_AREA)
            || !READ(uint8_t, target + ENEMY_LOADED) || READ(int32_t, target + ENEMY_HP) <= 0) {
        relay.actor = 0;
        return;
    }
    bool ready = relay.armed && ready_for_mount(target, relay.status, player);
    if ((!relay.was_ready && !ready && relay.prep_ticks <= 0.0f) || (relay.was_ready && !ready)) {
        relay.actor = 0;
        return;
    }
    if (!relay.armed && !READ(uint8_t, player + PLAYER_ATTACHED)) {
        int16_t points = READ(int16_t, relay.status + MOUNT_THRESHOLD);
        const uint32_t part[3] = {0, 0, 0x06000000};
        MountBuildupFn add_mount = (MountBuildupFn)(main_base + 0x9dc98);
        if (points > 0 && READ(int16_t, relay.status + MOUNT_PENDING) <= 30000 - points
                && add_mount(target, part, points, READ(uint8_t, player + PLAYER_SLOT))) {
            relay.armed = true;
            forge_log(1, "[rathian-ride] relay armed actor %08x id %d", target, relay.id);
        }
    }
    relay.was_ready |= ready;
}

static RidePrompt update_mount_prompt(uint32_t player, bool interact)
{
    update_relay(player);
    if (!player || READ(uint8_t, player + PLAYER_ATTACHED) || READ(uint16_t, player + PLAYER_RIDE_ID) != 65535) {
        buffered_mount = 0;
        return RIDE_PROMPT_NONE;
    }
    uint32_t selected = 0, selected_status = 0;
    bool nearby = false;
    float closest = ride_config.relay_distance * ride_config.relay_distance + 1.0f;
    for (uint32_t slot = 0; slot < ENEMY_SLOTS; ++slot) {
        const MountWindow *window = &mount_windows[slot];
        if (!window->actor || READ(float, window->status + MOUNT_WAIT_TICKS) <= 0.0f)
            continue;
        uint32_t enemy = window->actor;
        nearby = true;
        float distance = mount_distance_squared(enemy, player);
        if (distance < 0.0f || (distance >= closest && enemy != relay.actor))
            continue;
        selected = enemy;
        selected_status = window->status;
        closest = distance;
        if (selected == relay.actor)
            break;
    }
    if (buffered_mount != selected || (mount_buffer_ticks -= ride_step) <= 0.0f)
        buffered_mount = 0;
    if (!selected)
        return !nearby ? RIDE_PROMPT_NONE : relay.was_ready && relay.actor
            ? RIDE_PROMPT_MOUNT : RIDE_PROMPT_NEARBY;
    bool is_relay = selected == relay.actor;
    if (interact) {
        buffered_mount = selected;
        mount_buffer_ticks = MOUNT_BUFFER_FRAMES;
    }
    if (buffered_mount == selected && player_can_mount(player)) {
        ActorFn start_mount = (ActorFn)(main_base + 0x2f7124);
        mount_request = selected;
        bool started = start_mount(player) == 1;
        mount_request = 0;
        if (started) {
            buffered_mount = 0;
            forge_log(1, "[rathian-ride] A mounting actor %08x id %d relay %d",
                      selected, READ(uint16_t, selected_status + ENEMY_ID), is_relay);
            relay.actor = 0;
            return RIDE_PROMPT_NONE;
        }
    }
    return RIDE_PROMPT_MOUNT;
}

EXPORT void forge_onLoad(PluginInitParam *params)
{
    params->major = 1;
    params->minor = 5;
    params->patch = 1;
    const char name[] = "MHGU Wyvern Riding";
    for (unsigned i = 0; i < sizeof(name); ++i)
        params->name[i] = name[i];
}

EXPORT void forge_onInit(void)
{
    uint32_t base = forge_mem_getMainTextAddr();
    uint32_t player_action_entry = READ(uint32_t, base + 0x2ab670);
    uint32_t damage_entry = READ(uint32_t, base + 0x9d6f8);
    // Forge 2.0 chains the damage display's existing detour through our trampoline.
    bool damage_entry_matches = damage_entry == 0xe92d4bf0
        || (damage_entry == 0xe51ff004 && READ(uint32_t, base + 0x9d700) == 0xe1a04001);
    if (READ(uint32_t, base + 0x76154) != 0xe92d4ff0
            || READ(uint32_t, base + 0x2f748c) != 0xe92d4ff0
            || (player_action_entry != 0xe92d47f0 && player_action_entry != 0xe51ff004)
            || READ(uint32_t, base + 0x2e9b7c) != 0xe92d48f0
            || READ(uint32_t, base + 0xb1a2c) != 0xe92d48f0
            || READ(uint32_t, base + 0x21a90) != 0xe92d4070
            || READ(uint32_t, base + 0x172bf0) != 0xe92d4ff0
            || READ(uint32_t, base + 0x176ad0) != 0xe92d4ff0
            || READ(uint32_t, base + 0x67d10) != 0xe92d4ff0
            || READ(uint32_t, base + 0x9dc98) != 0xe92d41f0
            || !damage_entry_matches) {
        forge_log(3, "[rathian-ride] unsupported main code");
        return;
    }
    forge_hook_create((void *)(base + 0x76154), select_monster_action, (void **)&original_action);
    forge_hook_create((void *)(base + 0x2e9b7c), select_mount_chain, (void **)&original_move_chain);
    forge_hook_create((void *)(base + 0x2f748c), check_mount_attachment, (void **)&original_attachment);
    forge_hook_create((void *)(base + 0xb1a2c), mount_reaction, (void **)&original_mount_reaction);
    forge_hook_create((void *)(base + 0x21a90), update_mount_camera, (void **)&original_mount_camera);
    forge_hook_create((void *)(base + 0x172bf0), monster_hit, (void **)&original_monster_hit);
    forge_hook_create((void *)(base + 0x9d6f8), register_monster_damage, (void **)&original_monster_damage);
    forge_hook_create((void *)(base + 0x176ad0), hunter_hit, (void **)&original_hunter_hit);
    forge_hook_create((void *)(base + 0x67d10), mount_candidate, (void **)&original_mount_candidate);
    if (original_action && original_move_chain && original_attachment && original_mount_reaction
            && original_mount_camera && original_monster_hit && original_monster_damage && original_hunter_hit
            && original_mount_candidate) {
        main_base = base;
        bool loaded = load_ride_config();
        if (ride_config.show_prompts >= 1.0f)
            init_ride_hud(base);
        forge_log(1, "[rathian-ride] config %s, ground %d%%, duration %ds, melee %d, projectile %d",
                  loaded ? "from INI" : "defaults", (int32_t)ride_config.ground_mount_percent,
                  (int32_t)ride_config.duration_seconds, (int32_t)ride_config.melee_bonus,
                  (int32_t)ride_config.projectile_bonus);
        forge_log(1, "[rathian-ride] multi-monster; left stick, ZR charge, X/Y attack, B dismount");
    }
}

EXPORT void forge_onUpdate(float dt)
{
    if (!main_base)
        return;
    ride_step = dt > 0.0f ? clamp_value(dt, 0.0f, 4.0f) : 0.0f;
    bool zr_down = forge_input_isDown(BUTTON_ZR);
    bool x_down = forge_input_isDown(BUTTON_X);
    bool y_down = forge_input_isDown(BUTTON_Y);
    bool b_down = forge_input_isDown(BUTTON_B);
    bool a_down = forge_input_isDown(BUTTON_A);
    bool charge = zr_down && !zr_held;
    bool melee = x_down && !x_held;
    bool secondary = y_down && !y_held;
    bool dismount = b_down && !b_held;
    bool interact = a_down && !a_held;
    zr_held = zr_down;
    x_held = x_down;
    y_held = y_down;
    b_held = b_down;
    a_held = a_down;

    uint32_t player = hunt_player();
    if (!player && local_hunter) {
        for (uint32_t i = 0; i < sizeof(remainders) / sizeof(remainders[0]); ++i)
            remainders[i].actor = 0;
    }
    local_hunter = player;
    update_mount_windows(player);
    uint32_t enemy = player ? mounted_monster(player) : 0;
    if (!enemy) {
        // Look up the live object before undoing a root-motion override.
        if ((charge_active && !native_charge) || walking) {
            uint32_t manager = READ(uint32_t, main_base + ENEMY_MANAGER);
            if (actor_address(manager)) {
                for (uint32_t slot = 0; slot < 10; ++slot) {
                    if (READ(uint32_t, manager + 28 + 4 * slot) == mount) {
                        stop_charge(mount);
                        stop_walk(mount);
                        break;
                    }
                }
            }
        }
        release();
        update_ride_hud(update_mount_prompt(player, interact));
        return;
    }
    if (ram_impact_pending && mount == enemy) {
        update_ride_hud(RIDE_PROMPT_NONE);
        finish_ram(player, enemy);
        return;
    }
    if (mount != enemy) {
        if (!READ(uint8_t, enemy + ENEMY_RIDE_READY))
            return;
        rider = player;
        mount = enemy;
        relay.actor = 0;
        ride_ticks = 0.0f;
        uint8_t species = READ(uint8_t, enemy + ENEMY_SPECIES);
        native_charge = species <= 2;
        rise_mount = ride_config.rise_controls >= 1.0f;
        READ(float, player + PLAYER_STRUGGLE) = 0.0f;
        READ(uint32_t, player + PLAYER_RIDE_REACTION) = 0;
        if (native_mount_input(READ(uint16_t, player + PLAYER_GROUP), READ(uint16_t, player + PLAYER_ACTION))) {
            ActionFn player_action = (ActionFn)(main_base + 0x2ab670);
            player_action(player, 1, MOUNTED_IDLE, 0);
        }
        original_move_chain(player, EMPTY_MOVE_CHAIN, 0);
        if (READ(uint8_t, enemy + ENEMY_ACTION) <= 9)
            issue_action(enemy, IDLE_ACTION);
        forge_log(1, "[rathian-ride] mounted actor %08x, rider %08x, species %d:%d", enemy, player,
                  species, READ(uint8_t, enemy + ENEMY_SUBSPECIES));
    }

    if (dt > 0.0f)
        ride_ticks += dt;
    bool timed_out = ride_config.duration_seconds > 0.0f && ride_ticks >= ride_config.duration_seconds * 60.0f;
    if (dismount || timed_out) {
        update_ride_hud(RIDE_PROMPT_NONE);
        if (dismount || ride_config.log_buildup)
            forge_log(1, "[rathian-ride] %s dismount actor %08x after %d ticks",
                      timed_out ? "timed" : "manual", enemy, (int32_t)ride_ticks);
        stop_charge(enemy);
        stop_walk(enemy);
        release();
        ActionFn player_action = (ActionFn)(main_base + 0x2ab670);
        player_action(player, DISMOUNT_GROUP, DISMOUNT_ACTION, 0);
        return;
    }
    update_ride_hud(!rise_mount ? RIDE_PROMPT_LEGACY
                    : ride_config.hold_r_to_move >= 1.0f ? RIDE_PROMPT_HOLD : RIDE_PROMPT_RIDING);
    const RideActions *actions = actions_for(enemy);
    uint8_t move_id = actions->move;
    uint16_t move_action = (uint16_t)(move_id << 8) | 2;
    uint16_t primary_action = (uint16_t)(actions->primary << 8) | 7;
    uint16_t secondary_action = (uint16_t)(actions->secondary << 8) | 7;
    uint16_t action = READ(uint16_t, enemy + ENEMY_ACTION);
    uint16_t requested_attack = secondary ? secondary_action : (melee ? primary_action : 0);
    float x = 0.0f, y = 0.0f;
    forge_input_getStickL(&x, &y);
    if (rise_mount) {
        update_orbit(enemy);
        queued_attack_ticks -= ride_step;
        if (queued_attack_ticks <= 0.0f)
            queued_attack = 0;
        if ((action & 255) >= 10) {
            stop_charge(enemy);
            stop_walk(enemy);
            active_attack = 0;
            queued_attack = 0;
            return;
        }
    }
    bool ground_charge = charge_active && !native_charge && (action & 255) <= 2;
    bool continuing_attack = rise_mount && !charge_active && (action & 255) == 7;
    if (active_attack && (action == active_attack || ground_charge || continuing_attack)) {
        if (charge_active) {
            aim_charge(enemy);
            float last_x = charge_position[0], last_z = charge_position[1];
            if (charge_hit_wall(enemy)) {
                update_ride_hud(RIDE_PROMPT_NONE);
                ActionFn player_action = (ActionFn)(main_base + 0x2ab670);
                stop_charge(enemy);
                issue_action(enemy, WALL_TOPPLE_ACTION);
                player_action(player, 1, 69, 0);
                release();
                return;
            }
            charge_hit_monsters(enemy, last_x, last_z);
            if (ram_impact_pending) {
                update_ride_hud(RIDE_PROMPT_NONE);
                finish_ram(player, enemy);
                return;
            }
        }
        uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
        uint8_t finishing_phase = action == primary_action ? 2 : 1;
        bool animation_finished = native_charge && attack_ticks >= 20.0f
            && READ(uint8_t, status + ENEMY_ACTION_PHASE) == finishing_phase
            && (READ(uint8_t, enemy + ANIMATION_FLAGS) & 4) != 0;
        animation_finished |= continuing_attack && pilot_attack_done;
        attack_ticks += READ(float, enemy + ACTOR_FRAME_DELTA);
        // The stock mounting state can keep a finished attack in its action slot.
        float limit = charge_active ? (native_charge ? ride_config.rath_charge_frames : ride_config.charge_frames)
                                  : (active_attack == primary_action ? ride_config.primary_max_frames
                                                                     : ride_config.secondary_max_frames);
        if (!animation_finished && attack_ticks < limit) {
            if (ground_charge) {
                if ((action & 255) != 2)
                    issue_action(enemy, move_action);
                accelerate_charge(enemy, has_move_input(x * x + y * y));
            }
            if (continuing_attack && requested_attack && ride_config.attack_buffer_frames > 0.0f) {
                queued_attack = requested_attack;
                queued_attack_ticks = ride_config.attack_buffer_frames;
            }
            return;
        }
        bool resume_walk = ground_charge && (action & 255) == 2 && rise_mount;
        stop_charge(enemy);
        if (resume_walk) {
            walking = true;
            native_walking_scale = charge_motion_scale;
            walking_speed = clamp_value(charge_applied_scale / charge_motion_scale, 0.0f, 1.0f);
            walking_scale = READ(float, enemy + ROOT_MOTION_SCALE);
        } else {
            issue_action(enemy, IDLE_ACTION);
            action = IDLE_ACTION;
        }
    }
    stop_charge(enemy);
    active_attack = 0;
    if (charge) {
        bool reuse_walk = !native_charge && walking && (action & 255) == 2;
        charge_start_speed = reuse_walk ? walking_speed : 0.28f;
        stop_walk(enemy);
        queued_attack = 0;
        charge_travel = 0.0f;
        charge_stall_ticks = 0.0f;
        ram_impact_pending = false;
        charge_position[0] = READ(float, enemy + 0x40);
        charge_position[1] = READ(float, enemy + 0x48);
        active_attack = native_charge ? NATIVE_CHARGE_ACTION : move_action;
        charge_active = true;
        attack_ticks = 0.0f;
        uint32_t status = READ(uint32_t, enemy + ENEMY_STATUS);
        charge_yaw = READ(uint16_t, status + 0x54);
        float half = (float)(int16_t)charge_yaw * (0.5f / ANGLE_TO_HEADING);
        charge_heading[0] = ride_sin(half);
        charge_heading[1] = ride_sin(half + 0.5f * PI);
        aim_charge(enemy);
        if (!reuse_walk)
            issue_action(enemy, active_attack);
        if (!native_charge) {
            charge_motion_scale = READ(float, enemy + ROOT_MOTION_SCALE);
            if (charge_motion_scale <= 0.0f)
                charge_motion_scale = 1.0f;
            accelerate_charge(enemy, has_move_input(x * x + y * y));
        }
        forge_log(1, "[rathian-ride] charge actor %08x action %04x", enemy, READ(uint16_t, enemy + ENEMY_ACTION));
        return;
    }
    if (requested_attack || queued_attack) {
        active_attack = requested_attack ? requested_attack : queued_attack;
        queued_attack = 0;
        pilot_attack_done = false;
        stop_walk(enemy);
        attack_ticks = 0.0f;
        move_goal(enemy, 0.0f, 1.0f);
        issue_action(enemy, active_attack);
        forge_log(1, "[rathian-ride] attack actor %08x action %04x", enemy, READ(uint16_t, enemy + ENEMY_ACTION));
        return;
    }
    if (rise_mount) {
        drive_rise_mount(enemy, action, move_action, x, y);
        return;
    }
    float deadzone = ride_config.stick_deadzone;
    if (x > deadzone || x < -deadzone || y > deadzone || y < -deadzone) {
        move_goal(enemy, -x, y);
        if (action != move_action) {
            issue_action(enemy, move_action);
            forge_log(1, "[rathian-ride] move actor %08x action %04x", enemy, READ(uint16_t, enemy + ENEMY_ACTION));
        }
    } else if (action == move_action) {
        issue_action(enemy, IDLE_ACTION);
    }
}
