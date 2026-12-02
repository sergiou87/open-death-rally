#include <string.h>
#include "platform/platform.h"
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "controls.h"
#include "glyphs.h"
#include "osk.h"
#include "profile.h"
#include "popup.h"
#include "missions.h"
#include "loans.h"
#include <stdlib.h>
#include "palette.h"
#include "splitscreen.h"

void restore_menu_panel(int x, int y, int width, int height)
{
    int row;
    for (row = 0; row < height; ++row)
        memcpy(menu_screen_buffer + (y + row - 4) * 640 + x + 2,
               menu_background + (y + row - 4) * 640 + x + 2, width - 6);
    copy_menu_frame_pixels(menu_screen_buffer + (y + 1) * 640,
                           chat_line_graphic, 640, 10);
    copy_menu_frame_pixels(menu_screen_buffer + (y + height - 9) * 640,
                           chat_line_graphic, 640, 10);
}

void draw_menu_section(int menu, int mode)
{
    int x, y, width, height;
    int item;
    unsigned char *destination;
    int marker_position;
    int text_position;

    x = menu_layouts[menu].x;
    y = menu_layouts[menu].y;
    width = menu_layouts[menu].width;
    height = menu_layouts[menu].height;
    draw_menu_box(x, y, width, height, mode);
    text_position = 5 * 640 + 32;
    marker_position = 11 * 640 + 9;
    for (item = 0; item < menu_layouts[menu].item_count; ++item) {
        if (menu_layouts[menu].selection == item) {
            if (mode > 0) {
                destination = menu_screen_buffer + menu_layouts[menu].y * 640 + menu_layouts[menu].x + marker_position;
                copy_menu_frame_pixels(destination, menu_cursor_graphic + menu_cursor_frame * 400, 20, 20);
                draw_bitmap_text(big_font_white, help_font_widths, menu_labels[menu][item],
                                 menu_layouts[menu].y * 640 + menu_layouts[menu].x + text_position);
            } else {
                draw_bitmap_text(big_font_gray, help_font_widths, menu_labels[menu][item],
                                 menu_layouts[menu].y * 640 + menu_layouts[menu].x + text_position);
            }
        } else if (menu_item_enabled[menu][item] == 1) {
            if (mode == 1)
                draw_bitmap_text(big_font_yellow, help_font_widths, menu_labels[menu][item],
                                 menu_layouts[menu].y * 640 + menu_layouts[menu].x + text_position);
            if (mode == 0)
                draw_bitmap_text(big_font_gray, help_font_widths, menu_labels[menu][item],
                                 menu_layouts[menu].y * 640 + menu_layouts[menu].x + text_position);
        } else {
            draw_bitmap_text(big_font_gray, help_font_widths, menu_labels[menu][item],
                             menu_layouts[menu].y * 640 + menu_layouts[menu].x + text_position);
        }
        text_position += menu_layouts[menu].row_height * 640;
        marker_position += menu_layouts[menu].row_height * 640;
    }
}

void present_menu_rectangle(int offset, const unsigned char *pixels, int width, int height)
{
    int row;
    int start_offset = offset;
    for (row = 0; row < height; ++row) {
        if (offset >= 0 && offset + width <= 640 * 480) {
            memcpy(VGA_FRAMEBUFFER + offset, pixels, (size_t)width);
        }
        offset += 640;
        pixels += 640;
    }
    if (width > 0 && height > 0) {
        int x = start_offset % 640;
        int y = start_offset / 640;
        if (start_offset < 0 || x + width > 640) {
            platform_video_mark_dirty_rect(0, y < 0 ? 0 : y, 640, height + 1);
        } else {
            platform_video_mark_dirty_rect(x, y, width, height);
        }
    }
    platform_pump_events();
}

void draw_menu_selection_marker(int menu)
{
    int relative = menu_layouts[menu].row_height * 640 * menu_layouts[menu].selection + 11 * 640 + 9;
    int row;
    unsigned char *source, *destination;
    for (row = 0; row < 20; ++row)
        memset(menu_screen_buffer + (relative + (menu_layouts[menu].y + row) * 640) +
               menu_layouts[menu].x, 196, 20);
    destination = menu_screen_buffer + menu_layouts[menu].y * 640 + menu_layouts[menu].x + relative;
    source = menu_cursor_graphic + menu_cursor_frame * 400;
    copy_menu_frame_pixels(destination, source, 20, 20);
    present_menu_rectangle(menu_layouts[menu].y * 640 + menu_layouts[menu].x + relative,
                            menu_screen_buffer + menu_layouts[menu].y * 640 +
                            menu_layouts[menu].x + relative, 20, 20);
    if (++menu_cursor_frame > 49)
        menu_cursor_frame = 0;
}

void draw_confirmation_marker(int x, int y)
{
    int offset = x + y * 640;
    int row;
    unsigned char *source, *destination;
    for (row = 0; row < 20; ++row) {
        memset(menu_screen_buffer + offset + row * 640, 196, 20);
    }
    destination = menu_screen_buffer + offset;
    source = menu_cursor_graphic + menu_cursor_frame * 400;
    copy_menu_frame_pixels(destination, source, 20, 20);
    present_menu_rectangle(offset, menu_screen_buffer + offset, 20, 20);
    if (++menu_cursor_frame > 49)
        menu_cursor_frame = 0;
}

void clear_menu_square(int x, int y)
{
    int offset = x + y * 640;
    int row;
    for (row = 0; row < 20; ++row) {
        memset(menu_screen_buffer + offset + row * 640, 196, 20);
    }
    present_menu_buffer();
}

void menu_select_last(int menu)
{
    int old_y, new_y, height, width, x, row, row_offset;
    unsigned char *destination, *source;
    int oy, t1;
    x = menu_layouts[menu].x;
    old_y = oy = menu_layouts[menu].y + 6 + menu_layouts[menu].row_height * menu_layouts[menu].selection;
    width = menu_layouts[menu].width - 10;
    height = 32;
    for (row = 0; row < height - 10; ++row) {
        memset(menu_screen_buffer + (4 + row + oy) * 640 + x + 9, 196, width - 10);
    }
    t1 = menu_layouts[menu].row_height * 640 * menu_layouts[menu].selection + 5 * 640 + 32;
    draw_bitmap_text(big_font_yellow, help_font_widths,
                     menu_labels[menu][menu_layouts[menu].selection],
                     menu_layouts[menu].y * 640 + menu_layouts[menu].x + t1);
    t1 = menu_layouts[menu].item_count - 1;
    oy = menu_layouts[menu].row_height;
    oy = oy * t1;
    menu_layouts[menu].selection = t1;
    new_y = menu_layouts[menu].y + 6 + oy;
    for (row = 0; row < height - 10; ++row) {
        memset(menu_screen_buffer + (4 + row + new_y) * 640 + x + 9, 196, width - 10);
    }
    row_offset = menu_layouts[menu].row_height * 640 * menu_layouts[menu].selection;
    draw_bitmap_text(big_font_white, help_font_widths,
                     menu_labels[menu][menu_layouts[menu].selection],
                     (row_offset + 5 * 640 + 32) + (menu_layouts[menu].y * 640 + menu_layouts[menu].x));
    row_offset += 11 * 640 + 9;
    destination = menu_screen_buffer + menu_layouts[menu].y * 640 + menu_layouts[menu].x + row_offset;
    source = menu_cursor_graphic + menu_cursor_frame * 400;
    copy_menu_frame_pixels(destination, source, 20, 20);
    present_menu_rectangle(old_y * 640 + 2 + x + 5, menu_screen_buffer + (old_y * 640 + 2) + x + 5, width, height);
    present_menu_rectangle(new_y * 640 + 2 + x + 5, menu_screen_buffer + (new_y * 640 + 2) + x + 5, width, height);
}

void menu_move_up(int menu)
{
    int width;
    int new_y;
    int height;
    int old_y;
    int x;
    int row;
    int row_offset;
    unsigned char *destination;
    unsigned char *source;
    int oy;
    int t1;
    int x2;
    x = menu_layouts[menu].x;
    old_y = oy = menu_layouts[menu].y + 6 + menu_layouts[menu].row_height * menu_layouts[menu].selection;
    width = menu_layouts[menu].width - 10;
    height = 32;
    for (row = 0; row < height - 10; ++row) {
        memset(menu_screen_buffer + (4 + row + oy) * 640 + x + 9, 196, width - 10);
    }
    oy = menu_layouts[menu].row_height * 640 * menu_layouts[menu].selection;
    x2 = menu * 28;
    t1 = oy + 5 * 640 + 32;
    draw_bitmap_text(big_font_yellow, help_font_widths,
                     menu_labels[menu][menu_layouts[menu].selection],
                     *(int *)((char *)&menu_layouts[0].y + x2) * 640 + menu_layouts[menu].x + t1);
    do {
        if (menu_layouts[menu].selection > 0)
            --menu_layouts[menu].selection;
        else
            menu_layouts[menu].selection = menu_layouts[menu].item_count - 1;
    } while (!menu_item_enabled[menu][menu_layouts[menu].selection]);
    new_y = menu_layouts[menu].y + 6 + menu_layouts[menu].row_height * menu_layouts[menu].selection;
    for (row = 0; row < height - 10; ++row) {
        memset(menu_screen_buffer + (4 + row + new_y) * 640 + x + 9, 196, width - 10);
    }
    row_offset = menu_layouts[menu].row_height * 640 * menu_layouts[menu].selection;
    x2 = (menu_layouts[menu].x + menu_layouts[menu].y * 640) + (row_offset + 5 * 640 + 32);
    draw_bitmap_text(big_font_white, help_font_widths,
                     menu_labels[menu][menu_layouts[menu].selection],
                     x2);
    row_offset += 11 * 640 + 9;
    destination = menu_screen_buffer + menu_layouts[menu].y * 640 + menu_layouts[menu].x + row_offset;
    source = menu_cursor_graphic + menu_cursor_frame * 400;
    copy_menu_frame_pixels(destination, source, 20, 20);
    present_menu_rectangle(old_y * 640 + 2 + x + 5, menu_screen_buffer + (old_y * 640 + 2) + x + 5, width, height);
    present_menu_rectangle(new_y * 640 + 2 + x + 5, menu_screen_buffer + (new_y * 640 + 2) + x + 5, width, height);
}

void menu_move_down(int menu)
{
    int width;
    int new_y;
    int height;
    int old_y;
    int x;
    int row;
    int row_offset;
    unsigned char *destination;
    unsigned char *source;
    int oy;
    int t1;
    int x2;
    x = menu_layouts[menu].x;
    old_y = oy = menu_layouts[menu].y + 5 + menu_layouts[menu].row_height * menu_layouts[menu].selection;
    width = menu_layouts[menu].width - 10;
    height = 32;
    for (row = 0; row < height - 10; ++row) {
        memset(menu_screen_buffer + (4 + row + oy) * 640 + x + 9, 196, width - 10);
    }
    oy = menu_layouts[menu].row_height * 640 * menu_layouts[menu].selection;
    x2 = menu * 28;
    t1 = oy + 5 * 640 + 32;
    draw_bitmap_text(big_font_yellow, help_font_widths,
                     menu_labels[menu][menu_layouts[menu].selection],
                     *(int *)((char *)&menu_layouts[0].y + x2) * 640 + menu_layouts[menu].x + t1);
    do {
        if (menu_layouts[menu].selection < menu_layouts[menu].item_count - 1)
            ++menu_layouts[menu].selection;
        else
            menu_layouts[menu].selection = 0;
    } while (!menu_item_enabled[menu][menu_layouts[menu].selection]);
    new_y = menu_layouts[menu].y + 5 + menu_layouts[menu].row_height * menu_layouts[menu].selection;
    for (row = 0; row < height - 10; ++row) {
        memset(menu_screen_buffer + (4 + row + new_y) * 640 + x + 9, 196, width - 10);
    }
    row_offset = menu_layouts[menu].row_height * 640 * menu_layouts[menu].selection;
    x2 = (menu_layouts[menu].x + menu_layouts[menu].y * 640) + (row_offset + 5 * 640 + 32);
    draw_bitmap_text(big_font_white, help_font_widths,
                     menu_labels[menu][menu_layouts[menu].selection],
                     x2);
    row_offset += 11 * 640 + 9;
    destination = menu_screen_buffer + menu_layouts[menu].y * 640 + menu_layouts[menu].x + row_offset;
    source = menu_cursor_graphic + menu_cursor_frame * 400;
    copy_menu_frame_pixels(destination, source, 20, 20);
    present_menu_rectangle(old_y * 640 + 2 + x + 5, menu_screen_buffer + (old_y * 640 + 2) + x + 5, width, height);
    present_menu_rectangle(new_y * 640 + 2 + x + 5, menu_screen_buffer + (new_y * 640 + 2) + x + 5, width, height);
}

int select_menu_item(int menu)
{
    int result = -2;
    int idle = 0;
    int key;
    int prev_input_method = (int)platform_input_get_last_method();
    int prev_gamepad_type = (int)platform_input_get_gamepad_type();

    draw_lower_menu_items();
    present_lower_banks();

    while (result == -2) {
        if (menu_cancel_requested)
            break;
        update_menu_frame();
        update_menu_frame();
        draw_menu_selection_marker(menu);
        key = read_key();
        if ((int)platform_input_get_last_method() != prev_input_method ||
            (int)platform_input_get_gamepad_type() != prev_gamepad_type) {
            prev_input_method = (int)platform_input_get_last_method();
            prev_gamepad_type = (int)platform_input_get_gamepad_type();
            draw_lower_menu_items();
            present_lower_banks();
        }
        if (menu == 0) {
            if (!key)
                ++idle;
            else
                idle = 0;
            if (idle > 1800) {
                show_menu_preview();
                idle = 0;
            }
        }
        switch (key) {
        /* Retains the original Watcom signed switch tree. */
        case -1:
            break;
        case KEY_ESC:
            if (menu == 0) {
                if (menu_layouts[menu].selection != menu_layouts[menu].item_count - 1) {
                    menu_select_last(menu);
                    play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                }
            } else {
                result = -1;
                play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[23], MIXER_PAN_CENTER);
            }
            break;
        case KEY_ENTER:
        case KEY_SPACE:
        case KEY_KP_ENTER:
            result = menu_layouts[menu].selection;
            play_sound_effect(1, 28, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        case KEY_F1:
            if (multiplayer_enabled)
                show_menu_chat();
            break;
        case KEY_KP_UP:
        case KEY_UP:
            menu_move_up(menu);
            play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
            break;
        case KEY_KP_DOWN:
        case KEY_DOWN:
            menu_move_down(menu);
            play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
            break;
        }
    }
    if (menu_cancel_requested)
        result = -1;
    return result;
}

unsigned char confirm_menu_action(int x, int y, int mode, int *accepted)
{
    int selection = *accepted;
    int result = 0;
    int offset = y * 640 + x + 7;
    int row, no_offset, yes_offset, region_offset;
    unsigned char key;
    unsigned char *source, *destination;

    if (selection == 1) {
        draw_bitmap_text(big_font_white, help_font_widths, "yes", offset - 4457);
        draw_bitmap_text(big_font_yellow, help_font_widths, "no", offset - 4287);
    } else {
        draw_bitmap_text(big_font_yellow, help_font_widths, "yes", offset - 4457);
        draw_bitmap_text(big_font_white, help_font_widths, "no", offset - 4287);
    }
    present_menu_buffer();
    while (result >= 0) {
        update_menu_frame();
        update_menu_frame();
        if (split_screen_active) {
            int disc = split_screen_check_controller_disconnect_menu(current_profile);
            if (disc == 2 || split_screen_shop_turn_done) {
                selection = 0;
                result = -2;
                break;
            }
        }
        for (row = 0; row < 20; ++row)
            memset(menu_screen_buffer + offset + (1 - selection) * 170 + row * 640, 196, 20);
        destination = menu_screen_buffer + offset + (1 - selection) * 170;
        source = menu_cursor_graphic + menu_cursor_frame * 400;
        copy_menu_frame_pixels(destination, source, 20, 20);
        present_menu_rectangle(offset - 5, menu_screen_buffer + offset - 5, 240, 28);
        if (++menu_cursor_frame > 49)
            menu_cursor_frame = 0;
        key = read_key();
        if (key == KEY_Y)
            key = KEY_LEFT;
        if (key == KEY_N)
            key = KEY_RIGHT;
        switch (key) {
        case KEY_F1:
            if (multiplayer_enabled && !split_screen_active)
                show_menu_chat();
            break;
        case KEY_KP_LEFT:
        case KEY_LEFT:
            if (selection == 0)
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
            selection = 1;
            for (row = 0; row < 25; ++row)
                memset(menu_screen_buffer + offset - 5 + row * 640, 196, 240);
            draw_bitmap_text(big_font_white, help_font_widths, "yes", (yes_offset = offset - 4457));
            draw_bitmap_text(big_font_yellow, help_font_widths, "no", (no_offset = offset - 4287));
            break;
        case KEY_KP_RIGHT:
        case KEY_RIGHT:
            if (selection == 1)
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
            selection = 0;
            for (row = 0; row < 25; ++row)
                memset(menu_screen_buffer + offset - 5 + row * 640, 196, 240);
            draw_bitmap_text(big_font_yellow, help_font_widths, "yes", (yes_offset = offset - 4457));
            draw_bitmap_text(big_font_white, help_font_widths, "no", (no_offset = offset - 4287));
            break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
            result = -1;
            break;
        case KEY_ESC:
            if (mode) {
                selection = 0;
                result = -2;
            }
            break;
        }
    }
    play_sound_effect(1, 28, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
    *accepted = selection;
    return result != -2;
}

/* Original callers pass the penalty even though this helper ignores it. */
int advance_profile_counter(int penalty)
{
    if (player_profiles[current_profile].engine_level > 0) {
        --player_profiles[current_profile].engine_level;
        return 0;
    }
    player_profiles[current_profile].money /= 2;
    return 0;
}

char help_lines_1[10][80] = {
    "",
    "",
    "[You were lapped, you loser!",
    "",
    "The pain, the humiliation! Your stunt",
    "made me the laughing stock of the",
    "races. What were you trying to do,",
    "mimic slow-motion? No one is going",
    "to take me seriously after this.",
    "[No money or points awarded."
};
void draw_lapped_notice(void)
{
    draw_menu_box(33, 131, 482, 230, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_sponsor_portrait, 104, 128);
    draw_menu_text(help_lines_1[0], (136 + 0 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[1], (136 + 1 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[2], (136 + 2 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[3], (136 + 3 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[4], (136 + 4 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[5], (136 + 5 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[6], (136 + 6 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[7], (136 + 7 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[8], (136 + 8 * 16) * 640 + 161);
    draw_menu_text(help_lines_1[9], (136 + 9 * 16) * 640 + 161);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", 316 * 640 + 192);
}

void show_winning_streak_bonus(void)
{
    int x = 33, y = 131, model = 0;

    draw_menu_box(x, y, 482, 230, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_sponsor_portrait, 104, 128);
    if (player_profiles[current_profile].car_model == 5) {
        player_profiles[current_profile].money += 5000;
        model = 5;
    }
    if (player_profiles[current_profile].car_model == 4) {
        player_profiles[current_profile].money += 4000;
        model = 4;
    }
    if (player_profiles[current_profile].car_model == 3) {
        player_profiles[current_profile].money += 3000;
        model = 3;
    }
    if (player_profiles[current_profile].car_model == 2) {
        player_profiles[current_profile].money += 2000;
        model = 2;
    }
    if (player_profiles[current_profile].car_model == 1) {
        player_profiles[current_profile].money += 1000;
        model = 1;
    }
    if (player_profiles[current_profile].car_model == 0) {
        player_profiles[current_profile].money += 600;
        model = 0;
    }
    draw_menu_text(winning_streak_bonus_lines[model][0], (y + 5) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][1], (y + 21) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][2], (y + 37) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][3], (y + 53) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][4], (y + 69) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][5], (y + 85) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][6], (y + 101) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][7], (y + 117) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][8], (y + 133) * 640 + x + 128);
    draw_menu_text(winning_streak_bonus_lines[model][9], (y + 149) * 640 + x + 128);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 185) * 640 + 192);
}

void show_clean_race_bonus(void)
{
    int x = 33, y = 131, model = 0;

    draw_menu_box(x, y, 482, 230, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_sabotage_portrait, 104, 128);
    if (player_profiles[current_profile].car_model == 5) {
        player_profiles[current_profile].money += 6000;
        model = 5;
    }
    if (player_profiles[current_profile].car_model == 4) {
        player_profiles[current_profile].money += 4500;
        model = 4;
    }
    if (player_profiles[current_profile].car_model == 3) {
        player_profiles[current_profile].money += 3000;
        model = 3;
    }
    if (player_profiles[current_profile].car_model == 2) {
        player_profiles[current_profile].money += 1500;
        model = 2;
    }
    if (player_profiles[current_profile].car_model == 1) {
        player_profiles[current_profile].money += 750;
        model = 1;
    }
    if (player_profiles[current_profile].car_model == 0) {
        player_profiles[current_profile].money += 350;
        model = 0;
    }
    draw_menu_text(clean_race_bonus_lines[model][0], (y + 5) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][1], (y + 21) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][2], (y + 37) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][3], (y + 53) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][4], (y + 69) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][5], (y + 85) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][6], (y + 101) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][7], (y + 117) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][8], (y + 133) * 640 + x + 128);
    draw_menu_text(clean_race_bonus_lines[model][9], (y + 149) * 640 + x + 128);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 185) * 640 + 192);
}

void show_elimination_bonus(void)
{
    int x = 33, y = 131, model = 0;

    draw_menu_box(x, y, 482, 230, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_reaper_portrait, 104, 128);
    if (player_profiles[current_profile].car_model == 5) {
        player_profiles[current_profile].money += 5000;
        model = 5;
    }
    if (player_profiles[current_profile].car_model == 4) {
        player_profiles[current_profile].money += 4000;
        model = 4;
    }
    if (player_profiles[current_profile].car_model == 3) {
        player_profiles[current_profile].money += 3000;
        model = 3;
    }
    if (player_profiles[current_profile].car_model == 2) {
        player_profiles[current_profile].money += 2000;
        model = 2;
    }
    if (player_profiles[current_profile].car_model == 1) {
        player_profiles[current_profile].money += 1000;
        model = 1;
    }
    if (player_profiles[current_profile].car_model == 0) {
        player_profiles[current_profile].money += 600;
        model = 0;
    }
    draw_menu_text(elimination_bonus_lines[model][0], (y + 5) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][1], (y + 21) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][2], (y + 37) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][3], (y + 53) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][4], (y + 69) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][5], (y + 85) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][6], (y + 101) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][7], (y + 117) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][8], (y + 133) * 640 + x + 128);
    draw_menu_text(elimination_bonus_lines[model][9], (y + 149) * 640 + x + 128);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 185) * 640 + 192);
}

int show_steroid_mission_result(void)
{
    char text[50], amount[10];
    int x = 33, y = 131, result = 0, penalty;

    draw_menu_box(x, y, 482, 230, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_dealer_portrait, 104, 128);
    if (steroid_mission_result > 0) {
        if (steroid_mission_result == 1) {
            strcpy(amount, "12000");
            player_profiles[current_profile].money += 12000;
        }
        if (steroid_mission_result == 2) {
            strcpy(amount, "8000");
            player_profiles[current_profile].money += 8000;
        }
        if (steroid_mission_result == 3) {
            strcpy(amount, "6000");
            player_profiles[current_profile].money += 6000;
        }
        if (steroid_mission_result == 4) {
            strcpy(amount, "4000");
            player_profiles[current_profile].money += 4000;
        }
        if (steroid_mission_result == 5) {
            strcpy(amount, "2000");
            player_profiles[current_profile].money += 2000;
        }
        if (steroid_mission_result == 6) {
            strcpy(amount, "1000");
            player_profiles[current_profile].money += 1000;
        }
        draw_menu_text(mission_result_lines[0][0], (y + 37) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][1], (y + 53) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][2], (y + 69) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][3], (y + 85) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][4], (y + 101) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][5], (y + 117) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][6], (y + 133) * 640 + x + 128);
        strcpy(text, mission_result_lines[0][7]);
        strcat(text, amount);
        strcat(text, ", to you.");
        draw_menu_text(text, (y + 149) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][8], (y + 165) * 640 + x + 128);
        draw_menu_text(mission_result_lines[0][9], (y + 181) * 640 + x + 128);
    } else {
        /* Retain the original penalty/caption ordering. */
        if (steroid_mission_result == -1) {
            strcpy(amount, "6000");
            penalty = 6000;
        }
        if (steroid_mission_result == -2) {
            penalty = 4000;
            strcpy(amount, "4000");
        }
        if (steroid_mission_result == -3) {
            penalty = 3000;
            strcpy(amount, "3000");
        }
        if (steroid_mission_result == -4) {
            strcpy(amount, "2000");
            penalty = 2000;
        }
        if (steroid_mission_result == -5) {
            penalty = 1000;
            strcpy(amount, "1000");
        }
        if (steroid_mission_result == -6) {
            strcpy(amount, "500");
            penalty = 500;
        }
        draw_menu_text(mission_result_lines[1][0], (y + 37) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][1], (y + 53) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][2], (y + 69) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][3], (y + 85) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][4], (y + 101) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][5], (y + 117) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][6], (y + 133) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][7], (y + 149) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][8], (y + 165) * 640 + x + 128);
        draw_menu_text(mission_result_lines[1][9], (y + 181) * 640 + x + 128);
        if (player_profiles[current_profile].money >= penalty)
            player_profiles[current_profile].money -= penalty;
        else
            result = advance_profile_counter(penalty);
    }
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 185) * 640 + 192);
    return result;
}

int show_hit_mission_result(void)
{
    char text[50], amount[10];
    int x = 33, y = 131, result = 0, penalty;

    draw_menu_box(x, y, 482, 230, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_sabotage_portrait, 104, 128);
    if (hit_mission_result > 0) {
        if (hit_mission_result == 1) {
            strcpy(amount, "6000");
            player_profiles[current_profile].money += 6000;
        }
        if (hit_mission_result == 2) {
            strcpy(amount, "4000");
            player_profiles[current_profile].money += 4000;
        }
        if (hit_mission_result == 3) {
            strcpy(amount, "3000");
            player_profiles[current_profile].money += 3000;
        }
        if (hit_mission_result == 4) {
            strcpy(amount, "2000");
            player_profiles[current_profile].money += 2000;
        }
        if (hit_mission_result == 5) {
            strcpy(amount, "1000");
            player_profiles[current_profile].money += 1000;
        }
        if (hit_mission_result == 6) {
            strcpy(amount, "500");
            player_profiles[current_profile].money += 500;
        }
        draw_menu_text(mission_result_lines[2][0], (y + 37) * 640 + x + 128);
        draw_menu_text(mission_result_lines[2][1], (y + 53) * 640 + x + 128);
        draw_menu_text(mission_result_lines[2][2], (y + 69) * 640 + x + 128);
        draw_menu_text(mission_result_lines[2][3], (y + 85) * 640 + x + 128);
        draw_menu_text(mission_result_lines[2][4], (y + 101) * 640 + x + 128);
        draw_menu_text(mission_result_lines[2][5], (y + 117) * 640 + x + 128);
        strcpy(text, mission_result_lines[2][6]);
        strcat(text, hit_target_name);
        strcat(text, " is in a car-");
        draw_menu_text(text, (y + 133) * 640 + x + 128);
        strcpy(text, mission_result_lines[2][7]);
        strcat(text, amount);
        strcat(text, ", your money.");
        draw_menu_text(text, (y + 149) * 640 + x + 128);
        draw_menu_text(mission_result_lines[2][8], (y + 165) * 640 + x + 128);
        draw_menu_text(mission_result_lines[2][9], (y + 181) * 640 + x + 128);
    } else {
        /* Retain the original penalty/caption ordering. */
        if (hit_mission_result == -1) {
            strcpy(amount, "3000");
            penalty = 3000;
        }
        if (hit_mission_result == -2) {
            penalty = 2000;
            strcpy(amount, "2000");
        }
        if (hit_mission_result == -3) {
            penalty = 1000;
            strcpy(amount, "1000");
        }
        if (hit_mission_result == -4) {
            strcpy(amount, "750");
            penalty = 750;
        }
        if (hit_mission_result == -5) {
            strcpy(amount, "500");
            penalty = 500;
        }
        if (hit_mission_result == -6) {
            strcpy(amount, "250");
            penalty = 250;
        }
        draw_menu_text(mission_result_lines[3][0], (y + 37) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][1], (y + 53) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][2], (y + 69) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][3], (y + 85) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][4], (y + 101) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][5], (y + 117) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][6], (y + 133) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][7], (y + 149) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][8], (y + 165) * 640 + x + 128);
        draw_menu_text(mission_result_lines[3][9], (y + 181) * 640 + x + 128);
        if (player_profiles[current_profile].money >= penalty)
            player_profiles[current_profile].money -= penalty;
        else
            result = advance_profile_counter(penalty);
    }
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 185) * 640 + 192);
    return result;
}

static char help_lines_0[10][80] = {
    "",
    "[Welcome to The Shop",
    "",
    "Zillions more miles to go. That junk of yours",
    "is no juggernaut, she won't take you all",
    "the way. [You need to gear up{, to upgrade,",
    "make headlong headway, strive to stride,",
    "stride to strive, evolve, improve, better,",
    "best. [Buy & be one shining perfection.{",
    ""
};
void show_shop_help(void)
{
    draw_menu_box(45, 131, 458, 230, 1);
    draw_menu_text(help_lines_0[0], (141 + 0 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[1], (141 + 1 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[2], (141 + 2 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[3], (141 + 3 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[4], (141 + 4 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[5], (141 + 5 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[6], (141 + 6 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[7], (141 + 7 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[8], (141 + 8 * 16) * 640 + 60);
    draw_menu_text(help_lines_0[9], (141 + 9 * 16) * 640 + 60);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", 316 * 640 + 192);
}

void draw_bankruptcy_notice(void)
{
    int top = 131;
    draw_menu_box(33, top, 482, 230, 1);
    if (!multiplayer_enabled) {
        draw_menu_text(bankruptcy_lines[0], (141 + 0 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[1], (141 + 1 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[2], (141 + 2 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[3], (141 + 3 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[4], (141 + 4 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[5], (141 + 5 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[6], (141 + 6 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[7], (141 + 7 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[8], (141 + 8 * 16) * 640 + 60);
        draw_menu_text(bankruptcy_lines[9], (141 + 9 * 16) * 640 + 60);
    } else {
        copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_sabotage_portrait, 104, 128);
        draw_menu_text(multiplayer_bankruptcy_lines[0], (136 + 0 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[1], (136 + 1 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[2], (136 + 2 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[3], (136 + 3 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[4], (136 + 4 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[5], (136 + 5 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[6], (136 + 6 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[7], (136 + 7 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[8], (136 + 8 * 16) * 640 + 161);
        draw_menu_text(multiplayer_bankruptcy_lines[9], (136 + 9 * 16) * 640 + 161);
    }
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (top + 185) * 640 + 192);
    race_cheat_override = 0;
    keyboard_state[KEY_ENTER] = 0;
}

char help_lines_2[10][80] = {
    "",
    "",
    "[Too slow, no dough!",
    "",
    "Death Rally is for winners. You",
    "totally lost this race. [All the",
    "[bonus $$ you collected on the way",
    "[are null and void.{ You get nothing,",
    "get it? Zero, none, naught, nix,",
    "nada, zilch. Next time, be better."
};
void show_no_race_bonus(void)
{
    draw_menu_box(33, 131, 497, 230, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 168 * 640 + 45, event_sponsor_portrait, 104, 128);
    draw_menu_text(help_lines_2[0], (136 + 0 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[1], (136 + 1 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[2], (136 + 2 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[3], (136 + 3 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[4], (136 + 4 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[5], (136 + 5 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[6], (136 + 6 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[7], (136 + 7 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[8], (136 + 8 * 16) * 640 + 161);
    draw_menu_text(help_lines_2[9], (136 + 9 * 16) * 640 + 161);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", 316 * 640 + 192);
    keyboard_state[KEY_ENTER] = 0;
    present_menu_buffer();
    wait_for_confirmation();
}

int show_loan_collection(void)
{
    int x;
    int y;
    int unable;
    int penalty;
    int result;
    unsigned char *destination;
    x = 33;
    y = 131;
    result = 0;
    unable = 0;
    if (player_profiles[current_profile].loan_tier == 0 && player_profiles[current_profile].money < 18000)
        unable = 1;
    if (player_profiles[current_profile].loan_tier == 1 && player_profiles[current_profile].money < 13500)
        unable = 1;
    if (player_profiles[current_profile].loan_tier == 2 && player_profiles[current_profile].money < 9000)
        unable = 1;
    if (player_profiles[current_profile].loan_tier == 3 && player_profiles[current_profile].money < 4500)
        unable = 1;
    if (player_profiles[current_profile].loan_tier == 4 && player_profiles[current_profile].money < 2250)
        unable = 1;
    draw_menu_box(x, y, 482, 230, 1);
    destination = menu_screen_buffer + (y + 53) * 640 + x + 12;
    copy_menu_frame_words(destination, market_dealer_graphic, 96, 96);
    if (!unable) {
        draw_menu_text(loan_collection_lines[0][0], (y + (5 + 16 * (0))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][1], (y + (5 + 16 * (1))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][2], (y + (5 + 16 * (2))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][3], (y + (5 + 16 * (3))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][4], (y + (5 + 16 * (4))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][5], (y + (5 + 16 * (5))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][6], (y + (5 + 16 * (6))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][7], (y + (5 + 16 * (7))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][8], (y + (5 + 16 * (8))) * 640 + 128);
        draw_menu_text(loan_collection_lines[0][9], (y + (5 + 16 * (9))) * 640 + 128);
        if (player_profiles[current_profile].loan_tier == 0)
            player_profiles[current_profile].money -= 18000;
        if (player_profiles[current_profile].loan_tier == 1)
            player_profiles[current_profile].money -= 13500;
        if (player_profiles[current_profile].loan_tier == 2)
            player_profiles[current_profile].money -= 9000;
        if (player_profiles[current_profile].loan_tier == 3)
            player_profiles[current_profile].money -= 4500;
        if (player_profiles[current_profile].loan_tier == 4)
            player_profiles[current_profile].money -= 2250;
    } else {
        draw_menu_text(loan_collection_lines[1][0], (y + (5 + 16 * (0))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][1], (y + (5 + 16 * (1))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][2], (y + (5 + 16 * (2))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][3], (y + (5 + 16 * (3))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][4], (y + (5 + 16 * (4))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][5], (y + (5 + 16 * (5))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][6], (y + (5 + 16 * (6))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][7], (y + (5 + 16 * (7))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][8], (y + (5 + 16 * (8))) * 640 + 128);
        draw_menu_text(loan_collection_lines[1][9], (y + (5 + 16 * (9))) * 640 + 128);
        if (player_profiles[current_profile].loan_tier == 0) penalty = 18000;
        if (player_profiles[current_profile].loan_tier == 1) penalty = 13500;
        if (player_profiles[current_profile].loan_tier == 2) penalty = 9000;
        if (player_profiles[current_profile].loan_tier == 3) penalty = 4500;
        if (player_profiles[current_profile].loan_tier == 4) penalty = 2250;
        result = advance_profile_counter(penalty);
    }
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 185) * 640 + 192);
    return result;
}

void draw_multiplayer_results(void)
{
    int row;
    char text[80], number[20];

    bpa_read("MENU.BPA", race_panel_buffer, "mp-res.bpk");
    bpk_decode(archive_scratch, race_panel_buffer);
    copy_menu_frame_pixels(menu_screen_buffer + 85 * 640 + 75, archive_scratch, 489, 279);
    for (row = 0; row < signup_player_count; ++row) {
        if (signup_player_count - row - 1 == current_profile)
            strcpy(text, "[");
        else
            strcpy(text, "{");
        itoa(row + 1, number, 10);
        strcat(text, number);
        strcat(text, ".");
        draw_menu_text(text, (195 + row * 39) * 640 + 106);

        if (signup_player_count - row - 1 == current_profile)
            strcpy(text, "[");
        else
            strcpy(text, "{");
        strcat(text, player_profiles[signup_player_count - row - 1].name);
        draw_menu_text(text, (195 + row * 39) * 640 + 164);

        if (signup_player_count - row - 1 == current_profile)
            strcpy(text, "[");
        else
            strcpy(text, "{");
        itoa(player_profiles[signup_player_count - row - 1].points, number, 10);
        strcat(text, number);
        draw_menu_text(text, (195 + row * 39) * 640 + 372);

        if (signup_player_count - row - 1 == current_profile)
            strcpy(text, "[");
        else
            strcpy(text, "{");
        strcat(text, "$");
        itoa(player_profiles[signup_player_count - row - 1].total_income, number, 10);
        strcat(text, number);
        draw_menu_text(text, (195 + row * 39) * 640 + 459);
    }
}

char help_lines_3[10][80] = {
    "",
    "[Psst...yeah you, driver.",
    "",
    "Jealousy burns you like a dragon inside, you",
    "[want that road all to yourself?{ So jinx",
    "those rival suckers, let them go out in a",
    "blaze; you take the glory. [Welcome to the",
    "[Underground Market.{ What you want, we got.",
    "Dig out the dough, this gonna cost you.",
    ""
};
void show_market_help(void)
{
    draw_menu_box(45, 131, 458, 230, 1);
    draw_menu_text(help_lines_3[0], (141 + 0 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[1], (141 + 1 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[2], (141 + 2 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[3], (141 + 3 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[4], (141 + 4 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[5], (141 + 5 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[6], (141 + 6 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[7], (141 + 7 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[8], (141 + 8 * 16) * 640 + 60);
    draw_menu_text(help_lines_3[9], (141 + 9 * 16) * 640 + 60);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", 316 * 640 + 192);
}

char help_lines_4[10][80] = {
    "",
    "[Welcome to Death Rally.",
    "",
    "The race is on, in [Death Rally{, where life is",
    "short & hot, fast & deadly. Watch the road,",
    "hear the rumble. [Start out easy{, get the",
    "feel of it. But remember: by the rules or",
    "fry the rules, [play to win{. 'nuff said. Now",
    "[ride your machine{, your motor-war-chariot.",
    ""
};
void show_racing_help(void)
{
    draw_menu_box(45, 131, 458, 230, 1);
    draw_menu_text(help_lines_4[0], (141 + 0 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[1], (141 + 1 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[2], (141 + 2 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[3], (141 + 3 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[4], (141 + 4 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[5], (141 + 5 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[6], (141 + 6 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[7], (141 + 7 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[8], (141 + 8 * 16) * 640 + 60);
    draw_menu_text(help_lines_4[9], (141 + 9 * 16) * 640 + 60);
    draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", 316 * 640 + 192);
}

void wait_for_confirmation(void)
{
    unsigned char key;
    unsigned char frame;

    read_key();
    key = 0;
    read_extended_key();
    frame = 0;
    while (key != KEY_ESC && key != KEY_ENTER && key != KEY_KP_ENTER) {
        if (frame > 10) {
            key = read_key();
        }
        update_menu_frame();
        update_menu_frame();
        ++frame;
        draw_confirmation_marker(164, 321);
    }
    read_key();
    read_extended_key();
}

void update_text_entry_cursor(int x, int y, int advance, int animate, int origin_x, int origin_y)
{
    int row;
    update_menu_frame();
    ++text_cursor_frame;
    if (text_cursor_frame > 10) {
        for (row = 0; row < 30; ++row)
            memset(menu_screen_buffer + (y + 2 + row) * 640 + x + advance, 196, 20);
    } else {
        int offset = y * 640 + x;
        draw_bitmap_text(big_font_yellow, help_font_widths, "\x7f", offset + advance);
    }
    if (text_cursor_frame > 20)
        text_cursor_frame = 0;
    present_menu_rectangle(y * 640 + x + advance,
                           menu_screen_buffer + y * 640 + x + advance, 20, 32);
    if (text_cursor_toggle == 0) {
        if (animate) {
            draw_menu_frame(origin_x + 416, origin_y + 80, shop_car_frame,
                            shop_item_graphics[14], shop_car_frame_sizes[0]);
            present_menu_rectangle((origin_y + 80) * 640 + origin_x + 416,
                                   menu_screen_buffer + (origin_y + 80) * 640 + origin_x + 416, 96, 64);
            ++shop_car_frame;
            if (shop_car_frame > 63)
                shop_car_frame = 0;
        }
        text_cursor_toggle = 1;
        return;
    }
    text_cursor_toggle = 0;
}
static int redraw_edit_label_field(const char *buffer, int x, int y, int width)
{
    int i, advance = 0;

    for (i = 0; i < 32; ++i)
        memset(menu_screen_buffer + (y + i) * 640 + x, 196, (size_t)width);
    draw_bitmap_text(big_font_yellow, help_font_widths, buffer, y * 640 + x);
    for (i = 0; i < (int)strlen(buffer); ++i)
        advance += (unsigned char)help_font_widths[(unsigned char)buffer[i] - 30];
    present_menu_rectangle(y * 640 + x, menu_screen_buffer + y * 640 + x, width, 32);
    return advance;
}

static void draw_newgame_input_hints(void)
{
    if (multiplayer_enabled)
        return;
    format_newgame_nav_hint(menu_text[20], 150);
    draw_lower_menu_items();
    present_lower_banks();
}

static void clear_newgame_input_hints(void)
{
    if (multiplayer_enabled)
        return;
    format_menu_nav_hint(menu_text[20], 150);
    draw_lower_menu_items();
    present_lower_banks();
}

int edit_save_label(char *text, int x, int y, const unsigned char *allowed,
                    int length, int width, int first, int second, int third)
{
    int origin_x, origin_y, advance, i, key, done, color, face;
    int prev_input_method, prev_gamepad_type;
    unsigned char *rgb;
    unsigned char *destination;
    const unsigned char *source;
    char buffer[50];
    char character[2];
    origin_x = 63;
    origin_y = 112;
    for (i = 0; i < 256; ++i)
        text_entry_scancode_map[i] = 0;
    text_entry_scancode_map[30] = 'A';
    text_entry_scancode_map[48] = 'B';
    text_entry_scancode_map[46] = 'C';
    text_entry_scancode_map[32] = 'D';
    text_entry_scancode_map[18] = 'E';
    text_entry_scancode_map[33] = 'F';
    text_entry_scancode_map[34] = 'G';
    text_entry_scancode_map[35] = 'H';
    text_entry_scancode_map[23] = 'I';
    text_entry_scancode_map[36] = 'J';
    text_entry_scancode_map[37] = 'K';
    text_entry_scancode_map[38] = 'L';
    text_entry_scancode_map[50] = 'M';
    text_entry_scancode_map[49] = 'N';
    text_entry_scancode_map[24] = 'O';
    text_entry_scancode_map[25] = 'P';
    text_entry_scancode_map[16] = 'Q';
    text_entry_scancode_map[19] = 'R';
    text_entry_scancode_map[31] = 'S';
    text_entry_scancode_map[20] = 'T';
    text_entry_scancode_map[22] = 'U';
    text_entry_scancode_map[47] = 'V';
    text_entry_scancode_map[17] = 'W';
    text_entry_scancode_map[45] = 'X';
    text_entry_scancode_map[21] = 'Y';
    text_entry_scancode_map[44] = 'Z';
    text_entry_scancode_map[2] = '1';
    text_entry_scancode_map[3] = '2';
    text_entry_scancode_map[4] = '3';
    text_entry_scancode_map[5] = '4';
    text_entry_scancode_map[6] = '5';
    text_entry_scancode_map[7] = '6';
    text_entry_scancode_map[8] = '7';
    text_entry_scancode_map[9] = '8';
    text_entry_scancode_map[10] = '9';
    text_entry_scancode_map[11] = '0';
    text_entry_scancode_map[12] = '-';
    text_entry_scancode_map[13] = '=';
    text_entry_scancode_map[51] = ',';
    text_entry_scancode_map[52] = '.';
    text_entry_scancode_map[53] = '/';
    text_entry_scancode_map[57] = ' ';
    character[1] = 107;
    character[1] = 0;
    strcpy(buffer, text);
    advance = redraw_edit_label_field(buffer, x, y, width);
    done = 0;
    if (third && split_screen_active) {
        face = player_profiles[current_profile].portrait;
        if (face < 0 || face > 19) face = 0;
        color = player_profiles[current_profile].car_color;
        if (color < 0 || color > 253) color = 128;
    } else {
        face = 0;
        color = 128;
    }
    platform_input_clear_buttons();
    prev_input_method = (int)platform_input_get_last_method();
    prev_gamepad_type = (int)platform_input_get_gamepad_type();
    if (third) {
        draw_newgame_input_hints();
        if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD && strlen(buffer) == 0) {
            if (run_osk_text_input("Enter driver name", buffer, length, width, allowed)) {
                advance = redraw_edit_label_field(buffer, x, y, width);
            }
            draw_newgame_input_hints();
            prev_input_method = (int)platform_input_get_last_method();
            prev_gamepad_type = (int)platform_input_get_gamepad_type();
        }
    } else if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        /* Non-newgame text field entered via gamepad: open OSK directly. */
        if (run_osk_text_input("Enter text", buffer, length, width, allowed)) {
            advance = redraw_edit_label_field(buffer, x, y, width);
            if (strlen(buffer) > 0) {
                strcpy(text, buffer);
                return 1;
            }
        } else if (second) {
            return 0;
        }
    }
    while (!done) {
        update_text_entry_cursor(x, y, advance, third, origin_x, origin_y);
        if (split_screen_active) {
            int disc = split_screen_check_controller_disconnect_menu(current_profile);
            if (disc == 2 || split_screen_shop_turn_done == 2) {
                if (third)
                    clear_newgame_input_hints();
                return 0;
            }
        }
        if (third && ((int)platform_input_get_last_method() != prev_input_method ||
                      (int)platform_input_get_gamepad_type() != prev_gamepad_type)) {
            prev_input_method = (int)platform_input_get_last_method();
            prev_gamepad_type = (int)platform_input_get_gamepad_type();
            draw_newgame_input_hints();
        }
        if (platform_input_consume_button(PLATFORM_BTN_X)) {
            const char *osk_title = third ? "Enter driver name" : "Enter text";
            if (run_osk_text_input(osk_title, buffer, length, width, allowed)) {
                advance = redraw_edit_label_field(buffer, x, y, width);
            }
            if (third)
                draw_newgame_input_hints();
            continue;
        }
        key = third ? read_slider_key() : read_key();
        switch (key) {
        case KEY_F1:
            if (first && multiplayer_enabled && !split_screen_active)
                show_menu_chat();
            break;
        case KEY_KP_UP:
        case KEY_UP:
            if (third) {
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                if (face > 0)
                    --face;
                else
                    face = 19;
                destination = menu_screen_buffer + (origin_y + 79) * 640 + origin_x + 27;
                source = driver_portraits[face];
                copy_menu_frame_words(destination, source, 64, 64);
                present_menu_rectangle((origin_y + 79) * 640 + origin_x + 27,
                                       menu_screen_buffer + (origin_y + 79) * 640 + origin_x + 27, 64, 64);
                for (i = 0; i < 5; ++i)
                    update_text_entry_cursor(x, y, advance, third, origin_x, origin_y);
                destination = menu_screen_buffer + (origin_y + 60) * 640 + origin_x + 25;
                source = face_arrows_graphic + 68 * 16 * 2;
                copy_menu_frame_words(destination, source, 68, 16);
                present_menu_rectangle((origin_y + 60) * 640 + origin_x + 25,
                                       menu_screen_buffer + (origin_y + 60) * 640 + origin_x + 25, 68, 16);
                for (i = 0; i < 5; ++i)
                    update_text_entry_cursor(x, y, advance, third, origin_x, origin_y);
                destination = menu_screen_buffer + (origin_y + 60) * 640 + origin_x + 25;
                source = face_arrows_graphic;
                copy_menu_frame_words(destination, source, 68, 16);
                present_menu_rectangle((origin_y + 60) * 640 + origin_x + 25,
                                       menu_screen_buffer + (origin_y + 60) * 640 + origin_x + 25, 68, 16);
                player_profiles[current_profile].portrait = face;
                key = 0;
            }
            break;
        case KEY_KP_DOWN:
        case KEY_DOWN:
            if (third) {
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                if (face < 19)
                    ++face;
                else
                    face = 0;
                destination = menu_screen_buffer + (origin_y + 79) * 640 + origin_x + 27;
                source = driver_portraits[face];
                copy_menu_frame_words(destination, source, 64, 64);
                present_menu_rectangle((origin_y + 79) * 640 + origin_x + 27,
                                       menu_screen_buffer + (origin_y + 79) * 640 + origin_x + 27, 64, 64);
                for (i = 0; i < 5; ++i)
                    update_text_entry_cursor(x, y, advance, third, origin_x, origin_y);
                destination = menu_screen_buffer + (origin_y + 146) * 640 + origin_x + 25;
                source = face_arrows_graphic + 68 * 16 * 3;
                copy_menu_frame_words(destination, source, 68, 16);
                present_menu_rectangle((origin_y + 146) * 640 + origin_x + 25,
                                       menu_screen_buffer + (origin_y + 146) * 640 + origin_x + 25, 68, 16);
                for (i = 0; i < 5; ++i)
                    update_text_entry_cursor(x, y, advance, third, origin_x, origin_y);
                destination = menu_screen_buffer + (origin_y + 146) * 640 + origin_x + 25;
                source = face_arrows_graphic + 68 * 16;
                copy_menu_frame_words(destination, source, 68, 16);
                present_menu_rectangle((origin_y + 146) * 640 + origin_x + 25,
                                       menu_screen_buffer + (origin_y + 146) * 640 + origin_x + 25, 68, 16);
                player_profiles[current_profile].portrait = face;
                key = 0;
            }
            break;
        case KEY_KP_LEFT:
        case KEY_LEFT:
            if (third) {
                if (color > 0)
                    color -= 2;
                rgb = copper_palette + color * 3;
                build_menu_color_ramp(rgb[0], rgb[1], rgb[2]);
                for (i = 0; i < 24; ++i)
                    memset(menu_screen_buffer + (origin_y + 139 + i) * 640 + origin_x + 101, 196, 294);
                copy_menu_frame_pixels(menu_screen_buffer + (origin_y + 143) * 640 + origin_x + 107,
                                       color_slider_graphic, 294, 16);
                destination = menu_screen_buffer + (origin_y + 139) * 640 + origin_x + 121 + color;
                copy_menu_frame_pixels(destination, slider_cursor_graphic, 10, 24);
                present_menu_rectangle((origin_y + 139) * 640 + origin_x + 119 + color,
                                       menu_screen_buffer + (origin_y + 139) * 640 + origin_x + 119 + color, 14, 24);
                key = 0;
            }
            break;
        case KEY_KP_RIGHT:
        case KEY_RIGHT:
            if (third) {
                if (color < 253)
                    color += 2;
                rgb = copper_palette + color * 3;
                build_menu_color_ramp(rgb[0], rgb[1], rgb[2]);
                for (i = 0; i < 24; ++i)
                    memset(menu_screen_buffer + (origin_y + 139 + i) * 640 + origin_x + 101, 196, 294);
                copy_menu_frame_pixels(menu_screen_buffer + (origin_y + 143) * 640 + origin_x + 107,
                                       color_slider_graphic, 294, 16);
                destination = menu_screen_buffer + (origin_y + 139) * 640 + origin_x + 121 + color;
                copy_menu_frame_pixels(destination, slider_cursor_graphic, 10, 24);
                present_menu_rectangle((origin_y + 139) * 640 + origin_x + 119 + color,
                                       menu_screen_buffer + (origin_y + 139) * 640 + origin_x + 119 + color, 14, 24);
                key = 0;
            }
            break;
        case KEY_ESC:
            if (second) {
                if (third)
                    clear_newgame_input_hints();
                return 0;
            }
            break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
            if (strlen(buffer) == 0 && platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
                const char *osk_title = third ? "Enter driver name" : "Enter text";
                if (run_osk_text_input(osk_title, buffer, length, width, allowed)) {
                    advance = redraw_edit_label_field(buffer, x, y, width);
                }
                if (third)
                    draw_newgame_input_hints();
                break;
            }
            if (strlen(buffer) > 0)
                done = -1;
            if (third)
                player_profiles[current_profile].portrait = face;
            if (third)
                player_profiles[current_profile].car_color = color;
            break;
        case KEY_BACKSPACE:
            if (strlen(buffer) > 0) {
                advance -= (unsigned char)help_font_widths[(unsigned char)buffer[strlen(buffer) - 1] - 30];
                for (i = 0; i < 32; ++i)
                    memset(menu_screen_buffer + (y + i) * 640 + x + advance, 196,
                           (unsigned char)help_font_widths[(unsigned char)buffer[strlen(buffer) - 1] - 30] + 20);
                present_menu_rectangle(y * 640 + x + advance,
                                       menu_screen_buffer + y * 640 + x + advance,
                                       (unsigned char)help_font_widths[(unsigned char)buffer[strlen(buffer) - 1] - 30] + 20, 32);
                buffer[strlen(buffer) - 1] = 0;
            }
            break;
        default:
            if (allowed[text_entry_scancode_map[key]] == 1 && (int)strlen(buffer) < length) {
                int char_w, clear_w;
                character[0] = text_entry_scancode_map[key];
                if (character[0] > 64 && character[0] < 91)
                    character[0] += 32;
                char_w = (unsigned char)help_font_widths[(unsigned char)character[0] - 30];
                if (advance + char_w <= width) {
                    strcat(buffer, character);
                    clear_w = (advance + 32 <= width) ? 32 : (width - advance);
                    for (i = 0; i < 32; ++i)
                        memset(menu_screen_buffer + (y + i) * 640 + x + advance, 196, (size_t)clear_w);
                    draw_bitmap_text(big_font_yellow, help_font_widths, character,
                                     y * 640 + x + advance);
                    present_menu_rectangle(y * 640 + x + advance,
                                           menu_screen_buffer + y * 640 + x + advance,
                                           char_w, 32);
                    advance += char_w;
                }
            }
            break;
        }
    }
    if (third)
        clear_newgame_input_hints();
    if (key != KEY_ESC)
        strcpy(text, buffer);
    return 1;
}
int edit_modem_string(char *text, int x, int y, const unsigned char *allowed,
                      int length, int width, int first, int second)
{
    int origin_x, origin_y, advance, i, key, done;
    char buffer[50];
    char character[2];
    origin_x = 63;
    origin_y = 112;
    character[1] = 0;
    strcpy(buffer, text);
    advance = 0;
    draw_bitmap_text(big_font_yellow, help_font_widths, buffer, y * 640 + x);
    for (i = 0; i < (int)strlen(buffer); ++i)
        advance += (unsigned char)help_font_widths[(unsigned char)buffer[i] - 30];
    present_menu_rectangle(y * 640 + x, menu_screen_buffer + y * 640 + x, advance, 32);
    done = 0;
    while (!done) {
        update_text_entry_cursor(x, y, advance, 0, origin_x, origin_y);
        key = read_key_pair();
        switch (key & 255) {
        case KEY_F1:
            if (first && multiplayer_enabled)
                show_menu_chat();
            break;
        case KEY_ESC:
            if (second)
                return 0;
            break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
            if (strlen(buffer) > 0)
                done = -1;
            break;
        case KEY_BACKSPACE:
            if (strlen(buffer) > 0) {
                int char_w = (unsigned char)help_font_widths[(unsigned char)buffer[strlen(buffer) - 1] - 30];
                advance -= char_w;
                for (i = 0; i < 32; ++i)
                    memset(menu_screen_buffer + (y + i) * 640 + x + advance, 196,
                           (size_t)(char_w + 20));
                present_menu_rectangle(y * 640 + x + advance,
                                       menu_screen_buffer + y * 640 + x + advance,
                                       char_w + 20, 32);
                buffer[strlen(buffer) - 1] = 0;
            }
            break;
        }
        if (allowed[key >> 8] == 1 && (int)strlen(buffer) < length) {
            int char_w, clear_w;
            character[0] = key >> 8;
            if (character[0] > 64 && character[0] < 91)
                character[0] += 32;
            char_w = (unsigned char)help_font_widths[(unsigned char)character[0] - 30];
            if (advance + char_w <= width) {
                strcat(buffer, character);
                clear_w = (advance + 32 <= width) ? 32 : (width - advance);
                for (i = 0; i < 32; ++i)
                    memset(menu_screen_buffer + (y + i) * 640 + x + advance, 196, (size_t)clear_w);
                draw_bitmap_text(big_font_yellow, help_font_widths, character, y * 640 + x + advance);
                present_menu_rectangle(y * 640 + x + advance,
                                       menu_screen_buffer + y * 640 + x + advance,
                                       char_w, 32);
                advance += char_w;
            }
        }
    }
    if ((key & 255) != 1)
        strcpy(text, buffer);
    return 1;
}

void show_under_construction_notice(void)
{
    int key;

    draw_menu_box(150, 218, 370, 50, 1);
    draw_bitmap_text(big_font_white, help_font_widths, "Under construction...", 0x235a0);
    present_title_buffer();
    read_key();
    do {
        update_menu_frame();
        key = read_key();
    } while (key != KEY_ENTER && key != KEY_ESC && key != KEY_KP_ENTER);
    play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[23], MIXER_PAN_CENTER);
}

#include "savename.c"
#include "loadsave.c"
#include "stats.c"
#include "racing.c"
#include "lobby.c"
