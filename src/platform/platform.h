#ifndef DRALLY_PLATFORM_H
#define DRALLY_PLATFORM_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Lifecycle */
int platform_init(void);
void platform_shutdown(void);
void platform_pump_events(void);
int platform_should_quit(void);
int platform_is_handheld(void);
int platform_net_ensure_connected(void);
void platform_net_disconnect(void);

/* Data directory & filesystem */
void platform_set_data_dir(const char *path);
const char *platform_get_data_dir(void);
int platform_resolve_data_path(const char *rel_path, char *out_buf, size_t out_size, int for_write);
FILE *platform_fopen(const char *path, const char *mode);
int platform_validate_data_dir(const char *dir, char *err_buf, size_t err_size);
int platform_load_data_dir(char *out_buf, size_t out_size);
int platform_save_data_dir(const char *dir);
int platform_ensure_data_dir(const char *cli_data_dir);

/* Video */
typedef enum {
    PLATFORM_SCALING_INTEGER = 0,
    PLATFORM_SCALING_ASPECT_FIT,
    PLATFORM_SCALING_ASPECT_CORRECT,
    PLATFORM_SCALING_ASPECT_FILL,
    PLATFORM_SCALING_FULLSCREEN,
    PLATFORM_SCALING_COUNT
} PlatformScalingMode;

extern unsigned char *sdl_vga_framebuffer;
int platform_video_init(void);
void platform_video_shutdown(void);
void platform_video_set_mode(int width, int height);
void platform_video_present(void);
void platform_video_mark_dirty_rect(int x, int y, int w, int h);
void platform_video_present_if_dirty(void);
void platform_video_flush_dirty_if_due(void);
void platform_video_update_viewport(void);
void platform_video_window_to_fb(int win_x, int win_y, int *fb_x, int *fb_y);
PlatformScalingMode platform_video_get_scaling_mode(void);
void platform_video_set_scaling_mode(PlatformScalingMode mode);
const char *platform_video_scaling_mode_name(PlatformScalingMode mode);
int platform_video_get_show_fps(void);
void platform_video_set_show_fps(int enabled);
typedef enum {
    PLATFORM_WINDOW_WINDOWED = 0,
    PLATFORM_WINDOW_BORDERLESS = 1,
    PLATFORM_WINDOW_FULLSCREEN = 2,
    PLATFORM_WINDOW_MODE_COUNT = 3
} PlatformWindowMode;

int platform_video_supports_window_mode(void);
PlatformWindowMode platform_video_default_window_mode(void);
PlatformWindowMode platform_video_get_window_mode(void);
void platform_video_set_window_mode(PlatformWindowMode mode);
const char *platform_video_window_mode_name(PlatformWindowMode mode);
int platform_video_get_resolution_count(void);
int platform_video_get_resolution_index(void);
void platform_video_set_resolution_index(int index);
void platform_video_get_resolution(int *out_w, int *out_h);
void platform_video_set_resolution(int width, int height);
void platform_video_dac_outp(unsigned port, int value);
int platform_video_dac_inp(unsigned port);

/* Audio (SDL2_mixer) */
int platform_audio_init(void);
void platform_audio_shutdown(void);
void platform_audio_lock(void);
void platform_audio_unlock(void);

/* Input */
typedef enum {
    PLATFORM_INPUT_KEYBOARD = 0,
    PLATFORM_INPUT_GAMEPAD
} PlatformInputMethod;

typedef enum {
    PLATFORM_GAMEPAD_XBOX = 0,
    PLATFORM_GAMEPAD_PLAYSTATION,
    PLATFORM_GAMEPAD_NINTENDO
} PlatformGamepadType;

typedef enum {
    PLATFORM_BTN_A = 0,
    PLATFORM_BTN_B,
    PLATFORM_BTN_X,
    PLATFORM_BTN_Y,
    PLATFORM_BTN_START,
    PLATFORM_BTN_BACK,
    PLATFORM_BTN_LB,
    PLATFORM_BTN_RB,
    PLATFORM_BTN_LT,
    PLATFORM_BTN_RT,
    PLATFORM_BTN_DPAD_UP,
    PLATFORM_BTN_DPAD_DOWN,
    PLATFORM_BTN_DPAD_LEFT,
    PLATFORM_BTN_DPAD_RIGHT,
    PLATFORM_BTN_COUNT
} PlatformGamepadButton;

int platform_input_init(void);
void platform_input_shutdown(void);
#define PLATFORM_MAX_GAMEPADS 4

typedef enum {
    PLATFORM_MENU_OWNER_ANY = -1,
    PLATFORM_MENU_OWNER_KEYBOARD = 0,
    PLATFORM_MENU_OWNER_GAMEPAD_0 = 2,
    PLATFORM_MENU_OWNER_GAMEPAD_1 = 3,
    PLATFORM_MENU_OWNER_GAMEPAD_2 = 4,
    PLATFORM_MENU_OWNER_GAMEPAD_3 = 5
} PlatformMenuOwner;

void platform_input_begin_pump(void);
void platform_input_handle_event(const void *sdl_event);
void platform_input_end_pump(void);
void platform_input_set_menu_owner(PlatformMenuOwner owner);
int platform_read_gameport_buttons(void);
PlatformInputMethod platform_input_get_last_method(void);
PlatformGamepadType platform_input_get_gamepad_type(void);
int platform_input_has_gamepad(void);
int platform_input_gamepad_count(void);
int platform_input_gamepad_is_connected(int pad_index);
int platform_input_read_gamepad_controls(int pad_index);
int platform_input_read_keyboard_p2_controls(void);
int platform_input_consume_button(PlatformGamepadButton btn);
int platform_input_is_button_down(PlatformGamepadButton btn);
void platform_input_clear_buttons(void);

/* Native platform on-screen keyboard hook.
 * Returns 1 on confirm, 0 on cancel, -1 if no native OSK is available. */
int platform_prompt_text(const char *title, char *out_buf, int max_len,
                         const unsigned char *allowed);

/* Timer */
void platform_timer_init(void);
void platform_timer_shutdown(void);
void platform_timer_update(void);
unsigned platform_bios_ticks(void);

#endif /* DRALLY_PLATFORM_H */
