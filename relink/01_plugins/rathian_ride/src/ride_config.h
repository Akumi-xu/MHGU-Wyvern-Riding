#ifndef RIDE_CONFIG_H
#define RIDE_CONFIG_H

#include <stdbool.h>

typedef struct {
    float ground_mount_percent;
    float ground_shots;
    float jump_reference;
    float duration_seconds;
    float cooldown_seconds;
    float log_buildup;
    float melee_bonus;
    float projectile_bonus;
    float charge_bonus;
    float charge_impact_damage;
    float hit_impact_sound;
    float hit_impact_gain_db;
    float hit_impact_effect_scale;
    float hit_impact_rumble;
    float finisher_hit_gain;
    float finisher_damage_bonus;
    float finisher_target_range;
    float ready_seconds;
    float relay_distance;
    float show_prompts;
    float stick_deadzone;
    float move_goal_distance;
    float primary_max_frames;
    float secondary_max_frames;
    float rise_controls;
    float hold_r_to_move;
    float steering_speed;
    float walk_accel_frames;
    float walk_brake_frames;
    float small_beast_run_rate;
    float rath_run_rate;
    float attack_buffer_frames;
    float charge_windup_scale;
    float charge_scale;
    float rath_charge_scale;
    float wall_hits_to_dismount;
    float wall_rebound_distance;
    float wall_rebound_frames;
    float wall_impact_sound;
    float wall_impact_gain_db;
    float wall_impact_effect_scale;
    float wall_impact_rumble;
    float wall_stall_frames;
    float charge_frames;
    float charge_ramp_frames;
    float rath_charge_frames;
    float wall_distance;
    float rath_wall_distance;
    float camera_distance;
    float camera_height;
    float camera_side_distance;
    float camera_fov_distance;
    float camera_fov;
    float camera_wall_fov;
    float orbit_speed;
    float camera_response;
} RideConfig;

extern RideConfig ride_config;
bool load_ride_config(void);

#endif
