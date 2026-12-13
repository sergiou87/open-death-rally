#ifndef DRALLY_SPLITSCREEN_H
#define DRALLY_SPLITSCREEN_H

#define SPLIT_SCREEN_MAX_PLAYERS 4

/* Input device IDs for split_screen_input_devices[player] */
#define SPLIT_INPUT_KEYBOARD  (-1)
#define SPLIT_INPUT_BOT_EASY  (-3)
#define SPLIT_INPUT_BOT_MED   (-4)
#define SPLIT_INPUT_BOT_HARD  (-5)
#define SPLIT_INPUT_REMOVED   (-6)
/* 0..3 = SDL Gamepad index 0..3 */

extern int split_screen_active;
extern int split_screen_player_count;
extern int split_screen_input_devices[SPLIT_SCREEN_MAX_PLAYERS];
extern int split_screen_rendering_viewport;
extern int split_screen_shop_turn_done;
extern int split_screen_match_aborted;

int split_screen_is_bot(int device_id);
int split_screen_is_removed(int device_id);
int split_screen_is_valid_input(int device_id);
int split_screen_bot_difficulty(int device_id);
int split_screen_human_count(void);
int split_screen_viewport_count(void);
int split_screen_human_slot_for_viewport(int vp);
int split_screen_racer_for_viewport(int vp);
int split_screen_is_human(int racer);
int split_screen_is_racer_removed(int racer);
int split_screen_racer_difficulty(int racer);
int split_screen_racer_for_slot(int slot);
int split_screen_fb_width(void);
int split_screen_fb_height(void);
void split_screen_get_viewport_dims(int *w, int *h, int *hud_w);
void split_screen_prepare_race(void);
void split_screen_tick_clocks(int delta_ticks);
int split_screen_on_lap_complete(int racer);
void split_screen_record_race_awards(int racer, int finish_position, int cash_award, int bonus_award);
void split_screen_load_player_stats(int orig_slot);
void split_screen_record_race_bonuses(int player_count);
void split_screen_enter_video_mode(void);
void split_screen_enter_overlay_mode(void);
void split_screen_leave_overlay_mode(void);
void split_screen_start_engines(void);
int split_screen_update_engines(void);

void split_screen_auto_assign_inputs(void);
const char *split_screen_input_label(int device_id);
int split_screen_cycle_input(int device_id, int delta);
unsigned char split_screen_read_player_controls(int player_index);

void split_screen_reset_cameras(void);
void split_screen_load_camera(int player_index);
void split_screen_save_camera(int player_index);

void split_screen_blit_viewport(int vp_index);
void split_screen_blit_sidebar(void);
void split_screen_draw_extra_panels(void);

int split_screen_check_controller_disconnect_menu(int active_orig_player);
int split_screen_check_controller_disconnect_race(void);
int split_screen_confirm_abort_shop(void);

void run_split_screen_menu(void);

#endif /* DRALLY_SPLITSCREEN_H */
