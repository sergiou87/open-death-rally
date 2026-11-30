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
    INPUT_ACTION_ANY            /* any key / any button */
} InputAction;

typedef struct {
    InputAction action;
    const char *label;
} InputHintItem;

/* Text label for the given action matching last input method and gamepad family. */
const char *input_glyph_label(InputAction action);

/* Short uppercase label suited for 320x200 fixed-width race overlays. */
const char *input_glyph_short_label(InputAction action);

/* Draw a pixel-art button/keycap glyph into menu_screen_buffer (640x480) at (x, y).
 * Returns pixel width drawn (including trailing spacing). */
int draw_input_glyph(int x, int y, InputAction action);

/* Draw a horizontal row of "[glyph] label" hints into menu_screen_buffer at (x, y),
 * clearing a strip of `clear_w` x 16 pixels with background color 196 first if clear_w > 0. */
void draw_input_hint_bar(int x, int y, int clear_w, const InputHintItem *items, int count);

/* Format a dynamic "Press <button> to <verb>" string into dst. */
void format_press_any_prompt(char *dst, int dst_size, const char *suffix);
void format_press_action_prompt(char *dst, int dst_size, const char *prefix,
                                InputAction action, const char *suffix);

/* Dynamic gamepad button label for race F1 info screen (indices 0..7 match joystick_names). */
const char *input_gamepad_race_label(int joy_index);

#endif /* DRALLY_GLYPHS_H */
