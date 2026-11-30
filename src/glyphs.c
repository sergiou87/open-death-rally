#include "glyphs.h"
#include "assets.h"
#include "drally.h"
#include "palette.h"
#include <stdio.h>
#include <string.h>

/* Find the closest color index in normalized_menu_palette (6-bit VGA RGB 0..63). */
static unsigned char find_menu_color(int r6, int g6, int b6)
{
    int i, best = 7;
    int best_dist = 0x7fffffff;

    for (i = 1; i < 256; ++i) {
        int r = (int)(((long long)normalized_menu_palette[i][0] * 100 + 32768) >> 16);
        int g = (int)(((long long)normalized_menu_palette[i][1] * 100 + 32768) >> 16);
        int b = (int)(((long long)normalized_menu_palette[i][2] * 100 + 32768) >> 16);
        int dr = r - r6;
        int dg = g - g6;
        int db = b - b6;
        int dist = dr * dr + dg * dg + db * db;
        if (dist < best_dist) {
            best_dist = dist;
            best = i;
        }
    }
    return (unsigned char)best;
}

static void put_px(int x, int y, unsigned char c)
{
    if (x >= 0 && x < 640 && y >= 0 && y < 480)
        menu_screen_buffer[y * 640 + x] = c;
}

static void draw_circle_badge(int x, int y, unsigned char fill, unsigned char border)
{
    /* 13x13 circular badge mask */
    static const unsigned short mask[13] = {
        0x03E0, 0x0FF8, 0x1FFC, 0x3FFE, 0x7FFF, 0x7FFF,
        0x7FFF, 0x7FFF, 0x7FFF, 0x3FFE, 0x1FFC, 0x0FF8, 0x03E0
    };
    static const unsigned short inner[13] = {
        0x0000, 0x03E0, 0x0FF8, 0x1FFC, 0x3FFE, 0x3FFE,
        0x3FFE, 0x3FFE, 0x3FFE, 0x1FFC, 0x0FF8, 0x03E0, 0x0000
    };
    int row, col;

    for (row = 0; row < 13; ++row) {
        for (col = 0; col < 13; ++col) {
            unsigned short bit = (unsigned short)(1u << (12 - col));
            if (inner[row] & bit)
                put_px(x + col, y + row, fill);
            else if (mask[row] & bit)
                put_px(x + col, y + row, border);
        }
    }
}

static void draw_pill_badge(int x, int y, int w, unsigned char fill, unsigned char border)
{
    int row, col;

    for (row = 0; row < 13; ++row) {
        for (col = 0; col < w; ++col) {
            int corner = (row == 0 || row == 12) && (col == 0 || col == w - 1);
            int edge = (row == 0 || row == 12 || col == 0 || col == w - 1 ||
                        ((row == 1 || row == 11) && (col == 1 || col == w - 2)));
            if (corner)
                continue;
            put_px(x + col, y + row, edge ? border : fill);
        }
    }
}

/* 7x7 monochrome symbol bitmaps (bit 6 = leftmost pixel). */
static void draw_icon_7x7(int x, int y, const unsigned char rows[7], unsigned char color)
{
    int r, c;
    for (r = 0; r < 7; ++r) {
        for (c = 0; c < 7; ++c) {
            if (rows[r] & (1u << (6 - c)))
                put_px(x + c, y + r, color);
        }
    }
}

static const unsigned char ICON_A[7] = { 0x1C, 0x22, 0x41, 0x7F, 0x41, 0x41, 0x41 };
static const unsigned char ICON_B[7] = { 0x7C, 0x42, 0x42, 0x7C, 0x42, 0x42, 0x7C };
static const unsigned char ICON_X[7] = { 0x41, 0x22, 0x14, 0x08, 0x14, 0x22, 0x41 };
static const unsigned char ICON_Y[7] = { 0x41, 0x22, 0x14, 0x08, 0x08, 0x08, 0x08 };
static const unsigned char ICON_CROSS[7]    = { 0x41, 0x22, 0x14, 0x08, 0x14, 0x22, 0x41 };
static const unsigned char ICON_CIRCLE[7]   = { 0x1C, 0x22, 0x41, 0x41, 0x41, 0x22, 0x1C };
static const unsigned char ICON_SQUARE[7]   = { 0x7F, 0x41, 0x41, 0x41, 0x41, 0x41, 0x7F };
static const unsigned char ICON_TRIANGLE[7] = { 0x08, 0x14, 0x14, 0x22, 0x22, 0x41, 0x7F };
static const unsigned char ICON_PLUS[7]     = { 0x08, 0x08, 0x08, 0x7F, 0x08, 0x08, 0x08 };
static const unsigned char ICON_MINUS[7]    = { 0x00, 0x00, 0x00, 0x7F, 0x00, 0x00, 0x00 };
static const unsigned char ICON_DPAD[7]     = { 0x1C, 0x14, 0x7F, 0x41, 0x7F, 0x14, 0x1C };
static const unsigned char ICON_DPAD_UD[7]  = { 0x08, 0x1C, 0x3E, 0x00, 0x3E, 0x1C, 0x08 };
static const unsigned char ICON_DPAD_LR[7]  = { 0x00, 0x22, 0x63, 0x77, 0x63, 0x22, 0x00 };

static int measure_small_text(const char *s)
{
    int w = 0;
    while (*s) {
        unsigned char ch = (unsigned char)*s++;
        if (ch >= 32)
            w += (unsigned char)notice_font_widths[ch - 30];
    }
    return w;
}

const char *input_glyph_label(InputAction action)
{
    PlatformInputMethod method = platform_input_get_last_method();
    PlatformGamepadType pad = platform_input_get_gamepad_type();

    if (method == PLATFORM_INPUT_KEYBOARD) {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "Enter";
        case INPUT_ACTION_BACK:    return "Esc";
        case INPUT_ACTION_EDIT:    return "Type";
        case INPUT_ACTION_ALT:     return "Space";
        case INPUT_ACTION_START:   return "Enter";
        case INPUT_ACTION_INFO:    return "F1";
        case INPUT_ACTION_PAUSE:   return "P";
        case INPUT_ACTION_NAV:     return "Arrows";
        case INPUT_ACTION_NAV_UD:  return "Up/Down";
        case INPUT_ACTION_NAV_LR:  return "Left/Right";
        case INPUT_ACTION_ANY:     return "any key";
        }
        return "key";
    }

    if (pad == PLATFORM_GAMEPAD_PLAYSTATION) {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "Cross";
        case INPUT_ACTION_BACK:    return "Circle";
        case INPUT_ACTION_EDIT:    return "Square";
        case INPUT_ACTION_ALT:     return "Triangle";
        case INPUT_ACTION_START:   return "Options";
        case INPUT_ACTION_INFO:    return "Share";
        case INPUT_ACTION_PAUSE:   return "Options";
        case INPUT_ACTION_NAV:     return "D-Pad";
        case INPUT_ACTION_NAV_UD:  return "D-Pad";
        case INPUT_ACTION_NAV_LR:  return "D-Pad";
        case INPUT_ACTION_ANY:     return "any button";
        }
    } else if (pad == PLATFORM_GAMEPAD_NINTENDO) {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "A";
        case INPUT_ACTION_BACK:    return "B";
        case INPUT_ACTION_EDIT:    return "X";
        case INPUT_ACTION_ALT:     return "Y";
        case INPUT_ACTION_START:   return "+";
        case INPUT_ACTION_INFO:    return "-";
        case INPUT_ACTION_PAUSE:   return "+";
        case INPUT_ACTION_NAV:     return "D-Pad";
        case INPUT_ACTION_NAV_UD:  return "D-Pad";
        case INPUT_ACTION_NAV_LR:  return "D-Pad";
        case INPUT_ACTION_ANY:     return "any button";
        }
    } else {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "A";
        case INPUT_ACTION_BACK:    return "B";
        case INPUT_ACTION_EDIT:    return "X";
        case INPUT_ACTION_ALT:     return "Y";
        case INPUT_ACTION_START:   return "Start";
        case INPUT_ACTION_INFO:    return "Back";
        case INPUT_ACTION_PAUSE:   return "Start";
        case INPUT_ACTION_NAV:     return "D-Pad";
        case INPUT_ACTION_NAV_UD:  return "D-Pad";
        case INPUT_ACTION_NAV_LR:  return "D-Pad";
        case INPUT_ACTION_ANY:     return "any button";
        }
    }
    return "button";
}

const char *input_glyph_short_label(InputAction action)
{
    PlatformInputMethod method = platform_input_get_last_method();
    PlatformGamepadType pad = platform_input_get_gamepad_type();

    if (method == PLATFORM_INPUT_KEYBOARD) {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "ENTER";
        case INPUT_ACTION_BACK:    return "ESC";
        case INPUT_ACTION_EDIT:    return "KEY";
        case INPUT_ACTION_ALT:     return "SPACE";
        case INPUT_ACTION_START:   return "ENTER";
        case INPUT_ACTION_INFO:    return "F1";
        case INPUT_ACTION_PAUSE:   return "P";
        case INPUT_ACTION_NAV:     return "ARROWS";
        case INPUT_ACTION_NAV_UD:  return "UP/DN";
        case INPUT_ACTION_NAV_LR:  return "L/R";
        case INPUT_ACTION_ANY:     return "ANY KEY";
        }
    } else if (pad == PLATFORM_GAMEPAD_PLAYSTATION) {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "CROSS";
        case INPUT_ACTION_BACK:    return "CIRCLE";
        case INPUT_ACTION_EDIT:    return "SQUARE";
        case INPUT_ACTION_ALT:     return "TRIANGLE";
        case INPUT_ACTION_START:   return "OPT";
        case INPUT_ACTION_INFO:    return "SHARE";
        case INPUT_ACTION_PAUSE:   return "OPT";
        case INPUT_ACTION_NAV:     return "D-PAD";
        case INPUT_ACTION_NAV_UD:  return "D-PAD";
        case INPUT_ACTION_NAV_LR:  return "D-PAD";
        case INPUT_ACTION_ANY:     return "BUTTON";
        }
    } else if (pad == PLATFORM_GAMEPAD_NINTENDO) {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "A";
        case INPUT_ACTION_BACK:    return "B";
        case INPUT_ACTION_EDIT:    return "X";
        case INPUT_ACTION_ALT:     return "Y";
        case INPUT_ACTION_START:   return "+";
        case INPUT_ACTION_INFO:    return "-";
        case INPUT_ACTION_PAUSE:   return "+";
        case INPUT_ACTION_NAV:     return "D-PAD";
        case INPUT_ACTION_NAV_UD:  return "D-PAD";
        case INPUT_ACTION_NAV_LR:  return "D-PAD";
        case INPUT_ACTION_ANY:     return "BUTTON";
        }
    } else {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "A";
        case INPUT_ACTION_BACK:    return "B";
        case INPUT_ACTION_EDIT:    return "X";
        case INPUT_ACTION_ALT:     return "Y";
        case INPUT_ACTION_START:   return "START";
        case INPUT_ACTION_INFO:    return "BACK";
        case INPUT_ACTION_PAUSE:   return "START";
        case INPUT_ACTION_NAV:     return "D-PAD";
        case INPUT_ACTION_NAV_UD:  return "D-PAD";
        case INPUT_ACTION_NAV_LR:  return "D-PAD";
        case INPUT_ACTION_ANY:     return "BUTTON";
        }
    }
    return "BTN";
}

int draw_input_glyph(int x, int y, InputAction action)
{
    PlatformInputMethod method = platform_input_get_last_method();
    PlatformGamepadType pad = platform_input_get_gamepad_type();
    unsigned char col_bg = find_menu_color(10, 10, 12);
    unsigned char col_border = find_menu_color(44, 44, 48);
    unsigned char col_white = find_menu_color(63, 63, 63);
    unsigned char col_green = find_menu_color(14, 54, 18);
    unsigned char col_red = find_menu_color(58, 16, 16);
    unsigned char col_blue = find_menu_color(18, 36, 62);
    unsigned char col_yellow = find_menu_color(60, 52, 14);
    unsigned char col_pink = find_menu_color(58, 28, 48);

    if (method == PLATFORM_INPUT_GAMEPAD) {
        if (action == INPUT_ACTION_NAV || action == INPUT_ACTION_NAV_UD || action == INPUT_ACTION_NAV_LR) {
            const unsigned char *ico = ICON_DPAD;
            if (action == INPUT_ACTION_NAV_UD) ico = ICON_DPAD_UD;
            else if (action == INPUT_ACTION_NAV_LR) ico = ICON_DPAD_LR;
            draw_circle_badge(x, y, col_bg, col_border);
            draw_icon_7x7(x + 3, y + 3, ico, col_white);
            return 16;
        }

        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) {
            switch (action) {
            case INPUT_ACTION_CONFIRM:
                draw_circle_badge(x, y, col_bg, col_border);
                draw_icon_7x7(x + 3, y + 3, ICON_CROSS, col_blue);
                return 16;
            case INPUT_ACTION_BACK:
                draw_circle_badge(x, y, col_bg, col_border);
                draw_icon_7x7(x + 3, y + 3, ICON_CIRCLE, col_red);
                return 16;
            case INPUT_ACTION_EDIT:
                draw_circle_badge(x, y, col_bg, col_border);
                draw_icon_7x7(x + 3, y + 3, ICON_SQUARE, col_pink);
                return 16;
            case INPUT_ACTION_ALT:
                draw_circle_badge(x, y, col_bg, col_border);
                draw_icon_7x7(x + 3, y + 3, ICON_TRIANGLE, col_green);
                return 16;
            default:
                break;
            }
        } else if (pad == PLATFORM_GAMEPAD_NINTENDO) {
            switch (action) {
            case INPUT_ACTION_CONFIRM:
                draw_circle_badge(x, y, col_bg, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_A, col_white);
                return 16;
            case INPUT_ACTION_BACK:
                draw_circle_badge(x, y, col_bg, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_B, col_white);
                return 16;
            case INPUT_ACTION_EDIT:
                draw_circle_badge(x, y, col_bg, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_X, col_white);
                return 16;
            case INPUT_ACTION_ALT:
                draw_circle_badge(x, y, col_bg, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_Y, col_white);
                return 16;
            case INPUT_ACTION_START:
            case INPUT_ACTION_PAUSE:
                draw_circle_badge(x, y, col_bg, col_border);
                draw_icon_7x7(x + 3, y + 3, ICON_PLUS, col_white);
                return 16;
            case INPUT_ACTION_INFO:
                draw_circle_badge(x, y, col_bg, col_border);
                draw_icon_7x7(x + 3, y + 3, ICON_MINUS, col_white);
                return 16;
            default:
                break;
            }
        } else {
            /* Xbox / generic */
            switch (action) {
            case INPUT_ACTION_CONFIRM:
                draw_circle_badge(x, y, col_green, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_A, col_white);
                return 16;
            case INPUT_ACTION_BACK:
                draw_circle_badge(x, y, col_red, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_B, col_white);
                return 16;
            case INPUT_ACTION_EDIT:
                draw_circle_badge(x, y, col_blue, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_X, col_white);
                return 16;
            case INPUT_ACTION_ALT:
                draw_circle_badge(x, y, col_yellow, col_white);
                draw_icon_7x7(x + 3, y + 3, ICON_Y, col_bg);
                return 16;
            default:
                break;
            }
        }
    }

    /* Pill keycap fallback (keyboard keys, Start/Options/Back/Share). */
    {
        const char *lbl = input_glyph_label(action);
        int tw = measure_small_text(lbl);
        int pw = tw + 10;
        if (pw < 18)
            pw = 18;
        draw_pill_badge(x, y, pw, col_bg, col_border);
        draw_bitmap_text(small_font_white, notice_font_widths, lbl,
                         (y + 1) * 640 + x + (pw - tw) / 2);
        return pw + 4;
    }
}

void draw_input_hint_bar(int x, int y, int clear_w, const InputHintItem *items, int count)
{
    int i, cur_x = x;

    if (clear_w > 0) {
        int row;
        for (row = 0; row < 16; ++row) {
            if (y + row >= 0 && y + row < 480)
                memset(menu_screen_buffer + (y + row) * 640 + x, 196, (size_t)clear_w);
        }
    }

    for (i = 0; i < count; ++i) {
        cur_x += draw_input_glyph(cur_x, y + 1, items[i].action);
        if (items[i].label && items[i].label[0]) {
            draw_bitmap_text(small_font_yellow, notice_font_widths, items[i].label,
                             (y + 2) * 640 + cur_x);
            cur_x += measure_small_text(items[i].label) + 12;
        }
    }
}

void format_press_any_prompt(char *dst, int dst_size, const char *suffix)
{
    const char *what = input_glyph_label(INPUT_ACTION_ANY);
    snprintf(dst, (size_t)dst_size, "Press %s%s", what, suffix ? suffix : "");
}

void format_press_action_prompt(char *dst, int dst_size, const char *prefix,
                                InputAction action, const char *suffix)
{
    snprintf(dst, (size_t)dst_size, "%s%s%s",
             prefix ? prefix : "",
             input_glyph_label(action),
             suffix ? suffix : "");
}

const char *input_gamepad_race_label(int joy_index)
{
    PlatformGamepadType pad = platform_input_get_gamepad_type();
    switch (joy_index) {
    case 0: return "UP";
    case 1: return "DOWN";
    case 2: return "LEFT";
    case 3: return "RIGHT";
    case 4:
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "CROSS";
        return "A BUTTON";
    case 5:
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "CIRCLE";
        return "B BUTTON";
    case 6:
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "SQUARE";
        return "X BUTTON";
    case 7:
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "TRIANGLE";
        return "Y BUTTON";
    default:
        return "BUTTON";
    }
}
