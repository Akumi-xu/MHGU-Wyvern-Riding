#include "ride_config.h"

#include <stddef.h>
#include <stdint.h>

extern void *fopen(const char *, const char *);
extern uint32_t fread(void *, uint32_t, uint32_t, void *);
extern int fclose(void *);

RideConfig ride_config = {
    .ground_mount_percent = 25.0f,
    .ground_shots = 1.0f,
    .jump_reference = 0.0f,
    .duration_seconds = 30.0f,
    .cooldown_seconds = 300.0f,
    .log_buildup = 0.0f,
    .melee_bonus = 89.0f,
    .projectile_bonus = 119.0f,
    .charge_bonus = 0.0f,
    .charge_impact_damage = 100.0f,
    .hit_impact_sound = 1.0f,
    .hit_impact_gain_db = 8.0f,
    .hit_impact_effect_scale = 1.75f,
    .hit_impact_rumble = 0.78f,
    .finisher_hit_gain = 25.0f,
    .finisher_damage_bonus = 40.0f,
    .finisher_target_range = 2400.0f,
    .ready_seconds = 15.0f,
    .relay_distance = 800.0f,
    .show_prompts = 1.0f,
    .stick_deadzone = 0.2f,
    .move_goal_distance = 1100.0f,
    .primary_max_frames = 140.0f,
    .secondary_max_frames = 200.0f,
    .rise_controls = 1.0f,
    .hold_r_to_move = 0.0f,
    .steering_speed = 260.0f,
    .walk_accel_frames = 10.0f,
    .walk_brake_frames = 8.0f,
    .small_beast_run_rate = 1.5f,
    .rath_run_rate = 0.65f,
    .attack_buffer_frames = 14.0f,
    .charge_windup_scale = 2.5f,
    .charge_scale = 1.9f,
    .rath_charge_scale = 1.12f,
    .wall_hits_to_dismount = 3.0f,
    .wall_rebound_distance = 120.0f,
    .wall_rebound_frames = 30.0f,
    .wall_impact_sound = 1.0f,
    .wall_impact_gain_db = 10.0f,
    .wall_impact_effect_scale = 2.25f,
    .wall_impact_rumble = 0.85f,
    .wall_stall_frames = 6.0f,
    .charge_frames = 64.0f,
    .charge_ramp_frames = 9.0f,
    .rath_charge_frames = 88.0f,
    .wall_distance = 480.0f,
    .rath_wall_distance = 400.0f,
    .camera_distance = 2.4f,
    .camera_height = 400.0f,
    .camera_side_distance = 1250.0f,
    .camera_fov_distance = 1000.0f,
    .camera_fov = 50.0f,
    .camera_wall_fov = 60.0f,
    .orbit_speed = 145.0f,
    .camera_response = 12.0f,
};

typedef struct {
    char section[12];
    char key[24];
    size_t offset;
    float min, max;
} Option;

#define OPTION(section, key, member, min, max) \
    {section, key, offsetof(RideConfig, member), min, max}

static const Option options[] = {
    OPTION("Mount", "GroundMountPercent", ground_mount_percent, 0, 1000),
    OPTION("Mount", "GroundShots", ground_shots, 0, 1),
    OPTION("Mount", "JumpReference", jump_reference, 0, 255),
    OPTION("Mount", "DurationSeconds", duration_seconds, 0, 600),
    OPTION("Mount", "CooldownSeconds", cooldown_seconds, 0, 3600),
    OPTION("Mount", "ReadySeconds", ready_seconds, 1, 60),
    OPTION("Mount", "LogBuildup", log_buildup, 0, 1),
    OPTION("Damage", "MeleeBonus", melee_bonus, 0, 5000),
    OPTION("Damage", "ProjectileBonus", projectile_bonus, 0, 5000),
    OPTION("Damage", "ChargeBonus", charge_bonus, 0, 5000),
    OPTION("Damage", "ChargeImpactDamage", charge_impact_damage, 0, 5000),
    OPTION("Damage", "HitImpactSound", hit_impact_sound, 0, 1),
    OPTION("Damage", "HitImpactGainDb", hit_impact_gain_db, 0, 16),
    OPTION("Damage", "HitImpactEffectScale", hit_impact_effect_scale, 0, 4),
    OPTION("Damage", "HitImpactRumble", hit_impact_rumble, 0, 1),
    OPTION("Finisher", "HitGaugePercent", finisher_hit_gain, 0, 100),
    OPTION("Finisher", "DamageBonus", finisher_damage_bonus, 0, 5000),
    OPTION("Finisher", "TargetRange", finisher_target_range, 500, 5000),
    OPTION("Charge", "RelayDistance", relay_distance, 250, 2200),
    OPTION("Controls", "ShowPrompts", show_prompts, 0, 1),
    OPTION("Controls", "StickDeadzone", stick_deadzone, 0.02, 0.95),
    OPTION("Controls", "MoveGoalDistance", move_goal_distance, 100, 5000),
    OPTION("Controls", "PrimaryMaxFrames", primary_max_frames, 20, 600),
    OPTION("Controls", "SecondaryMaxFrames", secondary_max_frames, 20, 600),
    OPTION("Controls", "RiseControls", rise_controls, 0, 1),
    OPTION("Controls", "HoldRToMove", hold_r_to_move, 0, 1),
    OPTION("Controls", "SteeringSpeed", steering_speed, 60, 720),
    OPTION("Controls", "AccelerationFrames", walk_accel_frames, 1, 60),
    OPTION("Controls", "BrakingFrames", walk_brake_frames, 1, 60),
    OPTION("Controls", "SmallBeastRunRate", small_beast_run_rate, 1, 2),
    OPTION("Controls", "RathRunRate", rath_run_rate, 0.4f, 1),
    OPTION("Controls", "AttackBufferFrames", attack_buffer_frames, 0, 30),
    OPTION("Charge", "WindupSpeedMultiplier", charge_windup_scale, 1, 3),
    OPTION("Charge", "GroundSpeedMultiplier", charge_scale, 0.1, 4),
    OPTION("Charge", "RathSpeedMultiplier", rath_charge_scale, 0.1, 4),
    OPTION("Charge", "WallHitsToDismount", wall_hits_to_dismount, 1, 10),
    OPTION("Charge", "WallReboundDistance", wall_rebound_distance, 0, 220),
    OPTION("Charge", "WallReboundFrames", wall_rebound_frames, 12, 60),
    OPTION("Charge", "WallImpactSound", wall_impact_sound, 0, 1),
    OPTION("Charge", "WallImpactGainDb", wall_impact_gain_db, 0, 16),
    OPTION("Charge", "WallImpactEffectScale", wall_impact_effect_scale, 0, 4),
    OPTION("Charge", "WallImpactRumble", wall_impact_rumble, 0, 1),
    OPTION("Charge", "WallStallFrames", wall_stall_frames, 0, 12),
    OPTION("Charge", "GroundMaxFrames", charge_frames, 20, 600),
    OPTION("Charge", "GroundRampFrames", charge_ramp_frames, 1, 30),
    OPTION("Charge", "RathMaxFrames", rath_charge_frames, 20, 600),
    OPTION("Charge", "GroundWallDistance", wall_distance, 100, 800),
    OPTION("Charge", "RathWallDistance", rath_wall_distance, 100, 800),
    OPTION("Camera", "DistanceMultiplier", camera_distance, 1, 6),
    OPTION("Camera", "HeightOffset", camera_height, 0, 1500),
    OPTION("Camera", "SideViewThreshold", camera_side_distance, 0, 3500),
    OPTION("Camera", "WideFovThreshold", camera_fov_distance, 0, 3500),
    OPTION("Camera", "MinFov", camera_fov, 10, 100),
    OPTION("Camera", "WallMinFov", camera_wall_fov, 10, 100),
    OPTION("Camera", "OrbitSpeed", orbit_speed, 30, 400),
    OPTION("Camera", "FollowResponse", camera_response, 3, 40),
};

static bool equal(const char *first, const char *second)
{
    while (*first && *first == *second) {
        ++first;
        ++second;
    }
    return *first == *second;
}

static char *trim_start(char *s)
{
    while (*s == ' ' || *s == '\t')
        ++s;
    return s;
}

static void trim_end(char *first, char *last)
{
    while (last > first && (last[-1] == ' ' || last[-1] == '\t' || last[-1] == '\r'))
        --last;
    *last = '\0';
}

static bool parse_number(const char *s, float *result)
{
    float value = 0.0f;
    float scale = 1.0f;
    bool decimal = false;
    bool digits = false;
    if (*s == '+')
        ++s;
    for (; *s; ++s) {
        if (*s == '.' && !decimal) {
            decimal = true;
            continue;
        }
        if (*s < '0' || *s > '9' || value >= 100000.0f)
            return false;
        digits = true;
        if (decimal) {
            scale *= 0.1f;
            value += scale * (float)(*s - '0');
        } else {
            value = value * 10.0f + (float)(*s - '0');
        }
    }
    *result = value;
    return digits;
}

bool load_ride_config(void)
{
    static char buffer[8192];
    void *file = fopen("app:/nativeNX/plugins/rathian_ride.ini", "rb");
    if (!file)
        return false;
    uint32_t size = fread(buffer, 1, sizeof(buffer), file);
    if (fclose(file) != 0 || !size || size >= sizeof(buffer))
        return false;

    char *line = buffer;
    if (size >= 3 && (uint8_t)line[0] == 0xef && (uint8_t)line[1] == 0xbb && (uint8_t)line[2] == 0xbf)
        line += 3;
    const char *section = "";
    char *limit = buffer + size;
    while (line < limit) {
        char *begin = trim_start(line);
        while (line < limit && *line != '\n')
            ++line;
        char *end = line++;
        trim_end(begin, end);
        if (*begin == '[') {
            char *name = ++begin;
            while (*begin && *begin != ']')
                ++begin;
            bool closed = *begin == ']';
            trim_end(name, begin);
            section = closed ? name : "";
            continue;
        }

        char *key_end = begin;
        while (*key_end && *key_end != '=' && *key_end != ';' && *key_end != '#')
            ++key_end;
        if (*key_end != '=')
            continue;
        char *value = trim_start(key_end + 1);
        trim_end(begin, key_end);
        end = value;
        while (*end && *end != ';' && *end != '#')
            ++end;
        trim_end(value, end);

        float number;
        if (!parse_number(value, &number))
            continue;
        for (size_t i = 0; i < sizeof(options) / sizeof(options[0]); ++i) {
            const Option *option = &options[i];
            if (equal(option->section, section) && equal(option->key, begin)
                    && number >= option->min && number <= option->max) {
                *(float *)((char *)&ride_config + option->offset) = number;
                break;
            }
        }
    }
    return true;
}
