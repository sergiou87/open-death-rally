#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "blit.h"
#include "controls.h"
#include "glyphs.h"
#include "splitscreen.h"
#include "vga.h"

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

#pragma pack(push, 1)
struct RaceCarFull {
    int checkpoint;
    int screen_x;
    int screen_y;
    int animation_frame;
    int sprite_offset;
    int wall_hit;
    int col_flag_x;
    int control_flags[33];
    int input_head;
    int input_cursor;
    float ai_turn_rate;
    float angle;
    float speed;
    float x;
    float y;
    unsigned char reserved_bc[64];
    float drift_x;
    float drift_y;
    float spin;
    unsigned char lap;
    unsigned char race_position;
    int finished;
    unsigned char reserved_10e[64];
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
    unsigned char reserved_18a[4];
    int wall_surface;
    int wall_hits;
    int car_hits;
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
    unsigned char reserved_34a[4];
    int drug_ticks;
    int spin_ticks;
    int control_sound_active;
    int ai_turbo_active;
};
#pragma pack(pop)

typedef void (*TickTimerHandler)(void);

extern struct RaceCarVisual race_cars[];
extern struct RaceCarFull network_race_cars[];
extern int race_disconnect_status;

extern int current_racer;
extern int race_car_count;
extern int network_racer;
extern int multiplayer_enabled;
extern int windows_mode;
extern char track_prefix[];
extern int race_cheat_override;
extern int reverse_track;
extern int track_decorations_enabled;
extern int viewport_width;
extern int viewport_half_width;
extern int viewport_height;
extern int viewport_half_height;
extern int hud_panel_width;
extern int horizon_view_enabled;
extern int race_music_enabled;
extern int race_sfx_enabled;
extern int race_hud_minimized;
extern int race_shadows_enabled;
extern int camera_x;
extern int camera_y;
extern int race_winner_finished;
extern int race_frame_counter;
extern int race_skid_sound_active;
extern int start_light_stage;
extern int lap_record_announce_delay;
extern int engine_sound_pitch;

extern int menu_sound_volume;
extern int music_volume;

extern void (*keyboard_abort_handler)(void);
extern int network_race_disconnected;
extern int overlay_slide_step;
extern volatile int pending_race_ticks;
extern int next_network_send_tick;
extern volatile int race_network_output_active;
#define race_network_sync_active race_network_output_active
extern volatile int race_network_input_active;
extern volatile int race_total_ticks;
extern volatile int race_frame_ticks;
extern int race_finish_countdown;
extern int race_crash_volume;
extern int race_skid_volume;
extern int current_lap_ticks;
extern int race_elapsed_ticks;
extern int race_control_tick;
extern int last_lap_ticks;
extern int race_input_suspended;
extern int race_clock_ticks;
extern int network_race_aborted;
extern int lap_time_display_ticks;
extern int player_ai_autopilot;
extern int lr1_width;
extern int race_tab_held;
extern int vai_height;
extern int track_palette_count;
extern int track_render_index;
extern int lr1_height;
extern int race_quit_state;
extern int mask_width;
extern int mask_height;
extern int vai_width;
extern int game_menu_ready;

extern unsigned char *splat_graphics[2];
extern unsigned char *rocket_graphics[2];
extern unsigned char *flame_graphics[6];
extern unsigned char *side_bomb_graphics;
extern unsigned char *obstacle_graphics;
extern unsigned char *goal_number_graphics;
extern unsigned char *pedestrian_graphics;
extern unsigned char *damage_slider_graphic;
extern unsigned char *message_overlay_source;
extern unsigned char *flash_graphic;
extern unsigned char *lr1_buffer;
extern unsigned char *track_image;
extern unsigned char *track_scene_textures;
extern unsigned char *mask_buffer;
extern unsigned char *smoke_graphics;
extern unsigned char *burn_graphics;
extern unsigned char *lamp_graphic;
extern unsigned char *message_overlay_buffer;
extern unsigned char *race_car_graphics;
extern unsigned char *vai_buffer;
extern unsigned char *explosion_graphics;
extern unsigned char *race_frame_buffer;
extern unsigned char *race_marker_graphics;
extern unsigned char *shot_graphics;
extern unsigned char *mine_graphics;

void *allocate_memory(int size);
void free_memory(void *ptr);
void prepare_race_cars(void);
void initialize_race_states(void);
void race_tick_handler(void);
void prepare_race_positions(void);
void reset_race_overlays(void);
void update_race_clock(void);
void update_race_clock_ticks(void);
void draw_race_hud(void);
void draw_flash_overlay_left(void);
void draw_lamp_overlay(void);
void load_track_assets(void);
void send_race_car_state(void);
void receive_network_race_inputs(void);
void initialize_trig_tables(void);
void release_auxiliary_buffers(void);
void draw_warped_view(void);
void fade_race_screen_and_audio_out(void);
void prepare_race_palette(void);
void play_race_intro_effect(void);
void clear_vga(void);
void draw_zoomed_horizon(void);
void play_race_outro_effect(void);
void copy_overlay_buffer(void);
void draw_overlay_text(int x, int y, const char *text);
void draw_overlay_text_px(int px, int y, const char *text);
void show_picture_explosion(int auto_exit);
void run_picture_explosion(int mode);
typedef void (*RaceOverlayRedrawFn)(void);
void set_race_overlay_redraw(RaceOverlayRedrawFn fn);
void show_race_pause_menu(void);
void show_race_key_definitions(void);
void race_abort_handler(void);
void capture_race_screenshot(void);
void initialize_race_pickups(void);
void initialize_race_runtime(void);
void load_track_info(void);
void initialize_race_car_runtime(void);
void compute_track_vertex_shades(void);
void build_track_polygon_links(void);
void reverse_track_data(void);
void update_ai_car_controls(void);
void update_catchup_speed(void);
void update_car_physics(void);
void handle_car_collisions(void);
void update_race_camera(void);
void update_track_object_visibility(void);
void draw_track_shadows(void);
void draw_race_cars(void);
void fire_race_car_weapon(void);
void draw_car_flame(void);
void draw_car_shots(void);
void draw_car_smoke(void);
void draw_car_rocket(void);
void update_race_mines(void);
void update_race_effects(void);
void update_pickup_labels(void);
void update_race_pickups(void);
void collect_race_pickups(void);
void check_track_obstacle_hits(void);
void draw_track_obstacles(void);
void prepare_track_object_order(void);
void draw_track_objects(void);
void update_car_skidmarks(void);
void update_race_progress(void);
void update_player_car_order(void);
void update_destroyed_car_order(void);
void update_car_control_sounds(void);
void update_race_cheats(void);
void set_vga_mode(void);
void program_pit(int rate, int vsync);
#pragma aux program_pit parm [eax] [ebx];
int timer_get_ticks(void);
void adjust_pit_period(void);
void enable_network_timer(TickTimerHandler handler);
void disable_network_timer(void);
void send_network_byte(int value);
void load_mixer_context(unsigned char first, const char *entry, unsigned char third,
                        const char *second_entry, unsigned char channels);
void start_sound_playback(void);
void stop_music(void);
void close_sound_driver(void);
void play_sound_effect(int channel, int sample, int mode, int volume, int pitch, int pan);
void update_mixer_channel(unsigned char channel, int first_scale, int second_scale, int step);
void stop_mixer_channel(unsigned char channel);
void set_master_gain(int gain);
void set_music_gain(int gain);
void set_effects_gain(int gain);
int get_music_position(void);
void set_music_position(int position);
void set_sound_rate(unsigned short rate);
int set_sound_toggle(unsigned char enabled);

static void draw_centered_overlay_line(int row, const char *text)
{
    int w = measure_race_text(text);
    int px = (192 - w) / 2;
    if (px < 0)
        px = 0;
    draw_overlay_text_px(px, row, text);
}

static void draw_race_over_overlay(void)
{
    char prompt[40];
    copy_overlay_buffer();
    draw_overlay_text(0, 0, "                                ");
    draw_overlay_text(0, 1, "                                ");
    draw_overlay_text(0, 2, "                                ");
    draw_overlay_text(0, 3, "      R A C E    O V E R !      ");
    draw_overlay_text(0, 4, "                                ");
    draw_overlay_text(0, 5, "                                ");
    draw_overlay_text(0, 6, "                                ");
    draw_overlay_text(0, 7, "                                ");
    snprintf(prompt, sizeof(prompt), "PRESS %s TO CONTINUE",
             input_inline_glyph(INPUT_ACTION_CONFIRM, "ENTER"));
    draw_centered_overlay_line(8, prompt);
}

static void draw_abort_race_overlay(void)
{
    copy_overlay_buffer();
    draw_overlay_text(0, 0, "                                ");
    draw_overlay_text(0, 1, "                                ");
    draw_overlay_text(0, 2, "                                ");
    draw_overlay_text(0, 3, race_cheat_override ?
        "      A B O R T   D E M O !     " :
        "      A B O R T   R A C E !     ");
    draw_overlay_text(0, 4, "                                ");
    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        draw_centered_overlay_line(5, GLYPH_TOK_CONFIRM ":YES / " GLYPH_TOK_BACK ":NO");
    } else {
        draw_overlay_text(0, 5, "             Y / N              ");
    }
    draw_overlay_text(0, 6, "                                ");
    draw_overlay_text(0, 7, "                                ");
    draw_overlay_text(0, 8, "                                ");
}

static void draw_connection_lost_overlay(void)
{
    char prompt[40];
    copy_overlay_buffer();
    draw_overlay_text(0, 0, "                                ");
    draw_overlay_text(0, 1, "                                ");
    draw_overlay_text(0, 2, "     M U L T I P L A Y E R      ");
    draw_overlay_text(0, 3, "      C O N N E C T I O N       ");
    draw_overlay_text(0, 4, "           L O S T !            ");
    draw_overlay_text(0, 5, "                                ");
    draw_overlay_text(0, 6, "                                ");
    draw_overlay_text(0, 7, "                                ");
    snprintf(prompt, sizeof(prompt), "PRESS %s TO ABORT",
             input_inline_glyph(INPUT_ACTION_CONFIRM, "ENTER"));
    draw_centered_overlay_line(8, prompt);
}

static void draw_welcome_overlay(void)
{
    char line[40];
    copy_overlay_buffer();
    draw_overlay_text(0, 0, "     WELCOME TO DEATH RALLY!    ");
    draw_overlay_text(0, 1, "                                ");
    draw_overlay_text(0, 2, " PRESS                          ");
    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        draw_overlay_text(3, 3, GLYPH_TOK_INFO "-INFO SCREEN");
        draw_overlay_text(3, 4, GLYPH_TOK_PAUSE "-PAUSE");
        draw_overlay_text(0, 5, "                                ");
        draw_overlay_text(0, 6, "                                ");
    } else {
        draw_overlay_text(0, 3, "    F1-INFO SCREEN              ");
        draw_overlay_text(0, 4, "   ESC-PAUSE                    ");
        draw_overlay_text(0, 5, "   TAB-TOGGLE STATUS BAR        ");
        draw_overlay_text(0, 6, "                                ");
    }
    draw_overlay_text(0, 7, "                                ");
    snprintf(line, sizeof(line), "PRESS %s TO CONTINUE",
             input_inline_glyph(INPUT_ACTION_CONFIRM, "ENTER"));
    draw_centered_overlay_line(8, line);
}

void run_race(int player_index, int car_count)
{
    char music_file[16];
    float abs_ratio, ratio;
    int saved_pos;
    int pause_abort_requested = 0;
    int start_pressed = 0;

    current_racer = player_index;
    race_car_count = car_count;
    prepare_race_cars();
    initialize_race_runtime();
    if (multiplayer_enabled) {
        track_palette_count = 0;
        track_render_index = 0;
        for (track_palette_count = 0; track_palette_count < race_car_count; ++track_palette_count)
            track_render_index += race_cars[track_palette_count].color_r;
        for (track_palette_count = 0; track_palette_count < race_car_count; ++track_palette_count)
            track_render_index += race_cars[track_palette_count].color_g;
        for (track_palette_count = 0; track_palette_count < race_car_count; ++track_palette_count)
            track_render_index += race_cars[track_palette_count].color_b;
        srand(track_render_index);
        race_network_sync_active = 0;
        race_network_input_active = 1;
        network_race_disconnected = 0;
        network_race_aborted = 0;
        next_network_send_tick = 0;
    } else {
        race_network_sync_active = 0;
        race_network_input_active = 0;
        network_race_disconnected = 0;
        network_race_aborted = 0;
        next_network_send_tick = 0;
    }
    enable_network_timer(race_tick_handler);
    load_track_info();
    track_image = allocate_memory(mask_width * mask_height);
    mask_buffer = allocate_memory(mask_width * mask_height);
    vai_buffer = allocate_memory(vai_width * vai_height);
    lr1_buffer = allocate_memory(lr1_width * lr1_height);
    track_scene_textures = allocate_memory(0x5f370);
    race_frame_buffer = (unsigned char *)allocate_memory(512 * 440 + 0x200) + 0x200;
    race_car_graphics = allocate_memory(0x96000);
    flash_graphic = allocate_memory(0x4b000);
    lamp_graphic = allocate_memory(0x3840);
    side_bomb_graphics = allocate_memory(0x30);
    damage_slider_graphic = allocate_memory(0x240);
    message_overlay_source = allocate_memory(0x3c90);
    message_overlay_buffer = allocate_memory(0x3c90);
    race_marker_graphics = allocate_memory(0x800);
    goal_number_graphics = allocate_memory(0x268);
    flame_graphics[0] = allocate_memory(0xc00);
    flame_graphics[1] = allocate_memory(0xc00);
    flame_graphics[2] = allocate_memory(0xc00);
    flame_graphics[3] = allocate_memory(0xc00);
    flame_graphics[4] = allocate_memory(0xc00);
    flame_graphics[5] = allocate_memory(0xc00);
    mine_graphics = allocate_memory(0x140);
    explosion_graphics = allocate_memory(0x600);
    shot_graphics = allocate_memory(0x480);
    obstacle_graphics = allocate_memory(0x800);
    pedestrian_graphics = allocate_memory(0x2400);
    splat_graphics[0] = allocate_memory(0x800);
    splat_graphics[1] = allocate_memory(0x800);
    rocket_graphics[0] = allocate_memory(0x1800);
    rocket_graphics[1] = allocate_memory(0x1800);
    burn_graphics = allocate_memory(0x800);
    smoke_graphics = allocate_memory(0xc0);
    initialize_trig_tables();
    keyboard_abort_handler = race_abort_handler;
    load_track_assets();
    initialize_race_car_runtime();
    prepare_race_positions();
    compute_track_vertex_shades();
    reset_race_overlays();
    build_track_polygon_links();
    fade_race_screen_and_audio_out();
    stop_music();
    close_sound_driver();
    adjust_pit_period();
    if (split_screen_active) {
        split_screen_enter_video_mode();
        split_screen_reset_cameras();
    } else {
        set_vga_mode();
    }
    if (windows_mode || multiplayer_enabled)
        program_pit(70, 0);
    else
        program_pit(70, 1);
    strcpy(music_file, track_prefix);
    strcat(music_file, "-MUS.CMF");
    load_mixer_context(1, music_file, 2, "GEN-EFE.CMF", split_screen_active ? 15 : 14);
    set_master_gain(0);
    set_music_gain(music_volume);
    set_effects_gain(menu_sound_volume);
    set_sound_rate(22050);
    start_sound_playback();
    set_master_gain(0);
    set_sound_toggle(1);
    if (!race_music_enabled)
        set_music_gain(0);
    if (!race_sfx_enabled)
        set_effects_gain(0);
    prepare_race_palette();
    if (reverse_track)
        reverse_track_data();
    initialize_race_pickups();
    prepare_race_positions();
    initialize_race_runtime();
    if (split_screen_active) {
        split_screen_prepare_race();
        split_screen_get_viewport_dims(&viewport_width, &viewport_height, &hud_panel_width);
        viewport_half_width = viewport_width >> 1;
        viewport_half_height = viewport_height >> 1;
    }
    if (split_screen_active)
        split_screen_start_engines();
    else
        play_sound_effect(1, (unsigned char)(race_cars[current_racer].model + 25), 0, 0x10000, 0x28000, 0x8000);
    race_elapsed_ticks = 0;
    current_lap_ticks = 0;
    lap_time_display_ticks = 0;
    last_lap_ticks = 0;
    race_clock_ticks = 0;
    pending_race_ticks = 0;
    race_frame_ticks = pending_race_ticks;
    race_input_suspended = 0;
    if (race_cheat_override)
        player_ai_autopilot = 1;

    do {
        race_control_tick = 0;
        pending_race_ticks = race_frame_ticks;
        race_frame_ticks = 0;
        network_race_cars[current_racer].input_cursor = network_race_cars[current_racer].input_head;
        if (lap_record_announce_delay > 0) {
            lap_record_announce_delay -= overlay_slide_step;
            if (lap_record_announce_delay <= 0) {
                play_sound_effect(2, 4, 0, 0x10000, 0x50000, 0x8000);
                lap_record_announce_delay = 0;
            }
        }
        if (multiplayer_enabled && race_network_sync_active)
            receive_network_race_inputs();
        if (split_screen_active) {
            int p;
            for (p = 0; p < split_screen_player_count; ++p) {
                if (!split_screen_is_human(p))
                    continue;
                network_race_cars[p].input_cursor = network_race_cars[p].input_head;
                track_palette_count = 0;
                if (pending_race_ticks > 0) do {
                    network_race_cars[p].input_cursor--;
                    if (network_race_cars[p].input_cursor < 0)
                        network_race_cars[p].input_cursor = 15;
                    network_race_cars[p].control_flags[pending_race_ticks - track_palette_count] =
                        network_race_cars[p].control_flags[17 + network_race_cars[p].input_cursor];
                    track_palette_count++;
                } while (track_palette_count < pending_race_ticks);
            }
        } else {
            track_palette_count = 0;
            if (pending_race_ticks > 0) do {
                network_race_cars[current_racer].input_cursor--;
                if (network_race_cars[current_racer].input_cursor < 0)
                    network_race_cars[current_racer].input_cursor = 15;
                network_race_cars[current_racer].control_flags[pending_race_ticks - track_palette_count] =
                    network_race_cars[current_racer].control_flags[17 + network_race_cars[current_racer].input_cursor];
                track_palette_count++;
            } while (track_palette_count < pending_race_ticks);
        }
        update_car_control_sounds();
        update_race_pickups();
        if (pending_race_ticks > 0) do {
            ++race_elapsed_ticks;
            if (race_elapsed_ticks > 190) {
                network_racer = 0;
                if (race_car_count > 0) do {
                    if (player_ai_autopilot != 0 ||
                        (split_screen_active
                            ? (!split_screen_is_human(network_racer) && !split_screen_is_racer_removed(network_racer))
                            : (network_racer != current_racer && !multiplayer_enabled)))
                        update_ai_car_controls();
                    ++network_racer;
                } while (network_racer < race_car_count);
                network_racer = 0;
                if (race_car_count > 0) do {
                        network_race_cars[network_racer].wall_hit = 0;
                        ++network_racer;
                } while (network_racer < race_car_count);
                network_racer = 0;
                if (race_car_count > 0) do {
                        update_car_physics();
                        ++network_racer;
                } while (network_racer < race_car_count);
                network_racer = 0;
                if (race_car_count > 0) do {
                        network_race_cars[network_racer].col_flag_x = 0;
                        ++network_racer;
                } while (network_racer < race_car_count);
                network_racer = 0;
                if (race_car_count > 0) do {
                        network_race_cars[network_racer].control_flags[0] = 0;
                        ++network_racer;
                } while (network_racer < race_car_count);
                handle_car_collisions();
                network_racer = 0;
                if (race_car_count > 0) do {
                        update_race_mines();
                        ++network_racer;
                } while (network_racer < race_car_count);
                if (!multiplayer_enabled) {
                    network_racer = 0;
                        if (race_car_count > 0) do {
                            check_track_obstacle_hits();
                            ++network_racer;
                    } while (network_racer < race_car_count);
                }
                network_racer = 0;
                if (race_car_count > 0) do {
                        collect_race_pickups();
                        ++network_racer;
                } while (network_racer < race_car_count);
                network_racer = 0;
                if (race_car_count > 0) do {
                        fire_race_car_weapon();
                        ++network_racer;
                } while (network_racer < race_car_count);
            }
            network_racer = 0;
        if (race_car_count > 0) do {
                if (network_race_cars[network_racer].wall_hits > 0)
                    network_race_cars[network_racer].wall_hits--;
                if (network_race_cars[network_racer].car_hits > 0)
                    --network_race_cars[network_racer].car_hits;
                if (network_race_cars[network_racer].hit_cooldown > 0)
                    --network_race_cars[network_racer].hit_cooldown;
                if (network_race_cars[network_racer].wall_hit == 1)
                    network_race_cars[network_racer].wall_hits += 2;
                if (network_race_cars[network_racer].col_flag_x == 1) {
                    network_race_cars[network_racer].x = network_race_cars[network_racer].prev_x;
                    network_race_cars[network_racer].car_hits += 2;
                }
                if (network_race_cars[network_racer].control_flags[0] == 1) {
                    network_race_cars[network_racer].y = network_race_cars[network_racer].prev_y;
                    network_race_cars[network_racer].car_hits += 2;
                }
                ++network_racer;
            } while (network_racer < race_car_count);
            network_racer = 0;
        if (race_car_count > 0) do {
                network_race_cars[network_racer].prev_x = network_race_cars[network_racer].x;
                network_race_cars[network_racer].prev_y = network_race_cars[network_racer].y;
                network_race_cars[network_racer].prev_angle = network_race_cars[network_racer].angle;
                ++network_racer;
            } while (network_racer < race_car_count);
            network_racer = 0;
        if (race_car_count > 0) do {
                if ((network_race_cars[network_racer].wall_hits == 2 ||
                     network_race_cars[network_racer].car_hits == 2) &&
                    !network_race_cars[network_racer].finished) {
                    race_crash_volume = (int)((network_race_cars[network_racer].drift_x *
                                               network_race_cars[network_racer].drift_x +
                                               network_race_cars[network_racer].drift_y *
                                               network_race_cars[network_racer].drift_y) *
                                              (1024 - race_cars[network_racer].armor));
                    if (race_crash_volume > 10000)
                        race_crash_volume = 10000;
                    race_cars[network_racer].damage -= race_crash_volume;
                    if (race_cars[network_racer].damage < 0)
                        race_cars[network_racer].damage = 0;
                }
                ++network_racer;
            } while (network_racer < race_car_count);
            {
                int crash_racer = -1;
                int best_crash_vol = -1;

                if (split_screen_active) {
                    int r;
                    for (r = 0; r < race_car_count; ++r) {
                        if (!split_screen_is_human(r))
                            continue;
                        if (network_race_cars[r].wall_hit ||
                            network_race_cars[r].col_flag_x ||
                            network_race_cars[r].control_flags[0]) {
                            int vol = (int)(sqrt(network_race_cars[r].drift_x *
                                                 network_race_cars[r].drift_x +
                                                 network_race_cars[r].drift_y *
                                                 network_race_cars[r].drift_y) * 25000.0);
                            if (vol > 0x10000)
                                vol = 0x10000;
                            if (vol > best_crash_vol) {
                                best_crash_vol = vol;
                                crash_racer = r;
                            }
                        }
                    }
                } else if (network_race_cars[current_racer].wall_hit ||
                           network_race_cars[current_racer].col_flag_x ||
                           network_race_cars[current_racer].control_flags[0]) {
                    crash_racer = current_racer;
                    best_crash_vol = (int)(sqrt(network_race_cars[current_racer].drift_x *
                                                network_race_cars[current_racer].drift_x +
                                                network_race_cars[current_racer].drift_y *
                                                network_race_cars[current_racer].drift_y) * 25000.0);
                    if (best_crash_vol > 0x10000)
                        best_crash_vol = 0x10000;
                }
                if (crash_racer >= 0) {
                    race_crash_volume = best_crash_vol;
                    if (network_race_cars[crash_racer].col_flag_x ||
                        network_race_cars[crash_racer].control_flags[0]) {
                        switch (race_total_ticks % 3) {
                        case 0:
                            play_sound_effect(5, 11, 0, race_crash_volume, 0x21000, 0x8000);
                            break;
                        case 1:
                            play_sound_effect(5, 13, 0, race_crash_volume, 0x23000, 0x8000);
                            break;
                        case 2:
                            play_sound_effect(5, 16, 0, race_crash_volume, 0x23000, 0x8000);
                            break;
                        }
                    }
                    track_palette_count = rand() % 0x6000;
                    switch (network_race_cars[crash_racer].wall_surface) {
                    case 0:
                        switch (race_total_ticks % 3) {
                        case 0:
                            play_sound_effect(5, 10, 0, race_crash_volume, track_palette_count + 0x22000, 0x8000);
                            break;
                        case 1:
                            play_sound_effect(5, 15, 0, race_crash_volume, track_palette_count + 0x22000, 0x8000);
                            break;
                        case 2:
                            play_sound_effect(5, 16, 0, race_crash_volume, track_palette_count + 0x22000, 0x8000);
                            break;
                        }
                        break;
                    case 1:
                        play_sound_effect(5, 11, 0, race_crash_volume, track_palette_count + 0x22000, 0x8000);
                        break;
                    case 2:
                        play_sound_effect(5, 15, 0, race_crash_volume, track_palette_count + 0x22000, 0x8000);
                        break;
                    case 3:
                        play_sound_effect(5, 16, 0, race_crash_volume, track_palette_count + 0x22000, 0x8000);
                        break;
                    }
                }
            }
            if (split_screen_active) {
                int any_active_human = split_screen_update_engines();

                if (race_skid_volume > 0 && !race_skid_sound_active &&
                    any_active_human &&
                    start_light_stage == 2) {
                    play_sound_effect(6, 37, 0, race_skid_volume, 0x28000, 0x8000);
                    race_skid_sound_active = 1;
                }
                if (!race_skid_volume && race_skid_sound_active == 1) {
                    stop_mixer_channel(6);
                    race_skid_sound_active = 0;
                }
                race_skid_volume = 0;
                if (!any_active_human) {
                    stop_mixer_channel(6);
                    race_skid_sound_active = 0;
                }
            } else {
                if (race_skid_volume > 0 && !race_skid_sound_active &&
                    race_cars[current_racer].damage > 0 &&
                    !network_race_cars[current_racer].finished &&
                    start_light_stage == 2) {
                    play_sound_effect(6, 37, 0, race_skid_volume, 0x28000, 0x8000);
                    race_skid_sound_active = 1;
                }
                if (!race_skid_volume && race_skid_sound_active == 1) {
                    stop_mixer_channel(6);
                    race_skid_sound_active = 0;
                }
                race_skid_volume = 0;
                if (race_cars[current_racer].damage <= 0 || network_race_cars[current_racer].finished) {
                    stop_mixer_channel(1);
                    stop_mixer_channel(6);
                }
                ratio = (race_cars[current_racer].max_speed > 0.01f)
                    ? (network_race_cars[current_racer].speed / race_cars[current_racer].max_speed)
                    : 0.0f;
                if (ratio < 0.0f)
                    abs_ratio = -ratio;
                else
                    abs_ratio = ratio;
                engine_sound_pitch = (int)(abs_ratio * (network_race_cars[current_racer].engine_pitch_scale * 5) +
                                        (network_race_cars[current_racer].engine_pitch_base + 0x28000));
                update_mixer_channel(1, 0x10000, engine_sound_pitch, 0x8000);
            }
            update_car_skidmarks();
            update_race_progress();
            if (!multiplayer_enabled || (multiplayer_enabled && !network_race_disconnected))
                update_destroyed_car_order();
            if (!multiplayer_enabled && !split_screen_active &&
                (network_race_cars[current_racer].finished || race_cars[current_racer].damage <= 0))
                ++race_finish_countdown;
            track_render_index = 0;
            network_racer = 0;
        if (race_car_count > 0) do {
                if (network_race_cars[network_racer].speed <= 0.5f &&
                    (network_race_cars[network_racer].finished || race_cars[network_racer].damage <= 0))
                    ++track_render_index;
                ++network_racer;
            } while (network_racer < race_car_count);
            if (track_render_index >= race_car_count - 1)
                ++race_finish_countdown;
            ++race_control_tick;
            --pending_race_ticks;
        } while (pending_race_ticks > 0);
        if (!multiplayer_enabled && !split_screen_active && race_cars[0].model != 6)
            update_catchup_speed();
        if (multiplayer_enabled && race_network_sync_active)
            send_race_car_state();
        if (key_f12_pressed)
            capture_race_screenshot();
        if ((key_f1_pressed || platform_input_consume_button(PLATFORM_BTN_BACK)) && !multiplayer_enabled) {
            int sfx_ch_count = split_screen_active ? 15 : 14;
            for (track_palette_count = 0; track_palette_count < sfx_ch_count; ++track_palette_count)
                stop_mixer_channel((unsigned char)(track_palette_count + 1));
            saved_pos = get_music_position() & 0xff00;
            if (!strcmp(track_prefix, "TR0")) set_music_position(0x1e00);
            if (!strcmp(track_prefix, "TR1")) set_music_position(0x3700);
            if (!strcmp(track_prefix, "TR2")) set_music_position(0x2d00);
            if (!strcmp(track_prefix, "TR3")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR4")) set_music_position(0x2d00);
            if (!strcmp(track_prefix, "TR5")) set_music_position(0x3700);
            if (!strcmp(track_prefix, "TR6")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR7")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR8")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR9")) set_music_position(0x3200);
            set_master_gain(0x8000);
            split_screen_enter_overlay_mode();
            show_race_key_definitions();
            split_screen_leave_overlay_mode();
            set_music_position(saved_pos);
            set_master_gain(0x10000);
            if (split_screen_active)
                split_screen_start_engines();
            else
                play_sound_effect(1, (unsigned char)(race_cars[current_racer].model + 25), 0, 0x10000, 0x28000, 0x8000);
        }
        if (!split_screen_active) {
            if (!race_tab_held && key_tab_pressed) {
                race_tab_held = 1;
                if (race_hud_minimized)
                    race_hud_minimized = 0;
                else
                    race_hud_minimized = 1;
            }
            if (!key_tab_pressed)
                race_tab_held = 0;
            if (race_cars[current_racer].damage <= 0)
                race_hud_minimized = 1;
        }
        if (key_f2_pressed) {
            if (race_music_enabled) {
                race_music_enabled = 0;
                set_music_gain(0);
            } else {
                race_music_enabled = 1;
                set_music_gain(music_volume);
            }
            key_f2_pressed = 0;
        }
        if (key_f3_pressed) {
            if (race_sfx_enabled) {
                race_sfx_enabled = 0;
                set_effects_gain(0);
            } else {
                race_sfx_enabled = 1;
                set_effects_gain(menu_sound_volume);
            }
            key_f3_pressed = 0;
        }
        if (key_f4_pressed) {
            track_decorations_enabled = !track_decorations_enabled;
            key_f4_pressed = 0;
        }
        if (key_f5_pressed) {
            race_shadows_enabled = !race_shadows_enabled;
            key_f5_pressed = 0;
        }
        start_pressed = platform_input_consume_button(PLATFORM_BTN_START);
        if ((key_esc_pressed || start_pressed) && !multiplayer_enabled) {
            int sfx_ch_count = split_screen_active ? 15 : 14;
            for (track_palette_count = 0; track_palette_count < sfx_ch_count; ++track_palette_count)
                stop_mixer_channel((unsigned char)(track_palette_count + 1));
            saved_pos = get_music_position() & 0xff00;
            if (!strcmp(track_prefix, "TR0")) set_music_position(0x1e00);
            if (!strcmp(track_prefix, "TR1")) set_music_position(0x3700);
            if (!strcmp(track_prefix, "TR2")) set_music_position(0x2d00);
            if (!strcmp(track_prefix, "TR3")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR4")) set_music_position(0x2d00);
            if (!strcmp(track_prefix, "TR5")) set_music_position(0x3700);
            if (!strcmp(track_prefix, "TR6")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR7")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR8")) set_music_position(0x3200);
            if (!strcmp(track_prefix, "TR9")) set_music_position(0x3200);
            set_master_gain(0x8000);
            race_quit_state = 0;
            show_race_pause_menu();
            if (horizon_view_enabled == 1)
                clear_vga();
            set_music_position(saved_pos);
            set_master_gain(0x10000);
            if (race_quit_state == -1) {
                race_quit_state = 0;
                pause_abort_requested = 1;
            } else {
                race_quit_state = 0;
                if (split_screen_active)
                    split_screen_start_engines();
                else
                    play_sound_effect(1, (unsigned char)(race_cars[current_racer].model + 25), 0, 0x10000, 0x28000, 0x8000);
            }
        }
        if (split_screen_active) {
            int saved_racer = current_racer;
            int vp;
            int vp_count = split_screen_viewport_count();

            split_screen_get_viewport_dims(&viewport_width, &viewport_height, &hud_panel_width);
            viewport_half_width = viewport_width >> 1;
            viewport_half_height = viewport_height >> 1;

            if (vp_count > 1)
                update_race_clock_ticks();

            for (vp = 0; vp < vp_count; ++vp) {
                split_screen_rendering_viewport = vp;
                current_racer = split_screen_racer_for_viewport(vp);
                split_screen_load_camera(vp);
                update_race_camera();
                split_screen_save_camera(vp);
                update_track_object_visibility();
                track_render_index = 0;
                track_palette_count = 0;
                do {
                    copy_dwords(race_frame_buffer + hud_panel_width + 96 + track_palette_count,
                                track_image + camera_x + camera_y * mask_width + track_render_index,
                                (viewport_width >> 2) + 1);
                    track_palette_count += 512;
                    track_render_index += mask_width;
                } while (track_palette_count < viewport_height * 512);
                if (!multiplayer_enabled)
                    draw_track_obstacles();
                network_racer = 0;
                if (race_car_count > 0) do {
                        draw_car_smoke();
                        ++network_racer;
                } while (network_racer < race_car_count);
                draw_race_cars();
                update_race_effects();
                if (race_shadows_enabled)
                    draw_track_shadows();
                network_racer = 0;
                if (race_car_count > 0) do {
                        draw_car_flame();
                        ++network_racer;
                } while (network_racer < race_car_count);
                network_racer = 0;
                if (race_car_count > 0) do {
                        draw_car_rocket();
                        ++network_racer;
                } while (network_racer < race_car_count);
                prepare_track_object_order();
                draw_track_objects();
                network_racer = 0;
                if (race_car_count > 0) do {
                        draw_car_shots();
                        ++network_racer;
                } while (network_racer < race_car_count);
                update_pickup_labels();
                if (race_elapsed_ticks < 290)
                    draw_lamp_overlay();
                if (vp_count == 1) {
                    draw_race_hud();
                }
                network_racer = 0;
                if (race_car_count > 0) do {
                    if (network_race_cars[network_racer].race_position == 1 && race_winner_finished)
                        draw_flash_overlay_left();
                    ++network_racer;
                } while (network_racer < race_car_count);
                split_screen_blit_viewport(vp);
            }
            split_screen_rendering_viewport = -1;
            current_racer = saved_racer;
            split_screen_draw_extra_panels();

            if (race_finish_countdown > 300) {
                for (track_palette_count = 0; track_palette_count < 15; ++track_palette_count)
                    stop_mixer_channel((unsigned char)(track_palette_count + 1));
                play_sound_effect(2, 5, 0, 0x10000, 0x50000, 0x8000);
                draw_race_over_overlay();
                set_race_overlay_redraw(draw_race_over_overlay);
                show_picture_explosion(0);
                race_quit_state = 1;
            }
            track_palette_count = timer_get_ticks();
            while (timer_get_ticks() == track_palette_count)
                ;
            platform_video_present();
            if (!race_quit_state && split_screen_check_controller_disconnect_race() == 2) {
                race_quit_state = 1;
            }
        } else {
            update_race_camera();
            update_track_object_visibility();
            track_render_index = 0;
            track_palette_count = 0;
            do {
                copy_dwords(race_frame_buffer + hud_panel_width + 96 + track_palette_count,
                            track_image + camera_x + camera_y * mask_width + track_render_index,
                            (viewport_width >> 2) + 1);
                track_palette_count += 512;
                track_render_index += mask_width;
            } while (track_palette_count < 200 * 512);
            if (!multiplayer_enabled)
                draw_track_obstacles();
            network_racer = 0;
            if (race_car_count > 0) do {
                    draw_car_smoke();
                    ++network_racer;
            } while (network_racer < race_car_count);
            draw_race_cars();
            update_race_effects();
            if (race_shadows_enabled)
                draw_track_shadows();
            network_racer = 0;
            if (race_car_count > 0) do {
                    draw_car_flame();
                    ++network_racer;
            } while (network_racer < race_car_count);
            network_racer = 0;
            if (race_car_count > 0) do {
                    draw_car_rocket();
                    ++network_racer;
            } while (network_racer < race_car_count);
            prepare_track_object_order();
            draw_track_objects();
            network_racer = 0;
            if (race_car_count > 0) do {
                    draw_car_shots();
                    ++network_racer;
            } while (network_racer < race_car_count);
            update_pickup_labels();
            if (!multiplayer_enabled)
                update_race_cheats();
            if (race_elapsed_ticks < 290)
                draw_lamp_overlay();
            if (viewport_width == 320)
                update_race_clock();
            else
                draw_race_hud();
            network_racer = 0;
            if (race_car_count > 0) do {
                if (network_race_cars[network_racer].race_position == 1 && race_winner_finished)
                    draw_flash_overlay_left();
                ++network_racer;
            } while (network_racer < race_car_count);
            if (race_finish_countdown > 300) {
                if (multiplayer_enabled)
                    race_network_sync_active = 0;
                for (track_palette_count = 0; track_palette_count < 14; ++track_palette_count)
                    stop_mixer_channel((unsigned char)(track_palette_count + 1));
                play_sound_effect(2, 5, 0, 0x10000, 0x50000, 0x8000);
                draw_race_over_overlay();
                set_race_overlay_redraw(draw_race_over_overlay);
                if (race_cheat_override) show_picture_explosion(1); else show_picture_explosion(0);
                race_quit_state = 1;
            }
            track_palette_count = timer_get_ticks();
            while (timer_get_ticks() == track_palette_count)
                ;
            if (network_race_cars[current_racer].drug_ticks <= 0) {
                if (!horizon_view_enabled) {
                    track_render_index = 0;
                    track_palette_count = 0;
                    do {
                        copy_dwords(VGA_FRAMEBUFFER + track_palette_count,
                                    race_frame_buffer + 96 + track_render_index, 80);
                        track_palette_count += 320;
                        track_render_index += 512;
                    } while (track_palette_count < 64000);
                }
                if (horizon_view_enabled == 1)
                    draw_zoomed_horizon();
                network_race_cars[current_racer].drug_ticks = 0;
            } else {
                if (horizon_view_enabled)
                    draw_zoomed_horizon();
                if (!horizon_view_enabled)
                    draw_warped_view();
            }
            platform_video_present();
        }
        for (network_racer = 0; network_racer < 4; ++network_racer) {
            if (network_race_cars[network_racer].drug_ticks > 0) {
                network_race_cars[network_racer].drug_ticks -= overlay_slide_step;
                if (network_race_cars[network_racer].drug_ticks < 0)
                    network_race_cars[network_racer].drug_ticks = 0;
            }
        }
        if (!split_screen_active) {
            if (race_hud_minimized) {
                if (viewport_width > 256 && !horizon_view_enabled)
                    viewport_width -= overlay_slide_step * 4;
                if (viewport_width < 256)
                    viewport_width = 256;
            } else {
                if (viewport_width < 320 && !horizon_view_enabled)
                    viewport_width += overlay_slide_step * 2;
                if (viewport_width > 320)
                    viewport_width = 320;
            }
            viewport_half_width = viewport_width >> 1;
            hud_panel_width = 320 - viewport_width;
        }
        if ((!multiplayer_enabled && pause_abort_requested) ||
            (multiplayer_enabled && (key_esc_pressed || start_pressed || network_race_aborted) && race_elapsed_ticks > 200)) {
            pause_abort_requested = 0;
            if (multiplayer_enabled)
                race_network_sync_active = 0;
            if (multiplayer_enabled && !network_race_aborted)
                send_network_byte(0xfd);
            race_quit_state = -1;
            copy_overlay_buffer();
            {
                int sfx_ch_count = split_screen_active ? 15 : 14;
                for (track_palette_count = 0; track_palette_count < sfx_ch_count; ++track_palette_count)
                    stop_mixer_channel((unsigned char)(track_palette_count + 1));
            }
            if (multiplayer_enabled && network_race_aborted) {
                draw_overlay_text(0, 0, "                                ");
                draw_overlay_text(0, 1, "                                ");
                draw_overlay_text(0, 2, " S O M E O N E   I S   A B O U T");
                draw_overlay_text(0, 3, "   T O   A B O R T   R A C E !  ");
                draw_overlay_text(0, 4, "                                ");
                draw_overlay_text(0, 5, "                                ");
                draw_overlay_text(0, 6, "                                ");
                draw_overlay_text(0, 7, "  WAITING FOR SIGNAL FROM HOST  ");
                draw_overlay_text(0, 8, "                                ");
                run_picture_explosion(1);
            } else {
                draw_abort_race_overlay();
                set_race_overlay_redraw(draw_abort_race_overlay);
            }
            if (multiplayer_enabled && !network_race_aborted)
                run_picture_explosion(0);
            if (!multiplayer_enabled) {
                show_picture_explosion(0);
            }
            if (race_quit_state == 1) {
                if (!multiplayer_enabled && !split_screen_active) {
                    update_player_car_order();
                    race_cheat_override = 0;
                }
            } else {
                race_quit_state = 0;
                if (split_screen_active)
                    split_screen_start_engines();
                else
                    play_sound_effect(1, (unsigned char)(race_cars[current_racer].model + 25), 0, 0x10000, 0x28000, 0x8000);
                if (horizon_view_enabled == 1)
                    clear_vga();
            }
            if (multiplayer_enabled && !race_quit_state) {
                race_network_sync_active = 1;
                network_race_aborted = 0;
            }
        }
        if (multiplayer_enabled && network_race_disconnected == 1) {
            race_network_sync_active = 0;
            send_network_byte(0xfc);
            race_quit_state = -1;
            draw_connection_lost_overlay();
            set_race_overlay_redraw(draw_connection_lost_overlay);
            run_picture_explosion(0);
            race_quit_state = 1;
            race_disconnect_status = -1;
        }
        if (++race_frame_counter == 1) {
            play_race_intro_effect();
            if (!multiplayer_enabled && !split_screen_active && game_menu_ready) {
                draw_welcome_overlay();
                set_race_overlay_redraw(draw_welcome_overlay);
                if (race_cheat_override) show_picture_explosion(1); else show_picture_explosion(0);
            }
        }
    } while (!race_quit_state);

    play_race_outro_effect();
    if (split_screen_active) {
        split_screen_enter_overlay_mode();
    }
    memset(VGA_FRAMEBUFFER, 0, SCREEN_SIZE);
    network_racer = 0;
    if (race_car_count > 0) do {
        race_cars[network_racer].finish_position = network_race_cars[network_racer].race_position;
        ++network_racer;
    } while (network_racer < race_car_count);
    disable_network_timer();
    stop_music();
    close_sound_driver();
    initialize_race_states();
    free_memory(track_image);
    free_memory(mask_buffer);
    free_memory(vai_buffer);
    free_memory(lr1_buffer);
    free_memory(track_scene_textures);
    free_memory(race_frame_buffer - 0x200);
    free_memory(race_car_graphics);
    free_memory(flash_graphic);
    free_memory(side_bomb_graphics);
    free_memory(lamp_graphic);
    free_memory(damage_slider_graphic);
    free_memory(message_overlay_source);
    free_memory(message_overlay_buffer);
    free_memory(race_marker_graphics);
    free_memory(goal_number_graphics);
    free_memory(flame_graphics[0]);
    free_memory(flame_graphics[1]);
    free_memory(flame_graphics[2]);
    free_memory(flame_graphics[3]);
    free_memory(flame_graphics[4]);
    free_memory(flame_graphics[5]);
    free_memory(mine_graphics);
    free_memory(explosion_graphics);
    free_memory(shot_graphics);
    free_memory(obstacle_graphics);
    free_memory(pedestrian_graphics);
    free_memory(splat_graphics[0]);
    free_memory(splat_graphics[1]);
    free_memory(rocket_graphics[0]);
    free_memory(rocket_graphics[1]);
    free_memory(burn_graphics);
    free_memory(smoke_graphics);
    release_auxiliary_buffers();
}
