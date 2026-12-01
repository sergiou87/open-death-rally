#ifndef DRALLY_GLYPHS_H
#define DRALLY_GLYPHS_H

#include "platform/platform.h"

typedef enum {
    INPUT_ACTION_CONFIRM = 0,   /* Enter / A / Cross */
    INPUT_ACTION_BACK,          /* Esc / B / Circle */
    INPUT_ACTION_EDIT,          /* X / Square (open OSK) */
    INPUT_ACTION_ALT,           /* Space / Y / Triangle */
    INPUT_ACTION_START,         /* Enter / Menu / Options / + */
    INPUT_ACTION_INFO,          /* F1 / View / Share / - */
    INPUT_ACTION_PAUSE,         /* P / Menu / Options / + */
    INPUT_ACTION_NAV,           /* Arrows / D-Pad */
    INPUT_ACTION_NAV_UD,        /* Up/Down / D-Pad */
    INPUT_ACTION_NAV_LR,        /* Left/Right / D-Pad */
    INPUT_ACTION_DPAD_UP,       /* D-Pad Up */
    INPUT_ACTION_DPAD_DOWN,     /* D-Pad Down */
    INPUT_ACTION_DPAD_LEFT,     /* D-Pad Left */
    INPUT_ACTION_DPAD_RIGHT,    /* D-Pad Right */
    INPUT_ACTION_LB,            /* LB / L1 / L */
    INPUT_ACTION_RB,            /* RB / R1 / R */
    INPUT_ACTION_LT,            /* LT / L2 / ZL */
    INPUT_ACTION_RT,            /* RT / R2 / ZR */
    INPUT_ACTION_ANY            /* any key / any button */
} InputAction;

typedef struct {
    InputAction action;
    const char *label;
} InputHintItem;

/* Control-byte tokens recognized inline by draw_bitmap_text / draw_menu_text /
 * draw_overlay_text / draw_small_menu_text to render controller button glyphs
 * directly inside menu and race strings. */
#define GLYPH_TOKEN_BASE  1
#define GLYPH_TOKEN_MAX   18
#define GLYPH_TOK_CONFIRM    "\x01"
#define GLYPH_TOK_BACK       "\x02"
#define GLYPH_TOK_EDIT       "\x03"
#define GLYPH_TOK_ALT        "\x04"
#define GLYPH_TOK_START      "\x05"
#define GLYPH_TOK_INFO       "\x06"
#define GLYPH_TOK_PAUSE      "\x07"
#define GLYPH_TOK_NAV        "\x08"
#define GLYPH_TOK_NAV_UD     "\x09"
#define GLYPH_TOK_NAV_LR     "\x0A"
#define GLYPH_TOK_DPAD_UP    "\x0B"
#define GLYPH_TOK_DPAD_DOWN  "\x0C"
#define GLYPH_TOK_DPAD_LEFT  "\x0D"
#define GLYPH_TOK_DPAD_RIGHT "\x0E"
#define GLYPH_TOK_LB         "\x0F"
#define GLYPH_TOK_RB         "\x10"
#define GLYPH_TOK_LT         "\x11"
#define GLYPH_TOK_RT         "\x12"

/* Text label for the given action matching last input method and gamepad family. */
const char *input_glyph_label(InputAction action);

/* Inline hint string: returns original kbd_text when keyboard is active,
 * or the 1-byte inline glyph token when a gamepad is active. */
const char *input_inline_glyph(InputAction action, const char *kbd_text);

/* Short uppercase label suited for 320x200 fixed-width race overlays. */
const char *input_glyph_short_label(InputAction action);

/* Draw a pixel-art button/keycap glyph into menu_screen_buffer (640x480) at (x, y).
 * draw_input_glyph includes trailing spacing; draw_input_glyph_inline returns exact badge width. */
int draw_input_glyph(int x, int y, InputAction action);
int draw_input_glyph_inline(int x, int y, InputAction action);

/* Draw a horizontal row of "[glyph] label" hints into menu_screen_buffer at (x, y),
 * clearing a strip of `clear_w` x 16 pixels with background color 196 first if clear_w > 0. */
void draw_input_hint_bar(int x, int y, int clear_w, const InputHintItem *items, int count);

/* Format menu bottom-bar navigation hints (original text for keyboard, inline glyphs for gamepad). */
void format_menu_nav_hint(char *dst, int dst_size);
void format_newgame_nav_hint(char *dst, int dst_size);
void sync_menu_nav_hints(void);

/* Format a dynamic "Press <button> to <verb>" string into dst. */
void format_press_any_prompt(char *dst, int dst_size, const char *suffix);
void format_press_any_prompt_with_widths(char *dst, int dst_size, const char *suffix,
                                         const char *widths);
void format_press_action_prompt(char *dst, int dst_size, const char *prefix,
                                InputAction action, const char *kbd_text,
                                const char *suffix);

/* Read input for "Press any key / [A] to continue" prompts: accepts any key
 * on keyboard, or only the Confirm (A/Cross) button on a controller. */
int read_continue_input(void);

/* Compact 7px-tall controller glyphs for 320x200 race overlays and F1 info screen. */
int draw_race_glyph(unsigned char *buf, int stride, int buf_h, int x, int y,
                    const unsigned char *pal, InputAction action);
int measure_race_glyph(InputAction action);
int measure_race_text(const char *text);

/* Dynamic gamepad button label/glyph for race F1 info screen (matches joystick_actions[]). */
const char *input_gamepad_race_label(int joy_action);
const char *input_gamepad_race_glyph(int joy_action);

#endif /* DRALLY_GLYPHS_H */
