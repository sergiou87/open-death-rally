#ifndef RACERUN_H
#define RACERUN_H

#include "race.h"

/* Track pickup kinds */
#define PICKUP_AMMO             1
#define PICKUP_TURBO            2
#define PICKUP_MONEY            3
#define PICKUP_DRUGS            4
#define PICKUP_REPAIR_SMALL     5
#define PICKUP_SECRET           6
#define PICKUP_MONEY_LARGE      7
#define PICKUP_REPAIR_LARGE     8

struct RaceEffect {
    int x;
    int y;
    int frame;
    unsigned age;
};

struct RacePickup {
    int x;
    int y;
    int active_kind;
    int respawn_ticks;
    int frame;
    int label_ticks;
    int kind;
    int value;
    unsigned char background[256];
};

extern struct RacePickup race_pickups[20];
extern struct RaceEffect race_effects[32];
extern int race_target_slots[4];
extern int race_loop_index;
extern float race_time_scale;
extern int race_quit_state;
extern int camera_x;
extern int camera_y;
extern int pickup_spawn_cooldown;
extern int secret_pickup_spawned;
extern int camera_target_lead_y;
extern int camera_target_lead_x;
extern int prev_camera_target_lead_y;
extern int prev_camera_target_lead_x;
extern int camera_lead_y;
extern int camera_lead_x;
extern int camera_lead_steps;
extern int viewport_width;
extern int viewport_half_width;
extern int viewport_height;
extern int viewport_half_height;
extern int hud_panel_width;
extern int active_effect_count;
extern int eliminated_car_count;
extern int duke_taunt_played;
extern int cheat_god_mode;
extern int cheat_infinite_ammo;
extern int cheat_infinite_turbo;
extern int player_turbo_ticks;
extern int horizon_view_enabled;
extern int race_finish_countdown;
extern int race_winner_finished;
extern int race_frame_counter;
extern int start_light_stage;
extern int low_health_warned;
extern int critical_health_warned;
extern int lap_record_announce_delay;
extern int start_horn_played;
extern int player_ai_autopilot;
extern int race_elapsed_ticks;
extern int race_control_tick;
extern int lap_time_display_ticks;
extern int current_lap_ticks;
extern int last_lap_ticks;
extern int race_clock_ticks;
extern int engine_sound_pitch;
extern volatile int pending_race_ticks;
extern volatile int race_checkpoint_count;
extern int selected_race_class;

void initialize_race_pickups(void);
void initialize_race_runtime(void);
void update_race_camera(void);
void update_race_effects(void);
void update_pickup_labels(void);
void update_car_control_sounds(void);
void update_catchup_speed(void);
void update_race_clock(void);
void update_race_clock_ticks(void);
void draw_race_hud_status(void);
void update_destroyed_car_order(void);

struct TrackObstacle {
    int x, y, sprite_type, anim_dir;
    int kind, anim_frame, splatted, anim_tick;
};

extern struct TrackObstacle track_obstacles[20];
void check_track_obstacle_hits(void);
void update_race_mines(void);
void draw_race_cars(void);
void fire_race_car_weapon(void);
void update_ai_car_controls(void);
void show_race_key_definitions(void);
extern char track_info_filename[13];
void load_track_info(void);
void reverse_track_data(void);

#endif
