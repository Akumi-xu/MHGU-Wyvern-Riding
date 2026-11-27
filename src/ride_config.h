#ifndef RIDE_CONFIG_H
#define RIDE_CONFIG_H

#include <stdbool.h>

typedef struct {
    float ground_mount_percent;
    float ground_shots;
    float jump_reference;
    float duration_seconds;
    float log_buildup;
    float melee_bonus;
    float projectile_bonus;
    float charge_bonus;
    float charge_impact_damage;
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
    float attack_buffer_frames;
    float charge_scale;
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
