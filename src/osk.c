#include "osk.h"
#include "assets.h"
#include "controls.h"
#include "drally.h"
#include "glyphs.h"
#include "palette.h"
#include "platform/platform.h"
#include "soundcfg.h"
#include <stdlib.h>
#include <string.h>

#define OSK_COLS 10
#define OSK_CHAR_ROWS 4
#define OSK_TOTAL_ROWS 5

#define OSK_BOX_X 76
#define OSK_BOX_Y 136
#define OSK_BOX_W 488
#define OSK_BOX_H 244

static const char osk_grid[OSK_CHAR_ROWS][OSK_COLS] = {
    { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0' },
    { 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P' },
    { 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', '-' },
    { 'Z', 'X', 'C', 'V', 'B', 'N', 'M', ',', '.', '/' }
};

enum {
    OSK_ACT_SPACE = 0,
    OSK_ACT_DEL,
    OSK_ACT_OK,
    OSK_ACT_CANCEL,
    OSK_ACT_COUNT
};

static const char *osk_action_labels[OSK_ACT_COUNT] = {
    "SPACE", "DEL", "OK", "CANCEL"
};

static int osk_measure_big_width(const char *s)
{
    int w = 0;
    while (*s) {
        unsigned char ch = (unsigned char)*s++;
        if (ch >= 32)
            w += (unsigned char)help_font_widths[ch - 30];
    }
    return w;
}

static int osk_measure_small_width(const char *s)
{
    int w = 0;
    while (*s) {
        unsigned char ch = (unsigned char)*s++;
        if (ch >= 32)
            w += (unsigned char)notice_font_widths[ch - 30];
    }
    return w;
}

static int osk_char_allowed(char ch, const unsigned char *allowed)
{
    unsigned char uc = (unsigned char)ch;
    if (!allowed)
        return 1;
    if (allowed[uc] == 1)
        return 1;
    if (uc >= 'A' && uc <= 'Z' && allowed[uc + 32] == 1)
        return 1;
    return 0;
}

static void osk_draw_rect(int x, int y, int w, int h, unsigned char fill, unsigned char border)
{
    int r;
    for (r = 0; r < h; ++r) {
        unsigned char *row = menu_screen_buffer + (y + r) * 640 + x;
        if (r == 0 || r == h - 1) {
            memset(row, border, (size_t)w);
        } else {
            memset(row, fill, (size_t)w);
            row[0] = border;
            row[w - 1] = border;
        }
    }
}

static void osk_render(const char *title, const char *buf, int max_len,
                       const unsigned char *allowed, int sel_row, int sel_col,
                       int blink_on)
{
    int r, c;
    int field_x = OSK_BOX_X + 20;
    int field_y = OSK_BOX_Y + 28;
    int field_w = OSK_BOX_W - 40;
    int text_w;
    InputHintItem hints[4];

    draw_menu_box(OSK_BOX_X, OSK_BOX_Y, OSK_BOX_W, OSK_BOX_H, 1);

    /* Title */
    draw_bitmap_text(small_font_white, notice_font_widths,
                     (title && title[0]) ? title : "Enter text",
                     (OSK_BOX_Y + 10) * 640 + field_x);

    /* Text preview box */
    osk_draw_rect(field_x, field_y, field_w, 34, 196, 4);
    if (buf[0]) {
        draw_bitmap_text(big_font_yellow, help_font_widths, buf,
                         (field_y + 2) * 640 + field_x + 8);
    }
    text_w = osk_measure_big_width(buf);
    if (blink_on && (int)strlen(buf) < max_len) {
        int cx = field_x + 8 + text_w + 2;
        if (cx + 4 < field_x + field_w - 4) {
            for (r = 5; r < 27; ++r)
                memset(menu_screen_buffer + (field_y + r) * 640 + cx, 7, 3);
        }
    }

    /* Character grid (4 x 10) */
    for (r = 0; r < OSK_CHAR_ROWS; ++r) {
        for (c = 0; c < OSK_COLS; ++c) {
            int kx = OSK_BOX_X + 24 + c * 44;
            int ky = OSK_BOX_Y + 70 + r * 24;
            int enabled = osk_char_allowed(osk_grid[r][c], allowed);
            int selected = (sel_row == r && sel_col == c);
            char label[2];
            int tw;

            label[0] = osk_grid[r][c];
            label[1] = 0;
            osk_draw_rect(kx, ky, 40, 21, selected ? 4 : 196, selected ? 7 : 4);
            tw = osk_measure_small_width(label);
            draw_bitmap_text(selected ? small_font_white :
                             (enabled ? small_font_yellow : small_font_gray),
                             notice_font_widths, label,
                             (ky + 4) * 640 + kx + (40 - tw) / 2);
        }
    }

    /* Bottom action buttons: SPACE, DEL, OK, CANCEL */
    for (c = 0; c < OSK_ACT_COUNT; ++c) {
        int bx = OSK_BOX_X + 24 + c * 111;
        int by = OSK_BOX_Y + 170;
        int bw = 105;
        int selected = (sel_row == OSK_CHAR_ROWS && sel_col == c);
        int enabled = 1;
        int tw;

        if (c == OSK_ACT_SPACE && !osk_char_allowed(' ', allowed))
            enabled = 0;
        if (c == OSK_ACT_OK && buf[0] == 0)
            enabled = 0;

        osk_draw_rect(bx, by, bw, 22, selected ? 4 : 196, selected ? 7 : 4);
        tw = osk_measure_small_width(osk_action_labels[c]);
        draw_bitmap_text(selected ? small_font_white :
                         (enabled ? small_font_yellow : small_font_gray),
                         notice_font_widths, osk_action_labels[c],
                         (by + 5) * 640 + bx + (bw - tw) / 2);
    }

    /* Dynamic hint bar */
    hints[0].action = INPUT_ACTION_CONFIRM;
    hints[0].label = "Type";
    hints[1].action = INPUT_ACTION_BACK;
    hints[1].label = "Del";
    hints[2].action = INPUT_ACTION_ALT;
    hints[2].label = "Space";
    hints[3].action = INPUT_ACTION_START;
    hints[3].label = "OK";
    draw_input_hint_bar(OSK_BOX_X + 24, OSK_BOX_Y + 206, OSK_BOX_W - 48, hints, 4);

    present_menu_rectangle(OSK_BOX_Y * 640 + OSK_BOX_X,
                           menu_screen_buffer + OSK_BOX_Y * 640 + OSK_BOX_X,
                           OSK_BOX_W, OSK_BOX_H);
}

static void osk_append_char(char *buf, int max_len, int max_pixel_width,
                            const unsigned char *allowed, char ch)
{
    int len = (int)strlen(buf);
    char stored = ch;

    if (!osk_char_allowed(ch, allowed))
        return;
    if (len >= max_len || len >= 48)
        return;
    if (stored >= 'A' && stored <= 'Z')
        stored = (char)(stored + 32);
    if (osk_measure_big_width(buf) + (unsigned char)help_font_widths[(unsigned char)stored - 30] > max_pixel_width)
        return;

    buf[len] = stored;
    buf[len + 1] = 0;
    play_sound_effect(1, 28, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
}

static void osk_backspace(char *buf)
{
    int len = (int)strlen(buf);
    if (len > 0) {
        buf[len - 1] = 0;
        play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[23], MIXER_PAN_CENTER);
    }
}

int run_osk_text_input(const char *title, char *text, int max_len,
                       int max_pixel_width, const unsigned char *allowed)
{
    char buf[50];
    unsigned char *saved_bg;
    int row, sel_row = 1, sel_col = 0;
    int frame = 0, result = -1;
    int prev_method;
    int native_res;

    if (max_len > 48)
        max_len = 48;
    strncpy(buf, text, 49);
    buf[49] = 0;

    /* Try platform native OSK first (e.g. Switch swkbd, Vita ImeDialog). */
    native_res = platform_prompt_text(title, buf, max_len, allowed);
    if (native_res >= 0) {
        if (native_res == 1) {
            int i, out_len = 0;
            char filtered[50];
            filtered[0] = 0;
            for (i = 0; buf[i] && out_len < max_len; ++i) {
                char ch = buf[i];
                char upper = (ch >= 'a' && ch <= 'z') ? (char)(ch - 32) : ch;
                if (osk_char_allowed(upper, allowed)) {
                    char stored = (upper >= 'A' && upper <= 'Z') ? (char)(upper + 32) : upper;
                    if (osk_measure_big_width(filtered) +
                        (unsigned char)help_font_widths[(unsigned char)stored - 30] <= max_pixel_width) {
                        filtered[out_len++] = stored;
                        filtered[out_len] = 0;
                    }
                }
            }
            strcpy(text, filtered);
            return 1;
        }
        return 0;
    }

    /* Save covered menu_screen_buffer rectangle. */
    saved_bg = (unsigned char *)malloc((size_t)(OSK_BOX_W * OSK_BOX_H));
    if (!saved_bg)
        return 0;
    for (row = 0; row < OSK_BOX_H; ++row) {
        memcpy(saved_bg + row * OSK_BOX_W,
               menu_screen_buffer + (OSK_BOX_Y + row) * 640 + OSK_BOX_X,
               (size_t)OSK_BOX_W);
    }

    /* Flush stale input before entering OSK modal. */
    read_key();
    platform_input_clear_buttons();
    prev_method = (int)platform_input_get_last_method();
    osk_render(title, buf, max_len, allowed, sel_row, sel_col, 1);

    while (result < 0 && !platform_should_quit()) {
        int dirty = 0;
        int prev_blink = ((frame / 16) & 1);
        unsigned char key;

        update_menu_frame();
        ++frame;
        if (((frame / 16) & 1) != prev_blink)
            dirty = 1;

        if ((int)platform_input_get_last_method() != prev_method) {
            prev_method = (int)platform_input_get_last_method();
            dirty = 1;
        }

        /* Gamepad-specific shortcuts */
        if (platform_input_consume_button(PLATFORM_BTN_Y)) {
            osk_append_char(buf, max_len, max_pixel_width, allowed, ' ');
            dirty = 1;
        }
        if (platform_input_consume_button(PLATFORM_BTN_START)) {
            if (buf[0]) {
                play_sound_effect(1, 28, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
                result = 1;
            }
        }
        if (platform_input_consume_button(PLATFORM_BTN_BACK)) {
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[23], MIXER_PAN_CENTER);
            result = 0;
        }

        if (result >= 0)
            break;

        key = read_key();
        switch (key) {
        case KEY_UP:
        case KEY_KP_UP:
            if (sel_row > 0) {
                if (sel_row == OSK_CHAR_ROWS)
                    sel_col = (sel_col * OSK_COLS) / OSK_ACT_COUNT;
                --sel_row;
            } else {
                sel_row = OSK_TOTAL_ROWS - 1;
                sel_col = (sel_col * OSK_ACT_COUNT) / OSK_COLS;
            }
            play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
            dirty = 1;
            break;
        case KEY_DOWN:
        case KEY_KP_DOWN:
            if (sel_row < OSK_TOTAL_ROWS - 1) {
                ++sel_row;
                if (sel_row == OSK_CHAR_ROWS)
                    sel_col = (sel_col * OSK_ACT_COUNT) / OSK_COLS;
            } else {
                sel_row = 0;
                sel_col = (sel_col * OSK_COLS) / OSK_ACT_COUNT;
            }
            play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
            dirty = 1;
            break;
        case KEY_LEFT:
        case KEY_KP_LEFT:
            {
                int cols = (sel_row == OSK_CHAR_ROWS) ? OSK_ACT_COUNT : OSK_COLS;
                sel_col = (sel_col + cols - 1) % cols;
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                dirty = 1;
            }
            break;
        case KEY_RIGHT:
        case KEY_KP_RIGHT:
            {
                int cols = (sel_row == OSK_CHAR_ROWS) ? OSK_ACT_COUNT : OSK_COLS;
                sel_col = (sel_col + 1) % cols;
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                dirty = 1;
            }
            break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
            if (sel_row < OSK_CHAR_ROWS) {
                osk_append_char(buf, max_len, max_pixel_width, allowed,
                                osk_grid[sel_row][sel_col]);
                dirty = 1;
            } else {
                switch (sel_col) {
                case OSK_ACT_SPACE:
                    osk_append_char(buf, max_len, max_pixel_width, allowed, ' ');
                    dirty = 1;
                    break;
                case OSK_ACT_DEL:
                    osk_backspace(buf);
                    dirty = 1;
                    break;
                case OSK_ACT_OK:
                    if (buf[0]) {
                        play_sound_effect(1, 28, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
                        result = 1;
                    }
                    break;
                case OSK_ACT_CANCEL:
                    play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[23], MIXER_PAN_CENTER);
                    result = 0;
                    break;
                }
            }
            break;
        case KEY_BACKSPACE:
            osk_backspace(buf);
            dirty = 1;
            break;
        case KEY_ESC:
            /* On gamepad, B maps to KEY_ESC in read_key(): treat as backspace when
             * using gamepad, and Esc on physical keyboard cancels immediately. */
            if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
                osk_backspace(buf);
                dirty = 1;
            } else {
                play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[23], MIXER_PAN_CENTER);
                result = 0;
            }
            break;
        default:
            /* Allow direct physical keyboard typing even while OSK is open. */
            if (key != 0 && text_entry_scancode_map[key] != 0) {
                osk_append_char(buf, max_len, max_pixel_width, allowed,
                                (char)text_entry_scancode_map[key]);
                dirty = 1;
            }
            break;
        }

        if (dirty && result < 0) {
            osk_render(title, buf, max_len, allowed, sel_row, sel_col, ((frame / 16) & 1));
        }
    }

    /* Restore covered menu_screen_buffer rectangle. */
    for (row = 0; row < OSK_BOX_H; ++row) {
        memcpy(menu_screen_buffer + (OSK_BOX_Y + row) * 640 + OSK_BOX_X,
               saved_bg + row * OSK_BOX_W,
               (size_t)OSK_BOX_W);
    }
    free(saved_bg);
    present_menu_rectangle(OSK_BOX_Y * 640 + OSK_BOX_X,
                           menu_screen_buffer + OSK_BOX_Y * 640 + OSK_BOX_X,
                           OSK_BOX_W, OSK_BOX_H);
    read_key();
    platform_input_clear_buttons();

    if (result == 1) {
        strcpy(text, buf);
        return 1;
    }
    return 0;
}
