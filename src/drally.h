#ifndef DRALLY_H
#define DRALLY_H

#include "vga.h"

/* BIOS, DOS, and DPMI interrupt vectors */
#define INT_BIOS_VIDEO          0x10
#define INT_DOS_MULTIPLEX       0x2f
#define INT_DPMI                0x31

/* Sound mixer fixed-point defaults */
#define MIXER_FULL_VOLUME       0x10000
#define MIXER_PAN_CENTER        0x8000

unsigned timer_get_ticks(void);
void wait_for_tick(void);
void print_console_string(const char *text);

void *allocate_memory(unsigned size);
extern unsigned char *menu_screen_buffer;
extern unsigned char *menu_primary_buffer;
void allocate_render_buffer(void);
void clear_vga(void);

long get_file_length(const char *filename);

void heap_free(void *memory);
void heap_free_all(void);
void *heap_resize(void *memory, unsigned size);
void free_memory(void *memory);

extern unsigned char *message_overlay_buffer;
extern unsigned char *message_overlay_source;
void copy_overlay_buffer(void);
void draw_menu_frame(int x, int y, int frame, const void *packed, const int *frame_sizes);

extern char font_widths[];
int measure_help_text(const char *text);
int measure_record_text(const char *text);

extern int argument_count;
extern char *arguments[10];
int find_argument(const char *argument);

extern int joystick_enabled;
extern int joystick_raw_x;
extern int joystick_raw_y;
extern int joystick_center_x;
extern int joystick_center_y;
void read_joystick(void);
void calibrate_joystick(void);
extern unsigned char keyboard_state[256];
extern unsigned char keyboard_ascii_map[212];
extern unsigned char keyboard_shift_ascii_map[212];
void poll_joystick_keys(void);
extern unsigned char joystick_wait_active;
extern unsigned char joystick_cancel_action;
extern unsigned char joystick_actions[8];
unsigned char wait_joystick_action(void);
extern unsigned char cheat_history[15];
extern int race_cheat_override;
void update_race_cheats(void);

extern unsigned char *race_panel_buffer;
void draw_panel_strip(void);
extern unsigned char *results_panel_graphic;
void restore_menu_footer(void);
void present_menu_buffer(void);
void present_title_buffer(void);
void present_lower_banks(void);
void set_video_bank(int bank);
void clear_menu_square(int x, int y);

extern int flash_overlay_offset;
extern int lamp_overlay_offset;
extern int flash_overlay_frame;
extern int overlay_frame_step, overlay_slide_step;
void reset_race_overlays(void);
void draw_flash_overlay_left(void);

extern unsigned char *bad_title_graphic;
extern unsigned char *bad_snapshot_graphic;
extern unsigned char *escape_box_graphic;
extern unsigned char *signup_line_graphic;
extern unsigned char *prep_footer_graphic;
extern unsigned char *prep_window_graphic;
void release_race_buffers(void);

void *heap_allocate(unsigned size, unsigned char flags);
void shutdown_runtime(void);
void restore_text_mode(void);
#pragma aux restore_text_mode modify [eax ebx ecx edx];
void begin_windows_critical_section(void);
void end_windows_critical_section(void);
extern int multiplayer_enabled;
void shutdown_multiplayer(void);
int bpa_entry_size(const char *archive, const char *entry);
int music_entry_size(const char *entry);
void decode_music_buffer(int length, unsigned char *data);
void *load_music_entry(const char *entry, unsigned char flags);

long get_free_memory(void);
void restore_keyboard(void);
void check_available_memory(void);
void fatal_error(const char *message);

void bpa_read(const char *archive, void *destination, const char *entry);
void __stdcall bpk_decode(void *destination, const void *packed);
#pragma aux bpk_decode "_*" parm routine [] modify [eax ebx ecx edx];
extern unsigned char archive_scratch[];
extern unsigned char *flash_graphic;
extern unsigned char *lamp_graphic;
extern unsigned char *damage_slider_graphic;
void load_flash_graphic(void);
void load_lamp_graphic(void);
void draw_lamp_overlay(void);
void load_message_graphics(void);

extern char track_prefix[];
extern char track_archive[];
extern unsigned char track_ski_table[];
extern unsigned char track_blo_table[];
extern unsigned char track_lit_table[];
extern unsigned char shadow_table[];
void load_track_tables(void);
void load_track_assets(void);
void load_track_scene(void);
void load_track_driving_data(void);

void __stdcall bpk_decode_slice(int size, int skip, void *destination, const void *packed);
#pragma aux bpk_decode_slice "_*" parm routine [] modify [eax ebx ecx edx];
extern int mask_width;
extern int mask_height;
extern int vai_width;
extern int vai_height;
extern int lr1_width;
extern int lr1_height;
extern unsigned char *mask_buffer;
extern unsigned char *vai_buffer;
extern unsigned char *lr1_buffer;
void load_track_masks(void);

extern unsigned char *mine_graphics;
extern unsigned char *explosion_graphics;
extern unsigned char *flame_graphics[6];
extern unsigned char *shot_graphics;
extern unsigned char *obstacle_graphics;
extern unsigned char *pedestrian_graphics;
extern unsigned char *splat_graphics[2];
extern unsigned char *rocket_graphics[2];
extern unsigned char *burn_graphics;
extern unsigned char *smoke_graphics;
extern int reverse_track;
void load_effect_graphics(void);

extern int shadow_vertex_count;
extern int shadow_triangle_count;
extern int shadow_vertex_x[];
extern int shadow_vertex_y[];
extern unsigned char shadow_vertex_z[];
extern int shadow_tri_v2[];
extern int shadow_tri_v1[];
extern int shadow_tri_v0[];
void load_track_shadows(void);
extern int shadow_x[3];
extern int shadow_y[3];
extern unsigned char shadow_table[];
#define shadow_color_table shadow_table
void __stdcall draw_shadow_triangle(const unsigned char *table, int y3, int x3,
                                   int y2, int x2, int y1, int x1);
void __stdcall draw_solid_triangle(int color, int y3, int x3,
                                  int y2, int x2, int y1, int x1);
void __stdcall draw_shaded_triangle(int shade3, int y3, int x3,
                                   int shade2, int y2, int x2,
                                   int shade1, int y1, int x1);
#pragma aux draw_shadow_triangle "_*" parm routine [] modify [eax ebx ecx edx esi];
#pragma aux draw_solid_triangle "_*" parm routine [] modify [eax ebx ecx edx esi];
#pragma aux draw_shaded_triangle "_*" parm routine [] modify [eax ebx ecx edx esi];
void draw_track_shadows(void);

extern unsigned char *track_image;
extern int track_palette_count;
extern unsigned char track_palette[768];
void build_track_color_ramp(int color, float red, float green, float blue);
void load_track_image(void);

extern int windows_mode;
extern char *windows_directory;
void print_startup_banner(void);
void setup_game_sound(void);
void check_game_files(void);
void initialize_runtime(void);
extern unsigned char driver_windows_mode;
void set_timer_rate(int rate, int mode);
void install_protected_timer(unsigned short divisor, void (*handler)(void),
                             unsigned real_mode_offset, unsigned short real_mode_segment);
#pragma aux set_timer_rate parm [eax] [ebx] modify [eax ebx];
#pragma aux install_protected_timer parm [eax] [ebx] [edx] [ecx] modify [];
extern void (*keyboard_abort_handler)(void);
void startup_keyboard_abort(void);
void install_keyboard(void);
void run_game(void);
void restore_text_console(void);
void save_configuration(void);
void close_sound_driver(void);
void quit_on_ctrl_alt_del(void);

extern unsigned bpk_code_width;
extern unsigned short bpk_code_limit;
extern unsigned short bpk_next_code;
void bpk_reset_codes(void);

extern int *warp_sin_table;
extern int *warp_cos_table;
extern unsigned char key_esc_pressed;
void release_auxiliary_buffers(void);

int probe_serial_port(int port);
void show_connection_error(int mode);
#define gamepad_error_pitch (sound_effect_pitches[30])
void show_gamepad_error(void);
void draw_menu_section(int item, int mode);
void show_current_statistics(void);
void show_credits(void);
void show_statistics_screen(int mode);
void run_racing_menu(void);
void run_options_menu(void);
int select_menu_item(int menu);
extern int network_menu_ready;
#define menu_cancel_requested network_menu_ready
void menu_select_last(int menu);
void menu_move_up(int menu);
void menu_move_down(int menu);
void show_menu_chat(void);
void show_menu_preview(void);
int configure_new_game(int mode);
extern unsigned char text_entry_scancode_map[256];
int edit_save_label(char *text, int x, int y, const unsigned char *allowed,
                    int length, int width, int first, int second, int third);
extern unsigned char input_printable_characters[256];
extern unsigned char input_decimal_characters[256];
extern unsigned char input_comma_decimal_characters[256];
extern unsigned char input_hexadecimal_characters[256];
#define input_hex_characters input_hexadecimal_characters
#define input_modem_characters input_printable_characters
int edit_modem_string(char *text, int x, int y, const unsigned char *allowed,
                      int length, int width, int first, int second);
void enter_shop(void);
unsigned char confirm_menu_action(int x, int y, int mode, int *accepted);
extern int racing_menu_reveal_pending, racing_menu_exit;
void restore_menu_panel(int x, int y, int width, int height);
int check_serial_port(int port);

void draw_menu_box(int x, int y, int width, int height, int style);
void draw_menu_text(const char *text, int offset);
void show_out_of_stock(void);
void show_held_item(void);

void show_loan_denied(void);
void show_loan_paid(void);
void show_item_description(int item);
void show_item_purchase(int item);

extern char menu_labels[9][9][50];
extern int sound_effect_pitches[33];
extern int menu_selection[4];
struct MenuLayout {
    int item_count;
    int x, y, row_height;
    int width, height;
    int selection;
};
extern struct MenuLayout menu_layouts[];
extern unsigned char menu_item_enabled[9][9];
#define menu_start_racing_enabled (menu_item_enabled[0][1])
#define menu_continue_enabled (menu_item_enabled[1][1])
#define menu_save_game_enabled (menu_item_enabled[1][2])
#define menu_load_game_enabled (menu_item_enabled[1][4])
#define start_racing_label (menu_labels[0][0])
#define new_game_label (menu_labels[1][0])
#define menu_return_state (menu_layouts[1].selection)
extern int game_menu_ready;
void reset_menu_state(void);
void reset_game_menu(void);
extern char menu_text[22][150];
extern unsigned char menu_item_states[22];
void draw_menu_items(void);
void draw_short_menu_items(void);
void draw_lower_menu_items(void);
void queue_victory_messages(void);
extern unsigned char quote_used[19];
extern unsigned char quote_cycle_count;
extern char random_quote_lines[20][4][70];
void queue_random_quote(void);

void load_screen_palette(const char *filename);
void fade_screen_in(void);
void fade_screen_out(void);
void wait_vertical_retrace(void);
unsigned char read_key(void);
unsigned char read_extended_key(void);
unsigned char get_buffered_scan_code(void);
unsigned char get_buffered_ascii_code(void);
extern int input_recording;
extern int input_playback;
extern int input_replay_position;
extern unsigned char *input_replay_data;
extern int joystick_pair_key_time;
extern int joystick_pair_poll_time;
extern int joystick_raw_key_time;
extern int joystick_raw_poll_time;
extern int joystick_ascii_key_time;
extern int joystick_ascii_poll_time;
extern int joystick_repeat_until;
void draw_confirmation_marker(int x, int y);
void draw_menu_selection_marker(int menu);
void update_menu_frame(void);
extern int menu_chat_active;
void wait_for_confirmation(void);
int show_timed_picture(const char *palette, const char *image, int seconds);

extern int video_bank_kind;
void detect_video_bank_kind(void);
int probe_video_bank_alias(void);
void wait_display_blank_intervals(int count);
extern int multiplayer_error;
void release_menu_buffers(void);
void release_ui_buffers(void);
void release_game_buffers(void);
void fatal_multiplayer_error(void);

extern unsigned char data_source_kind;
extern char archive_directory[];
void play_animation(const char *filename, unsigned char mode, const char *music,
                    unsigned char channel, const char *effects, unsigned char skippable,
                    unsigned char height);
void stop_music(void);
void play_startup_animation(void);
void __stdcall set_palette_bgr(unsigned char blue, unsigned char green,
                              unsigned char red, unsigned char index);
#pragma aux set_palette_bgr "_*" parm routine [] modify [eax ebx ecx edx];
void show_startup_screen(void);
void load_race_menu_graphics(void);
void show_loan_granted(void);
void show_publisher_logos(void);
extern int selected_track_count;
extern int starting_money, configured_racer_count;
extern unsigned char selected_tracks[9];
extern int track_selection_cursor;
extern unsigned char track_selection_order[18];
void show_track_description(void);
void initialize_trig_tables(void);
void menu_startup_hook(void);
extern char help_font_widths[];
void draw_bitmap_text(const unsigned char *font, const char *widths,
                      const char *text, int offset);
struct NumericFontMetrics {
    unsigned char width, height, advances[11];
};
extern struct NumericFontMetrics numeric_font_metrics;
void draw_price_text(const char *text, int offset);
void show_shop_help(void);
#define menu_sound_pitch (sound_effect_pitches[27])
extern int menu_sound_volume;
void play_sound_effect(unsigned char channel, unsigned char sample, int mode, int volume, int pitch, int pan);
void restore_menu_border(int x, int y, int width, int height);
void draw_menu_border(int x, int y, int width, int height);
void draw_compact_menu_border(int x, int y, int width, int height);
void show_market_help(void);
void draw_market_continue_help(void);
void draw_shop_continue_help(void);
void capture_menu_screenshot(void);
void capture_race_screenshot(void);
void show_racing_help(void);
void show_no_race_bonus(void);
void draw_lapped_notice(void);
void draw_bankruptcy_notice(void);
extern char bankruptcy_lines[10][80];
extern char multiplayer_bankruptcy_lines[10][50];
extern char notice_font_widths[];
extern char record_font_widths[];
extern unsigned char key_f2_pressed;
extern unsigned char key_f3_pressed;
int measure_half_text(const char *text);
void show_centered_notice(const char *text);
extern char race_event_messages[][5][60];
#define message_sound_pitch (sound_effect_pitches[24])
void show_race_event_message(int message);
extern int continue_prompt_frame;
extern int waiting_prompt_frame;
extern int text_cursor_frame, text_cursor_toggle;
void update_text_entry_cursor(int x, int y, int advance, int animate, int origin_x, int origin_y);
void present_menu_rectangle(int offset, const unsigned char *pixels, int width, int height);
void wipe_menu_background(void);
void reveal_menu_background(int direction);
void reveal_tall_menu_background(int direction);
void blink_continue_prompt(void);
void blink_waiting_prompt(void);
extern int race_availability[4];
extern int signup_player_count;
void draw_race_signup_slots(void);
void prepare_race_availability(void);

extern float track_driving_data[512];
extern float track_driver_directions[256];
extern int track_overtaking_data[256];

void draw_track_records(int track);
void show_hall_of_fame(void);

extern int race_menu_refresh_pending, menu_music_resume_pending;
extern int race_exit_requested, race_cash_award, race_bonus_award;
extern int saved_menu_music_position, race_offer_enabled;
void draw_shop_profile(void);
void run_race_sequence(int mode);

#define market_purchase_pitch (sound_effect_pitches[29])
#define race_confirm_pitch (sound_effect_pitches[25])
void show_loan_granted(void);
void run_singleplayer_signup(void);

int read_key_pair(void);

#endif
