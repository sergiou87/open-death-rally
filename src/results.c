#include "profile.h"
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "glyphs.h"
#include "fixed.h"
#include "palette.h"
#include "race.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cfgdefs.h"
#include "network.h"
#include "splitscreen.h"

void sort_race_lineup(int first, int last, int row)
{
    int left = first;
    int right = last;
    int pivot = player_profiles[race_lineups[row][(first + last) / 2]].car_model;
    int swap;

    do {
        while (pivot > player_profiles[race_lineups[row][left]].car_model) {
            ++left;
        }
        while (pivot < player_profiles[race_lineups[row][right]].car_model) {
            --right;
        }
        if (left <= right) {
            swap = race_lineups[row][left];
            race_lineups[row][left] = race_lineups[row][right];
            race_lineups[row][right] = swap;
            ++left;
            --right;
        }
    } while (left < right);
    if (first < right) {
        sort_race_lineup(first, right, row);
    }
    if (left < last) {
        sort_race_lineup(left, last, row);
    }
}

void reverse_race_lineup(int tier)
{
    unsigned char temp[4];
    int i;
    int saved;

    for (i = 0; i < 2; ++i) {
        saved = race_lineups[tier][i];
        race_lineups[tier][i] = temp[3 - i];
        race_lineups[tier][3 - i] = saved;
    }
}

void award_easy_race_points(int mode)
{
    unsigned char places[4];
    int item;

    if (result_race_class == 0) {
        for (item = 0; item < 4; ++item) {
            if (race_states[item].finish_position == 1)
                places[0] = race_lineups[0][item];
            if (race_states[item].finish_position == 2)
                places[1] = race_lineups[0][item];
            if (race_states[item].finish_position == 3)
                places[2] = race_lineups[0][item];
            if (race_states[item].finish_position == 4)
                places[3] = race_lineups[0][item];
        }
    } else {
        sort_race_lineup(0, 3, 0);
        places[0] = race_lineups[0][3];
        places[1] = race_lineups[0][2];
        places[2] = race_lineups[0][1];
        places[3] = race_lineups[0][0];
    }
    if (mode == 0) {
        draw_race_signup_slots();
        copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 354, race_easy_banner, 272, 20);
        draw_bitmap_text(small_font_white, notice_font_widths, "Easy Race Results", 86 * 640 + 400);
        draw_race_result_rows(4, places);
    }
    for (item = 0; item < 3; ++item) {
        if (mode == 0 && player_profiles[places[item]].damage != 100) {
            if (places[item] == current_profile && result_current_disqualified == 1)
                break;
            copy_menu_frame_pixels(menu_screen_buffer + (87 + 19 * places[item]) * 640 + 217,
                                    points_easy_label, 42, 18);
        }
        switch (item) {
        case 0:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                player_profiles[places[item]].points += 3;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+3",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        case 1:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                player_profiles[places[item]].points += 2;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+2",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        case 2:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                ++player_profiles[places[item]].points;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+1",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        }
    }

    if (mode == 0) {
        char prompt[48];
        format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
        draw_bitmap_text(small_font_white, notice_font_widths, prompt,
                         452 * 640 + 366);
        present_title_buffer();
    }
}

void award_medium_race_points(int mode)
{
    unsigned char places[4];
    int item;

    if (result_race_class == 1) {
        for (item = 0; item < 4; ++item) {
            if (race_states[item].finish_position == 1)
                places[0] = race_lineups[1][item];
            if (race_states[item].finish_position == 2)
                places[1] = race_lineups[1][item];
            if (race_states[item].finish_position == 3)
                places[2] = race_lineups[1][item];
            if (race_states[item].finish_position == 4)
                places[3] = race_lineups[1][item];
        }
    } else {
        sort_race_lineup(0, 3, 1);
        places[0] = race_lineups[1][3];
        places[1] = race_lineups[1][2];
        places[2] = race_lineups[1][1];
        places[3] = race_lineups[1][0];
    }
    if (mode == 0) {
        draw_race_signup_slots();
        copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 354, race_medium_banner, 272, 20);
        draw_bitmap_text(small_font_white, notice_font_widths, "Medium Race Results", 86 * 640 + 400);
        draw_race_result_rows(4, places);
    }
    for (item = 0; item < 3; ++item) {
        if (mode == 0 && player_profiles[places[item]].damage != 100) {
            if (places[item] == current_profile && result_current_disqualified == 1)
                break;
            copy_menu_frame_pixels(menu_screen_buffer + (87 + 19 * places[item]) * 640 + 217,
                                    points_medium_label, 42, 18);
        }
        switch (item) {
        case 0:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                player_profiles[places[item]].points += 5;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+5",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        case 1:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                player_profiles[places[item]].points += 3;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+3",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        case 2:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                ++player_profiles[places[item]].points;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+1",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        }
    }
    if (mode == 0) {
        for (item = 0; item < 256; ++item)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[item][2], 100 << 16) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[item][1], 100 << 16) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[item][0], 100 << 16) + 32768) >> 16),
                (unsigned char)item);
        present_title_buffer();
    }
}

void award_hard_race_points(int mode)
{
    unsigned char places[4];
    int item;

    if (result_race_class == 2) {
        for (item = 0; item < 4; ++item) {
            if (race_states[item].finish_position == 1)
                places[0] = race_lineups[2][item];
            if (race_states[item].finish_position == 2)
                places[1] = race_lineups[2][item];
            if (race_states[item].finish_position == 3)
                places[2] = race_lineups[2][item];
            if (race_states[item].finish_position == 4)
                places[3] = race_lineups[2][item];
        }
    } else {
        sort_race_lineup(0, 3, 2);
        places[0] = race_lineups[2][3];
        places[1] = race_lineups[2][2];
        places[2] = race_lineups[2][1];
        places[3] = race_lineups[2][0];
    }
    if (mode == 0) {
        draw_race_signup_slots();
        copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 354, race_hard_banner, 272, 20);
        draw_bitmap_text(small_font_white, notice_font_widths, "Hard Race Results", 86 * 640 + 400);
        draw_race_result_rows(4, places);
    }
    for (item = 0; item < 3; ++item) {
        if (mode == 0 && player_profiles[places[item]].damage != 100) {
            if (places[item] == current_profile && result_current_disqualified == 1)
                break;
            copy_menu_frame_pixels(menu_screen_buffer + (87 + 19 * places[item]) * 640 + 217,
                                    points_hard_label, 42, 18);
        }
        switch (item) {
        case 0:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                player_profiles[places[item]].points += 10;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+10",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        case 1:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                player_profiles[places[item]].points += 7;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+7",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        case 2:
            if (player_profiles[places[item]].damage != 100
                    && (places[item] != current_profile || result_current_disqualified != 1)) {
                player_profiles[places[item]].points += 4;
                draw_bitmap_text(medium_font_graphic, record_font_widths, "+4",
                                 (89 + 19 * places[item]) * 640 + 230);
            }
            break;
        }
    }
    if (mode == 0) {
        for (item = 0; item < 256; ++item)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[item][2], 100 << 16) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[item][1], 100 << 16) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[item][0], 100 << 16) + 32768) >> 16),
                (unsigned char)item);
        present_title_buffer();
    }
}

void draw_race_statistics(void)
{
    char seconds[20], minutes[20], number[20], hundredths[20], text[80];
    int x;
    memcpy(menu_screen_buffer, menu_background, 307200);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 300, rank_column_graphic, 54, 386);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 354, results_panel_graphic, 272, 386);
    x = 526;
    if (multiplayer_enabled) {
        copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 10, results_panel_graphic, 272, 386);
        strcpy(text, "Status after ");
        itoa(player_profiles[current_profile].races, number, 10);
        strcat(text, number);
        strcat(text, " race(s)");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 452 * 640 + 46);
    }
    if (multiplayer_enabled)
        draw_bitmap_text(small_font_white, notice_font_widths, "Multiplayer Ranking", 86 * 640 + 56);
    if (split_screen_active) {
        int hdr_x;
        snprintf(text, sizeof(text), "%s's Statistics:", player_profiles[current_profile].name);
        hdr_x = 490 - measure_help_text(text) / 2;
        if (hdr_x < 358)
            hdr_x = 358;
        draw_bitmap_text(small_font_white, notice_font_widths, text, 86 * 640 + hdr_x);
    } else {
        draw_bitmap_text(small_font_white, notice_font_widths, "Your Statistics:", 86 * 640 + 416);
    }
    itoa(player_profiles[current_profile].rank, number, 10);
    strcat(number, ".");
    strcpy(text, "Position");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 115 * 640 + 360);
    strcpy(text, ": ");
    strcat(text, number);
    draw_bitmap_text(small_font_white, notice_font_widths, text, 115 * 640 + x);
    itoa(player_profiles[current_profile].wins, number, 10);
    strcpy(text, "Races won");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 138 * 640 + 360);
    strcpy(text, ": ");
    strcat(text, number);
    draw_bitmap_text(small_font_white, notice_font_widths, text, 138 * 640 + x);
    itoa(player_profiles[current_profile].races, number, 10);
    strcpy(text, "Total races");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 161 * 640 + 360);
    strcpy(text, ": ");
    strcat(text, number);
    if (multiplayer_enabled) {
        strcat(text, " / ");
        itoa(selected_track_count, number, 10);
        strcat(text, number);
    }
    draw_bitmap_text(small_font_white, notice_font_widths, text, 161 * 640 + x);
    itoa(player_profiles[current_profile].total_income, number, 10);
    strcpy(text, "Total income");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 184 * 640 + 360);
    strcpy(text, ": $");
    strcat(text, number);
    draw_bitmap_text(small_font_white, notice_font_widths, text, 184 * 640 + x);
    itoa(player_profiles[current_profile].money, number, 10);
    strcpy(text, "Total money");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 207 * 640 + 360);
    strcpy(text, ": $");
    strcat(text, number);
    draw_bitmap_text(small_font_white, notice_font_widths, text, 207 * 640 + x);
    if (race_exit_requested > 0) {
        strcpy(text, track_names[race_track_choices[result_race_class]]);
        if (multiplayer_enabled)
            strcpy(text, track_names[multiplayer_race_tracks[network_track_index]]);
        if (!multiplayer_enabled && result_race_class == 0)
            strcat(text, " easy race:");
        if (!multiplayer_enabled && result_race_class == 1)
            strcat(text, " medium race:");
        if (!multiplayer_enabled && result_race_class == 2)
            strcat(text, " hard race:");
        if (!multiplayer_enabled && result_race_class == 3)
            strcpy(text, "The Arena:");
        if (multiplayer_enabled) {
            itoa(signup_player_count, number, 10);
            strcat(text, " ");
            strcat(text, number);
            strcat(text, "-player race:");
        }
        draw_bitmap_text(small_font_white, notice_font_widths, text, 247 * 640 + 360);
        itoa(race_exit_requested, number, 10);
        strcat(number, ".");
        strcpy(text, "Placing");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 270 * 640 + 360);
        strcpy(text, ": ");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 270 * 640 + x);
        itoa(race_cash_award, number, 10);
        strcpy(text, "Race income");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 293 * 640 + 360);
        strcpy(text, ": $");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 293 * 640 + x);
        itoa(race_bonus_award, number, 10);
        strcpy(text, "Bonus income");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 316 * 640 + 360);
        strcpy(text, ": $");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 316 * 640 + x);
        itoa(race_cash_award + race_bonus_award, number, 10);
        strcpy(text, "Total race income");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 339 * 640 + 360);
        strcpy(text, ": $");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 339 * 640 + x);
        itoa(race_lap_count, number, 10);
        strcpy(text, "Number of laps");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 362 * 640 + 360);
        strcpy(text, ": ");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 362 * 640 + x);
        itoa(race_lap_minutes, minutes, 10);
        itoa(race_lap_seconds, seconds, 10);
        itoa(race_lap_centiseconds, hundredths, 10);
        if (strlen(minutes) == 1) {
            minutes[1] = minutes[0];
            minutes[0] = '0';
            minutes[2] = 0;
        }
        if (strlen(seconds) == 1) {
            seconds[1] = seconds[0];
            seconds[0] = '0';
            seconds[2] = 0;
        }
        if (strlen(hundredths) == 1) {
            hundredths[1] = hundredths[0];
            hundredths[0] = '0';
            hundredths[2] = 0;
        }
        strcpy(number, minutes);
        strcat(number, ":");
        strcat(number, seconds);
        strcat(number, ".");
        strcat(number, hundredths);
        strcpy(text, "Race time");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 385 * 640 + 360);
        strcpy(text, ": ");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 385 * 640 + x);
        if (race_best_lap_minutes * 6000 + race_best_lap_seconds * 100 + race_best_lap_centiseconds
                < default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].minutes * 6000 + default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].seconds * 100 + default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].hundredths
                && race_best_lap_minutes + race_best_lap_seconds + race_best_lap_centiseconds != 0) {
            strcpy(default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].name, player_profiles[current_profile].name);
            strupr(default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].name);
            default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].minutes = race_best_lap_minutes;
            default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].seconds = race_best_lap_seconds;
            default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].hundredths = race_best_lap_centiseconds;
        }
        if (default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].minutes + default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].seconds + default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].hundredths == 0
                && race_best_lap_minutes * 6000 + race_best_lap_seconds * 100 + race_best_lap_centiseconds > 0) {
            strcpy(default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].name, player_profiles[current_profile].name);
            strupr(default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].name);
            default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].minutes = race_best_lap_minutes;
            default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].seconds = race_best_lap_seconds;
            default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].hundredths = race_best_lap_centiseconds;
        }
        itoa(race_best_lap_minutes, minutes, 10);
        itoa(race_best_lap_seconds, seconds, 10);
        itoa(race_best_lap_centiseconds, hundredths, 10);
        if (strlen(minutes) == 1) {
            minutes[1] = minutes[0];
            minutes[0] = '0';
            minutes[2] = 0;
        }
        if (strlen(seconds) == 1) {
            seconds[1] = seconds[0];
            seconds[0] = '0';
            seconds[2] = 0;
        }
        if (strlen(hundredths) == 1) {
            hundredths[1] = hundredths[0];
            hundredths[0] = '0';
            hundredths[2] = 0;
        }
        strcpy(number, minutes);
        strcat(number, ":");
        strcat(number, seconds);
        strcat(number, ".");
        strcat(number, hundredths);
        strcpy(text, "Best lap");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 408 * 640 + 360);
        strcpy(text, ": ");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 408 * 640 + x);
        itoa(default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].minutes, minutes, 10);
        itoa(default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].seconds, seconds, 10);
        itoa(default_lap_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].hundredths, hundredths, 10);
        if (strlen(minutes) == 1) {
            minutes[1] = minutes[0];
            minutes[0] = '0';
            minutes[2] = 0;
        }
        if (strlen(seconds) == 1) {
            seconds[1] = seconds[0];
            seconds[0] = '0';
            seconds[2] = 0;
        }
        if (strlen(hundredths) == 1) {
            hundredths[1] = hundredths[0];
            hundredths[0] = '0';
            hundredths[2] = 0;
        }
        strcpy(number, minutes);
        strcat(number, ":");
        strcat(number, seconds);
        strcat(number, ".");
        strcat(number, hundredths);
        strcpy(text, "Best lap ever");
        draw_bitmap_text(small_font_white, notice_font_widths, text, 431 * 640 + 360);
        strcpy(text, ": ");
        strcat(text, number);
        draw_bitmap_text(small_font_white, notice_font_widths, text, 431 * 640 + x);
    }
    race_exit_requested = 0;
}
int measure_record_text(const char *text);
void draw_statistics_rows(int count)
{
    char text[20];
    int row;
    for (row = 0; row < count; ++row) {
        if (row != current_profile) {
            copy_menu_frame_pixels((menu_screen_buffer + (87 + row * 19) * 640) + 29, rank_header_rank, 31, 18);
            copy_menu_frame_pixels((menu_screen_buffer + (87 + row * 19) * 640) + 61, rank_header_name, 101, 18);
            copy_menu_frame_pixels((menu_screen_buffer + (87 + row * 19) * 640) + 163, rank_header_points, 53, 18);
        } else {
            copy_menu_frame_pixels((menu_screen_buffer + (87 + row * 19) * 640) + 29, podium_header_rank, 31, 18);
            copy_menu_frame_pixels((menu_screen_buffer + (87 + row * 19) * 640) + 61, podium_header_name, 101, 18);
            copy_menu_frame_pixels((menu_screen_buffer + (87 + row * 19) * 640) + 163, podium_header_points, 53, 18);
        }
        itoa(player_profiles[row].rank, text, 10);
        strcat(text, ".");
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (90 + row * 19) * 640 + 62 - measure_record_text(text));
        strcpy(text, player_profiles[row].name);
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (89 + row * 19) * 640 + 66);
        itoa(player_profiles[row].points, text, 10);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (89 + row * 19) * 640 + 200 - measure_record_text(text));
    }

    

    

    

    

    
}
void draw_race_result_rows(int count, unsigned char *profiles)
{
    char text[20];
    unsigned char places[4];
    int y0;
    unsigned char *color;
    int gap;
    int i;
    memcpy(places, profiles, 4);
    i = count * 79;
    gap = (350 - i) / (count + 1);
    y0 = gap + 108;
    gap += 79;
    for (i = 0; i < count; ++i) {
        itoa(player_profiles[places[i]].rank, text, 10);
        strcat(text, ".");
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (y0 + 52 + i * gap) * 640 + 420 - measure_record_text(text));
        strcpy(text, player_profiles[(places[i])].name);
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (y0 + 57 + i * gap) * 640 + 495);
        copy_menu_frame_words(menu_screen_buffer + (y0 + 3 + i * gap) * 640 + 422,
                              driver_portraits[player_profiles[places[i]].portrait],
                              64, 64);
        color = menu_screen_buffer + (y0 + i * gap) * 640 + 490;
        copy_menu_frame_words(color,
                              car_results_graphic + player_profiles[places[i]].car_model * 20800 + i * 5200,
                              100, 52);
    }
    prepare_profile_menu_palette();
    if (places[0] == current_profile || multiplayer_enabled)
        color = copper_palette + player_profiles[places[0]].car_color * 3;
    else
        color = car_color_palette + player_profiles[places[0]].car_color * 3;
    build_result_palette_ramp(0x40, color[0], color[1], color[2]);
    {
        int p1 = places[1];
        if (p1 == current_profile || multiplayer_enabled)
            color = copper_palette + player_profiles[places[1]].car_color * 3;
        else
            color = car_color_palette + player_profiles[p1].car_color * 3;
    }
    build_result_palette_ramp(0x50, color[0], color[1], color[2]);
    if (places[2] == current_profile || (multiplayer_enabled && signup_player_count > 2))
        color = copper_palette + player_profiles[places[2]].car_color * 3;
    else
        color = car_color_palette + player_profiles[places[2]].car_color * 3;
    build_result_palette_ramp(0xe0, color[0], color[1], color[2]);
    if (places[3] == current_profile || (multiplayer_enabled && signup_player_count > 3))
        color = copper_palette + player_profiles[places[3]].car_color * 3;
    else
        color = car_color_palette + player_profiles[places[3]].car_color * 3;
    build_result_palette_ramp(0xf0, color[0], color[1], color[2]);
}

void restore_menu_footer(void)
{
    int source, destination;

    for (destination = 453 * 640, source = 369 * 272; source != 386 * 272;
         source += 272, destination += 640) {
        memcpy(menu_screen_buffer + destination + 354, results_panel_graphic + source, 272);
    }
}

void blink_continue_prompt(void)
{
    char prompt[48];
    ++continue_prompt_frame;
    if (continue_prompt_frame == 30) {
        format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
        restore_menu_footer();
        draw_bitmap_text(small_font_yellow, notice_font_widths, prompt, 289646);
        present_menu_rectangle(289634, menu_screen_buffer + 289634,
                               270, 16);
    }
    if (continue_prompt_frame == 30 * 2) {
        format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
        restore_menu_footer();
        draw_bitmap_text(small_font_white, notice_font_widths, prompt, 289646);
        present_menu_rectangle(289634, menu_screen_buffer + 289634,
                               270, 16);
        continue_prompt_frame = 0;
    }
}

void draw_panel_strip(void)
{
    int row;
    for (row = 0; row < 20; ++row) {
        memcpy(menu_screen_buffer + (100 + row) * 640 + 264,
               race_panel_buffer + row * 360, 360);
    }
}

void blink_waiting_prompt(void)
{
    ++waiting_prompt_frame;
    if (waiting_prompt_frame == 15) {
        draw_panel_strip();
        draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for other players...", 66238);
        present_menu_rectangle(64264, menu_screen_buffer + 64264,
                               360, 20);
    }
    if (waiting_prompt_frame == 15 * 2) {
        draw_panel_strip();
        draw_bitmap_text(small_font_yellow, notice_font_widths, "Waiting for other players...", 66238);
        present_menu_rectangle(64264, menu_screen_buffer + 64264,
                               360, 20);
        waiting_prompt_frame = 0;
    }
}
