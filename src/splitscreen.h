#ifndef DRALLY_SPLITSCREEN_H
#define DRALLY_SPLITSCREEN_H

#define SPLIT_SCREEN_MAX_PLAYERS 4

/* Input device IDs for split_screen_input_devices[player] */
#define SPLIT_INPUT_KB_ARROWS (-1)
#define SPLIT_INPUT_KB_WASD   (-2)
/* 0..3 = SDL Gamepad index 0..3 */

extern int split_screen_active;
extern int split_screen_player_count;
extern int split_screen_input_devices[SPLIT_SCREEN_MAX_PLAYERS];
extern int split_screen_rendering_viewport;
extern int split_screen_shop_turn_done;

int split_screen_is_human(int racer);
int split_screen_racer_for_slot(int slot);
int split_screen_fb_width(void);
int split_screen_fb_height(void);
void split_screen_enter_video_mode(void);
void split_screen_enter_overlay_mode(void);
void split_screen_leave_overlay_mode(void);

void split_screen_auto_assign_inputs(void);
const char *split_screen_input_label(int device_id);
int split_screen_cycle_input(int device_id, int delta);
unsigned char split_screen_read_player_controls(int player_index);

void split_screen_reset_cameras(void);
void split_screen_load_camera(int player_index);
void split_screen_save_camera(int player_index);

void split_screen_blit_viewport(int player_index);
void split_screen_blit_sidebar(void);
void split_screen_draw_extra_panels(void);

void run_split_screen_menu(void);

#endif /* DRALLY_SPLITSCREEN_H */
