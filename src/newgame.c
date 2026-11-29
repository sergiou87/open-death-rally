#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "controls.h"
#include "palette.h"
#include "profile.h"

extern char difficulty_labels[3][24];
extern int chat_prefix_width;

unsigned char gen_b(void);
#pragma aux gen_b = "" value [dl] modify nomemory exact [dl];
void use_b(unsigned char x);
#pragma aux use_b = "" parm nomemory [dl] modify nomemory exact [dl];
#define G1B() use_b(gen_b());
int gen_g(void);
#pragma aux gen_g = "" value [edx] modify nomemory exact [edx];
void use_g(int x);
#pragma aux use_g = "" parm nomemory [edx] modify nomemory exact [edx];
#define G1() use_g(gen_g());
int pin_ecx(int x);
#pragma aux pin_ecx = "" parm nomemory [ecx] value [ecx] modify nomemory exact [];

int configure_new_game(int mode)
{
    char saved_name[12];
    char num[12];
    char price_text[12];
    int difficulty, x, y, row, col;
    unsigned char key, accepted, changed;

    G1() G1() G1() G1() G1() G1() G1() G1() G1()
    x = 63;
    y = 112;
    bpa_read("MENU.BPA", race_panel_buffer, "licence3.bpk");
    bpk_decode(archive_scratch, race_panel_buffer);
    accepted = 1;
    shop_car_frame = 0;
    player_profiles[current_profile].car_color = 0;
    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    build_menu_color_ramp(copper_palette[128 * 3],
                          copper_palette[128 * 3 + 1],
                          copper_palette[128 * 3 + 2]);
    copy_menu_frame_pixels(menu_screen_buffer + 112 * 640 + 63, archive_scratch,
                           530, mode ? 249 : 178);
    copy_menu_frame_words(menu_screen_buffer + (y + 60) * 640 + x + 25, face_selector_graphic, 68, 102);
    G1() G1() G1() G1() G1() G1() G1() G1()
    copy_menu_frame_words(menu_screen_buffer + (y + 79) * 640 + x + 27, driver_portraits[0], 64, 64);
    if (mode) {
        G1() G1() G1() G1() G1() G1() G1() G1()
    draw_bitmap_text(big_font_yellow, help_font_widths, "yes", (y + 204) * 640 + x + 160);
        draw_bitmap_text(big_font_yellow, help_font_widths, "no", (y + 204) * 640 + x + 330);
        for (row = 0; row < 69; ++row)
            for (col = row % 2; col < 530; col += 2)
                (menu_screen_buffer + (y + 179 + row) * 640)[x + col] = 196;
        G1() G1() G1() G1() G1()
    }
    copy_menu_frame_words(menu_screen_buffer + (y + 64) * 640 + x + 416, car_slot_base, 96, 96);
    copy_menu_frame_words(menu_screen_buffer + (y + 64) * 640 + x + 416, car_name_graphics, 96, 16);
    itoa(car_specifications[0].purchase_price, num, 10);
    strcpy(price_text, "$");
    strcat(price_text, num);
    draw_price_text(price_text, (y + 146) * 640 + x + 416 + center_market_price(price_text));
    draw_menu_frame(x + 416, y + 80, shop_car_frame, shop_item_graphics[14], shop_car_frame_sizes[0]);
    present_menu_rectangle((y + 80) * 640 + x + 416,
                           menu_screen_buffer + (y + 80) * 640 + x + 416, 96, 64);
    ++shop_car_frame;
    if (shop_car_frame > 63) { G1() G1() G1() G1() G1() G1() G1() G1() G1() G1() G1() G1() G1() G1() G1() shop_car_frame = 0; }
    copy_menu_frame_pixels(menu_screen_buffer + (y + 143) * 640 + x + 107, color_slider_graphic, 294, 16);
    copy_menu_frame_pixels(menu_screen_buffer + (y + 139) * 640 + x + 249, slider_cursor_graphic, 10, 24);
    present_title_buffer();
    read_key();
    read_extended_key();
    strcpy(saved_name, player_profiles[current_profile].name);
    strcpy(player_profiles[current_profile].name, "");
    if (edit_save_label(player_profiles[current_profile].name, x + 110, y + 96,
                        input_printable_characters, 10, 300, 0, 1, 1)) {
        G1() G1() G1() G1B() G1() G1()
    play_sound_effect(1, 28, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
        if (player_profiles[current_profile].portrait == 2)
            { G1() G1() G1() G1() play_sound_effect(5, 6, 0, menu_sound_volume, 0x24000, MIXER_PAN_CENTER); }
        if (mode) {
            G1B()
    copy_menu_frame_pixels(menu_screen_buffer + y * 640 + x, archive_scratch, 530, 249);
            draw_bitmap_text(big_font_white, help_font_widths,
                             player_profiles[current_profile].name, (y + 96) * 640 + x + 110);
            copy_menu_frame_words(menu_screen_buffer + (y + 60) * 640 + x + 25, face_selector_graphic, 68, 102);
            {
                unsigned char *d = menu_screen_buffer + (y + 79) * 640 + x;
                copy_menu_frame_words(d + 27,
                                      driver_portraits[player_profiles[current_profile].portrait],
                                      64, 64);
            }
            copy_menu_frame_words(menu_screen_buffer + (y + 64) * 640 + x + 416, car_slot_base, 96, 96);
            copy_menu_frame_words(menu_screen_buffer + (y + 64) * 640 + x + 416, car_name_graphics, 96, 16);
            itoa(car_specifications[0].purchase_price, num, 10);
            strcpy(price_text, "$");
            strcat(price_text, num);
            draw_price_text(price_text,
                            (y + 146) * 640 + x + 416 + center_market_price(price_text));
            draw_menu_frame(x + 416, y + 80, shop_car_frame,
                            shop_item_graphics[14], shop_car_frame_sizes[0]);
            present_menu_rectangle((y + 80) * 640 + x + 416,
                                   menu_screen_buffer + (y + 80) * 640 + x + 416, 96, 64);
            ++shop_car_frame;
            if (shop_car_frame > 63)
                shop_car_frame = 0;
            copy_menu_frame_pixels(menu_screen_buffer + (y + 143) * 640 + x + 107,
                                   color_slider_graphic, 294, 16);
            copy_menu_frame_pixels(menu_screen_buffer + (y + 139) * 640 + x + 121 +
                                   player_profiles[current_profile].car_color,
                                   slider_cursor_graphic, 10, 24);
            for (row = 0; row < 178; ++row)
                for (col = row % 2; col < 530; col += 2)
                    (menu_screen_buffer + (y + row) * 640)[x + col] = 196;
            discounted_repairs = 1;
            if (!confirm_menu_action(x + 130, y + 211, 1, &discounted_repairs)) {
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                accepted = 0;
            } else {
                y += 30;
                x += 30;
                memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
                draw_menu_section(0, 0);
                draw_menu_box(x, y, 440, 186, 1);
                draw_bitmap_text(big_font_white, help_font_widths, "Select difficulty:",
                                 pin_ecx((y + 18) * 640 + x) + 80);
                draw_confirmation_marker(x + 22, y + 79 + game_difficulty * 28);
                difficulty = game_difficulty;
                if (difficulty == 0)
                    draw_bitmap_text(big_font_white, help_font_widths, difficulty_labels[0],
                                     (y + 74) * 640 + x + 46);
                else
                    draw_bitmap_text(big_font_yellow, help_font_widths, difficulty_labels[0],
                                     (y + 74) * 640 + x + 46);
                if (difficulty == 1)
                    draw_bitmap_text(big_font_white, help_font_widths, difficulty_labels[1],
                                     (y + 102) * 640 + x + 46);
                else
                    draw_bitmap_text(big_font_yellow, help_font_widths, difficulty_labels[1],
                                     (y + 102) * 640 + x + 46);
                if (difficulty == 2)
                    { G1() draw_bitmap_text(big_font_white, help_font_widths, difficulty_labels[2],
                                     (y + 130) * 640 + x + 46); }
                else
                    draw_bitmap_text(big_font_yellow, help_font_widths, difficulty_labels[2],
                                     (y + 130) * 640 + x + 46);
                present_menu_buffer();
                do {
                    key = read_key();
                    update_menu_frame();
                    update_menu_frame();
                    draw_confirmation_marker(x + 22, y + 79 + difficulty * 28);
                    changed = 0;
                    if (key == KEY_UP && difficulty > 0) {
                        changed = 1;
                        --difficulty;
                    }
                    if (key == KEY_KP_UP && difficulty > 0) {
                        changed = 1;
                        --difficulty;
                    }
                    if (key == KEY_DOWN && difficulty < 2) {
                        changed = 1;
                        ++difficulty;
                    }
                    if (key == KEY_KP_DOWN && difficulty < 2) {
                        changed = 1;
                        ++difficulty;
                    }
                    if (changed) {
                        G1()
                        for (row = 0; row < 84; ++row)
                            memset(menu_screen_buffer + (y + 74 + row) * 640 + x + 22, 196, 355);
                        if (difficulty == 0)
                            draw_bitmap_text(big_font_white, help_font_widths, difficulty_labels[0],
                                             (y + 74) * 640 + x + 46);
                        else
                            draw_bitmap_text(big_font_yellow, help_font_widths, difficulty_labels[0],
                                             (y + 74) * 640 + x + 46);
                        if (difficulty == 1)
                            draw_bitmap_text(big_font_white, help_font_widths, difficulty_labels[1],
                                             (y + 102) * 640 + x + 46);
                        else
                            draw_bitmap_text(big_font_yellow, help_font_widths, difficulty_labels[1],
                                             (y + 102) * 640 + x + 46);
                        if (difficulty == 2)
                            draw_bitmap_text(big_font_white, help_font_widths, difficulty_labels[2],
                                             (y + 130) * 640 + x + 46);
                        else
                            draw_bitmap_text(big_font_yellow, help_font_widths, difficulty_labels[2],
                                             (y + 130) * 640 + x + 46);
                        G1()
    present_menu_rectangle((y + 74) * 640 + x + 22,
                                               menu_screen_buffer + (y + 74) * 640 + x + 22, 400, 84);
                        play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                    }
                    if (key == KEY_ENTER || key == KEY_KP_ENTER || key == KEY_SPACE) {
                        game_difficulty = difficulty;
                        if (game_difficulty == 0)
                            play_sound_effect(5, 1, 0, menu_sound_volume, 0x24000, MIXER_PAN_CENTER);
                        if (game_difficulty == 1)
                            play_sound_effect(5, 2, 0, menu_sound_volume, 0x24000, MIXER_PAN_CENTER);
                        if (game_difficulty == 2)
                            play_sound_effect(5, 3, 0, menu_sound_volume, 0x24000, MIXER_PAN_CENTER);
                    }
                    if (key == KEY_ESC) {
                        accepted = 0;
                        play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                    }
                } while (key != KEY_ENTER && key != KEY_KP_ENTER && key != KEY_ESC);
            }
        }
        strlwr(player_profiles[current_profile].name);
        if (player_profiles[current_profile].name[0] > 96 &&
            player_profiles[current_profile].name[0] < 123)
            player_profiles[current_profile].name[0] -= 32;
        chat_prefix_width = 0;
        for (row = 0; row < strlen(player_profiles[current_profile].name); ++row)
            chat_prefix_width += (unsigned char)notice_font_widths[
                (unsigned char)player_profiles[current_profile].name[row] - 30];
        build_menu_color_ramp(copper_palette[player_profiles[current_profile].car_color * 3],
                              copper_palette[player_profiles[current_profile].car_color * 3 + 1],
                              copper_palette[player_profiles[current_profile].car_color * 3 + 2]);
    } else {
        play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
        G1() G1()
    strcpy(player_profiles[current_profile].name, saved_name);
        accepted = 0;
    }
    if (multiplayer_enabled) {
        draw_bitmap_text(small_font_yellow, notice_font_widths,
                         "press   to enter chat mode", 365 * 640 + 35);
        draw_bitmap_text(small_font_white, notice_font_widths, "F1", 365 * 640 + 89);
    }
    draw_lower_menu_items();
    present_title_buffer();
    shop_car_frame = 0;
    return accepted;
}
