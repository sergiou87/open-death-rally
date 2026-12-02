#ifndef RACE_H
#define RACE_H

/* Playable car model indices */
#define CAR_VAGABOND        0
#define CAR_DERVISH         1
#define CAR_SENTINEL        2
#define CAR_SHRIEKER        3
#define CAR_WRAITH          4
#define CAR_DELIVERATOR     5

/* Championship race classes */
#define RACE_CLASS_EASY     0
#define RACE_CLASS_MEDIUM   1
#define RACE_CLASS_HARD     2
#define RACE_CLASS_FINAL    3

struct RaceCarVisual {
    int model;
    float max_speed;
    float base_max_speed;
    float tire_grip;
    float weight;
    float accel_rate;
    int damage;
    int armor;
    int drunk;
    int special_sprite;
    int side_bomb_count;
    int board_variant;
    int ammo;
    int turbo_fuel;
    int color_r;
    int color_g;
    int color_b;
    char name[12];
    int money_pickups;
    int finish_position;
    int turbo_active;
    int flame_frame_count;
    int flame_index;
    int flame_x[4];
    int flame_y[4];
    int flame_types[4];
};

struct RaceState {
    char name[12];
    int money_pickups;
    int health;
    int engine;
    int tires;
    int armor;
    int drunk;
    int special_sprite;
    int side_bomb_count;
    int board_variant;
    int model;
    int color_r;
    int color_g;
    int color_b;
    int finish_position;
    int difficulty;
    int reverse_track;
    int weapons_enabled;
    int money_pickup_value;
};

extern struct RaceCarVisual race_cars[];
extern float model_damage_factors[7];
extern char race_keyboard_names[256][15];
extern char race_joystick_names[13][15];
extern unsigned char race_saved_screen[64000];
void prepare_race_cars(void);
extern struct RaceState race_states[4];
extern int current_racer;
extern unsigned char hud_board[0x3200];
extern unsigned char *race_marker_graphics;
extern unsigned char damage_board[];
extern unsigned char big_number_graphics[];
extern unsigned char small_font_graphics[];
void draw_small_text(int offset, const char *text);
void draw_small_menu_text(unsigned char *buffer, const char *text);
void draw_overlay_text(int x, int y, const char *text);
void draw_overlay_text_px(int px, int y, const char *text);
extern unsigned char position_number_graphics[];
extern unsigned char own_number_graphics[];
extern unsigned char other_number_graphics[];
extern unsigned char *goal_number_graphics;
extern unsigned char *side_bomb_graphics;
extern unsigned char small_bar_graphics[];
extern unsigned char split_small_bars[4][2048];
extern unsigned char percent_sign_graphics[];
int draw_hud_number(const unsigned char *glyphs, int width, int height, int value,
                    int first_glyph, int offset, int align, int adjust);

void load_hud_graphics(void);
void initialize_race_states(void);
extern unsigned char *race_car_graphics;
extern char car_asset_prefixes[7][14];
void load_race_car_graphics(void);

#pragma pack(push, 1)
struct CarWheelPos {
    float x;
    float y;
    float prev_x;
    float prev_y;
};

struct NetworkRaceCar {
    int checkpoint;
    int screen_x;
    int screen_y;
    int animation_frame;
    int sprite_offset;
    int wall_hit;
    int col_flag_x;
    int col_flag_y;
    int control_flags[34];
    float ai_turn_rate;
    float angle;
    float speed;
    float x;
    float y;
    float slip;
    float steer;
    float bumper_x1;
    float bumper_y1;
    float bumper_x2;
    float bumper_y2;
    unsigned char reserved_d4[40];
    float drift_x;
    float drift_y;
    float spin;
    unsigned char lap;
    unsigned char race_position;
    int finished;
    struct CarWheelPos wheels[4];
    float prev_x;
    float prev_y;
    float prev_angle;
    float vel_x;
    float vel_y;
    unsigned char reserved_162[16];
    int hit_x;
    int hit_y;
    int hit_cooldown;
    int ai_reverse_ticks;
    int ai_brake_ticks;
    int ai_overtake_ticks;
    int ai_overtake_dir;
    int wall_surface;
    int ai_stuck_a;
    int ai_stuck_b;
    int engine_pitch_base;
    int engine_pitch_scale;
    int ai_mine_cooldown;
    int mine_ticks;
    int shot_frame;
    int shot_frame_2;
    int shot_frame_3;
    int flame_pending;
    int shot_x;
    int shot_y;
    int shot_x_2;
    int shot_y_2;
    int shot_x_3;
    int shot_y_3;
    int flame_x;
    int flame_y;
    int burn_frame;
    unsigned burn_ticks;
    int smoke_frame[15];
    int smoke_frame_2[15];
    int smoke_x[15];
    int smoke_x_2[15];
    int smoke_y[15];
    int smoke_y_2[15];
    int smoke_count;
    int drug_ticks;
    int spin_ticks;
    int control_sound_active;
    int ai_turbo_active;
};
#pragma pack(pop)

extern struct NetworkRaceCar network_race_cars[];
extern int network_racer;
extern int race_car_count;

typedef void (*RaceOverlayRedrawFn)(void);
void set_race_overlay_redraw(RaceOverlayRedrawFn fn);
void show_race_pause_menu(void);
void apply_network_race_packet(void);
void update_player_car_order(void);
extern unsigned char *race_frame_buffer;
void draw_car_flame(void);
void draw_car_shots(void);
void draw_car_smoke(void);

#endif
