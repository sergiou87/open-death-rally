#include <string.h>

#include "assets.h"
#include "blit.h"
#include "cfgdefs.h"
#include "drally.h"
#include "glyphs.h"
#include "controls.h"
#include "fixed.h"
#include "network.h"
#include "palette.h"
#include "profile.h"
#include "soundcfg.h"

extern unsigned char statistics_ending_pending;
void draw_statistics_background(void);
void draw_statistics_rows(int count);
void blink_continue_prompt(void);
void sort_player_profiles(int first, int last);
void rank_player_profiles(int count);
void program_pit(int rate, int vsync);
#pragma aux program_pit parm [eax] [ebx];
void adjust_pit_period(void);
void set_vesa_640x480(void);
#pragma aux set_vesa_640x480 = "mov ax,4F02h" "mov bx,101h" "int 10h" modify [eax ebx];

#define WRITE_COLOR \
    set_palette_bgr( \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], gain) + 32768) >> 16), \
        (unsigned char)color)

void show_statistics_screen(int mode)
{
    char filename[100];
    int gain, level, volume, highest_points, color, incoming;
    unsigned char key;

    multiplayer_menu_idle = 0;
    statistics_ending_pending = 0;
    if (mode == 2) {
        int fade;
        draw_statistics_background();
        draw_statistics_rows(20);
        {
            char prompt[48];
            format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
            draw_bitmap_text(small_font_white, notice_font_widths, prompt, 452 * 640 + 366);
        }
        present_title_buffer();
        prepare_profile_menu_palette();
        for (fade = 0; fade != (100 << 16); fade += 2 << 16) {
            wait_for_tick();
            color = 0;
            gain = fade;
            for (; color < 96; ++color)
                WRITE_COLOR;
            color = 128;
            gain = fade;
            for (; color < 256; ++color)
                WRITE_COLOR;
        }
        do {
            update_menu_frame();
            blink_continue_prompt();
        } while (!read_continue_input());
        prepare_profile_menu_palette();
        for (fade = 100 << 16; fade != -(2 << 16); fade -= 2 << 16) {
            wait_for_tick();
            gain = fade;
            for (color = 0; color < 96; ++color)
                WRITE_COLOR;
            color = 128;
            gain = fade;
            for (; color < 256; ++color)
                WRITE_COLOR;
        }
    } else {
        memcpy(menu_screen_buffer, menu_background, 307200);
        copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 300, rank_column_graphic, 54, 386);
        copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 354, results_panel_graphic, 272, 386);
        volume = 0;
        draw_statistics_rows(20);
        award_easy_race_points(0);
        present_title_buffer();
        for (incoming = 0; incoming != (100 << 16); incoming += 2 << 16) {
            if (menu_music_resume_pending)
                set_master_gain(volume);
            wait_for_tick();
            color = 0;
            gain = incoming;
            for (; color < 256; ++color)
                WRITE_COLOR;
            volume += 1310;
        }
        menu_music_resume_pending = 0;
        do {
            update_menu_frame();
            blink_continue_prompt();
            key = read_continue_input();
        } while (!key);
        if (key != KEY_ESC)
            key = 0;
        award_medium_race_points(key);
        if (!key) {
            do {
                update_menu_frame();
                blink_continue_prompt();
                key = read_continue_input();
            } while (!key);
            if (key != KEY_ESC)
                key = 0;
        }
        award_hard_race_points(key);
        if (!key) {
            do {
                update_menu_frame();
                blink_continue_prompt();
            } while (!read_continue_input());
        }
        sort_player_profiles(0, 19);
        rank_player_profiles(20);
        draw_statistics_background();
        draw_statistics_rows(20);
        present_title_buffer();
        if (mode == 0) {
            highest_points = 0;
            for (color = 0; color < 20; ++color)
                if (highest_points < player_profiles[color].points && color != current_profile)
                    highest_points = player_profiles[color].points;
            if (highest_points < player_profiles[current_profile].points && !player_is_leader)
                statistics_ending_pending = 1;
            player_is_leader = highest_points < player_profiles[current_profile].points;
            restore_menu_footer();
            draw_bitmap_text(small_font_white, notice_font_widths, "Please wait while loading...", 452 * 640 + 366);
            present_title_buffer();
            load_ui_graphics();
            load_shop_graphics();
            load_race_menu_graphics();
            restore_menu_footer();
            play_sound_effect(1, 28, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            {
                char prompt[48];
                format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
                draw_bitmap_text(small_font_white, notice_font_widths, prompt, 452 * 640 + 366);
            }
            present_title_buffer();
        }
        if (mode == 1) {
            char prompt[48];
            format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
            draw_bitmap_text(small_font_white, notice_font_widths, prompt, 452 * 640 + 366);
            present_title_buffer();
        }
        do {
            update_menu_frame();
            blink_continue_prompt();
        } while (!read_continue_input());
    }

    if (mode != 2 && (!discounted_repairs || menu_selection[0] || !shop_market_available)) {
        prepare_profile_menu_palette();
        {
        long outgoing;
        int gain;
        for (outgoing = 100 << 16; outgoing != -(2 << 16); outgoing -= 2 << 16) {
            wait_for_tick();
            if (statistics_ending_pending == 1) {

                gain = outgoing;
                for (color = 0; color < 256; ++color)
                    WRITE_COLOR;
                        } else {

                color = 0;
                gain = outgoing;
                for (; color < 96; ++color)
                    WRITE_COLOR;
                color = 128;
                gain = outgoing;
                for (; color < 256; ++color)
                    WRITE_COLOR;
                        }
        }
        }
        if (statistics_ending_pending == 1) {
            stop_music();
            close_sound_driver();
            strcpy(filename, "");
            if (data_source_kind == 2)
                strcat(filename, archive_directory);
            strcat(filename, "endani0.haf");
            if (get_file_length(filename) > 0) {
                play_animation("endani0.haf", 1, "tr0-mus.cmf", 2, "endani0e.cmf", 1, 120);
                stop_music();
                close_sound_driver();
            }
            load_mixer_context(1, "MEN-MUS.CMF", 2, "MEN-SAM.CMF", 5);
            set_music_gain(music_volume);
            set_sound_rate(0x5622);
            start_sound_playback();
            set_sound_toggle(1);
            statistics_ending_pending = 0;
            adjust_pit_period();
            set_vesa_640x480();
            prepare_profile_menu_palette();
            program_pit(70, 0);
            gain = 100 << 16;
            for (color = 96; color < 128; ++color)
                WRITE_COLOR;
        }
    } else {
        int fade;
        prepare_profile_menu_palette();
        for (level = 100; level >= 0; level -= 2) {
            wait_for_tick();
            fade = level * 65536;
            if (statistics_ending_pending == 1) {
                color = 0;
                gain = fade;
                for (; color < 256; ++color)
                    WRITE_COLOR;
            }
        }
        if (statistics_ending_pending == 1) {
            stop_music();
            close_sound_driver();
            strcpy(filename, "");
            if (data_source_kind == 2)
                strcat(filename, archive_directory);
            strcat(filename, "endani0.haf");
            if (get_file_length(filename) > 0) {
                play_animation("endani0.haf", 1, "tr0-mus.cmf", 2, "endani0e.cmf", 1, 120);
                stop_music();
                close_sound_driver();
            }
            load_mixer_context(1, "MEN-MUS.CMF", 2, "MEN-SAM.CMF", 5);
            set_music_gain(music_volume);
            set_sound_rate(0x5622);
            start_sound_playback();
            set_sound_toggle(1);
            statistics_ending_pending = 0;
            adjust_pit_period();
            set_vesa_640x480();
            prepare_profile_menu_palette();
            program_pit(70, 0);
            shop_action_state[0] = shop_action_state[1] = shop_action_state[2] = 0;
            gain = 100 << 16;
            for (color = 96; color < 128; ++color)
                WRITE_COLOR;
        }
    }
    read_key();
    multiplayer_menu_idle = 1;
}
