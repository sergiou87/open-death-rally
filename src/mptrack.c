#include "drally.h"
#include "controls.h"
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "blit.h"
#include "network.h"
#include "profile.h"
#include "race.h"
#include "fixed.h"
#include "palette.h"
#include "soundcfg.h"
#include "missions.h"
#include "loans.h"
#include "racerun.h"

void load_race_menu_graphics(void)
{
    bad_title_graphic = allocate_memory(0x1b80);
    bad_snapshot_graphic = allocate_memory(0xe400);
    escape_box_graphic = allocate_memory(0x2eb8);
    signup_line_graphic = allocate_memory(0x110);
    prep_footer_graphic = allocate_memory(0x8700);
    race_panel_buffer = allocate_memory(0x18150);
    prep_window_graphic = allocate_memory(0xf0d2);
    bpa_read("MENU.BPA", archive_scratch, "badtit.bpk");
    bpk_decode(bad_title_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "badsnap.bpk");
    bpk_decode(bad_snapshot_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "escbox.bpk");
    bpk_decode(escape_box_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "prep4.bpk");
    bpk_decode(prep_footer_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "signline.bpk");
    bpk_decode(signup_line_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "prepw1.bpk");
    bpk_decode(prep_window_graphic, archive_scratch);
}

void release_race_buffers(void)
{
    free_memory(bad_title_graphic);
    free_memory(bad_snapshot_graphic);
    free_memory(escape_box_graphic);
    free_memory(signup_line_graphic);
    free_memory(prep_footer_graphic);
    free_memory(race_panel_buffer);
    free_memory(prep_window_graphic);
}

char track_description_lines[18][4][40] = {
    {"}Suburbia,", "{Number of laps: 5", "{Difficulty: Easy", ""},
    {"}Downtown,", "{Number of laps: 5", "{Difficulty: Hard", ""},
    {"}Utopia,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Rock Zone,", "{Number of laps: 5", "{Difficulty: Hard", ""},
    {"}Snake Alley,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Oasis,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Velodrome,", "{Number of laps: 5", "{Difficulty: Easy", ""},
    {"}Holocaust,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Bogota,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}West End,", "{Number of laps: 5", "{Difficulty: Easy", ""},
    {"}Newark,", "{Number of laps: 5", "{Difficulty: Hard", ""},
    {"}Complex,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Hell Mountain,", "{Number of laps: 5", "{Difficulty: Hard", ""},
    {"}Desert Run,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Palm Side,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Eidolon,", "{Number of laps: 5", "{Difficulty: Easy", ""},
    {"}Toxic Dump,", "{Number of laps: 5", "{Difficulty: Medium", ""},
    {"}Borneo,", "{Number of laps: 5", "{Difficulty: Medium", ""}
};

char clear_track_lines[4][40] = {"[Clear your latest track", "[selection!", "", ""};
char accept_tracks_lines[4][40] = {"[Accept the current track", "[selection!", "", ""};

#define DRAW_TRACK_ROWS(lines) do { \
    draw_menu_text((lines)[0], 124 * 640 + 218); \
    draw_menu_text((lines)[1], 140 * 640 + 218); \
    draw_menu_text((lines)[2], 156 * 640 + 218); \
    draw_menu_text((lines)[3], 172 * 640 + 218); \
} while (0)

void show_track_description(void)
{
    char number[20];
    char message[80];

    itoa(selected_track_count, number, 10);
    draw_menu_box(208, 114, 300, 109, 1);
    if (track_selection_cursor < 18) {
        DRAW_TRACK_ROWS(track_description_lines[track_selection_order[track_selection_cursor]]);
    } else if (track_selection_cursor == 18) {
        DRAW_TRACK_ROWS(clear_track_lines);
    } else {
        DRAW_TRACK_ROWS(accept_tracks_lines);
    }
    strcpy(message, "[Total tracks selected: ");
    strcat(message, number);
    draw_menu_text(message, 188 * 640 + 218);
}

#define COPY_RECTANGLE(d,s,w,h) do { destination=(d); source=(s); copy_menu_frame_words(destination, source, (w), (h)); } while (0)

void choose_multiplayer_tracks(void)
{
    int item, row, done, key;
    unsigned char *destination, *source;

    track_selection_cursor = 0;
    memcpy(menu_transition_buffer, menu_background, 640 * 480);
    menu_screen_buffer = menu_transition_buffer;
    restore_menu_panel(0, 371, 639, 109);
    if (multiplayer_enabled) {
        draw_bitmap_text(small_font_yellow, notice_font_widths,
                         "press   to enter chat mode", 365 * 640 + 35);
        draw_bitmap_text(small_font_white, notice_font_widths, "F1", 365 * 640 + 89);
    }
    draw_lower_menu_items();
    memcpy(menu_screen_buffer + 96 * 640, menu_background + 96 * 640, 267 * 640);
    draw_shop_profile();
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640, track_select_header, 640, 16);
    COPY_RECTANGLE(menu_screen_buffer + 120 * 640 + 32,
                          track_snapshots[track_selection_order[track_selection_cursor]], 128, 98);
    COPY_RECTANGLE(menu_screen_buffer + 134 * 640 + 16, track_arrows_graphic, 16, 84);
    COPY_RECTANGLE(menu_screen_buffer + 134 * 640 + 160, track_arrows_graphic + 1344, 16, 84);
    draw_menu_border(7, 110, 178, 117);
    show_track_description();
    for (item = 0; item < selected_track_count; ++item)
        COPY_RECTANGLE(menu_screen_buffer + multiplayer_track_offsets[item],
                              track_snapshots[selected_tracks[item]], 128, 98);
    menu_screen_buffer = menu_primary_buffer;
    done = 0;
    reveal_tall_menu_background(0);
    present_menu_buffer();
    do {
        update_menu_frame();
        key = read_key();
        switch (key) {
        case 0x3b:
            if (multiplayer_enabled)
                show_menu_chat();
            break;
        case 0x4b:
        case 0xcb:
            if (track_selection_cursor > 0)
                --track_selection_cursor;
            else
                track_selection_cursor = 19;
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            COPY_RECTANGLE(menu_screen_buffer + 134 * 640 + 16,
                                  track_arrows_graphic + 2688, 16, 84);
            if (track_selection_cursor == 18)
                COPY_RECTANGLE(menu_screen_buffer + 120 * 640 + 32,
                                      track_clear_snapshot, 128, 98);
            if (track_selection_cursor == 19)
                COPY_RECTANGLE(menu_screen_buffer + 120 * 640 + 32,
                                      track_accept_snapshot, 128, 98);
            if (track_selection_cursor < 18)
                COPY_RECTANGLE(menu_screen_buffer + 120 * 640 + 32,
                                      track_snapshots[track_selection_order[track_selection_cursor]],
                                      128, 98);
            show_track_description();
            present_menu_buffer();
            for (item = 0; item < 8; ++item)
                update_menu_frame();
            COPY_RECTANGLE(menu_screen_buffer + 134 * 640 + 16,
                                  track_arrows_graphic, 16, 84);
            present_menu_buffer();
            break;
        case 0x4d:
        case 0xcd:
            if (track_selection_cursor < 19)
                ++track_selection_cursor;
            else
                track_selection_cursor = 0;
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            COPY_RECTANGLE(menu_screen_buffer + 134 * 640 + 160,
                                  track_arrows_graphic + 4032, 16, 84);
            if (track_selection_cursor == 18)
                COPY_RECTANGLE(menu_screen_buffer + 120 * 640 + 32,
                                      track_clear_snapshot, 128, 98);
            if (track_selection_cursor == 19)
                COPY_RECTANGLE(menu_screen_buffer + 120 * 640 + 32,
                                      track_accept_snapshot, 128, 98);
            if (track_selection_cursor < 18)
                {
                    source = track_snapshots[track_selection_order[track_selection_cursor]];
                    destination = menu_screen_buffer + 120 * 640 + 32;
                    copy_menu_frame_words(destination, source, 128, 98);
                }
            show_track_description();
            present_menu_buffer();
            for (item = 0; item < 8; ++item)
                update_menu_frame();
            COPY_RECTANGLE(menu_screen_buffer + 134 * 640 + 160,
                                  track_arrows_graphic + 1344, 16, 84);
            present_menu_buffer();
            break;
        case 0x1c:
        case 0x9c:
            play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
            if (track_selection_cursor == 18) {
                if (selected_track_count > 0) {
                    selected_tracks[selected_track_count] = 0;
                    if (selected_track_count > 0)
                        --selected_track_count;
                    for (row = 230; row < 365; ++row)
                        memcpy(menu_screen_buffer + row * 640, menu_background + row * 640, 515);
                    for (item = 0; item < selected_track_count; ++item)
                        COPY_RECTANGLE(menu_screen_buffer + multiplayer_track_offsets[item],
                                              track_snapshots[selected_tracks[item]], 128, 98);
                } else
                    play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
            }
            if (track_selection_cursor == 19)
                done = -1;
            if (track_selection_cursor < 18) {
                if (selected_track_count < 9) {
                    COPY_RECTANGLE(menu_screen_buffer + multiplayer_track_offsets[selected_track_count],
                                          track_snapshots[track_selection_order[track_selection_cursor]],
                                          128, 98);
                    selected_tracks[selected_track_count++] = track_selection_order[track_selection_cursor];
                } else
                    done = -2;
            }
            show_track_description();
            present_menu_buffer();
            break;
        case 1:
            done = -1;
            break;
        }
    } while (done == 0);
    if (selected_track_count == 0) {
        selected_tracks[selected_track_count] = 0;
        ++selected_track_count;
    }
    memcpy(menu_transition_buffer, menu_background, 640 * 480);
    menu_screen_buffer = menu_transition_buffer;
    restore_menu_panel(0, 371, 639, 109);
    if (multiplayer_enabled) {
        draw_bitmap_text(small_font_yellow, notice_font_widths,
                         "press   to enter chat mode", 365 * 640 + 35);
        draw_bitmap_text(small_font_white, notice_font_widths, "F1", 365 * 640 + 89);
    }
    draw_lower_menu_items();
}

void add_random_race_signup(int chance)
{
    char text[80];
    char number[20];
    int race, tries, profile;

    if (rand() % chance == 0) {
        tries = 0;
        do {
            race = rand() % 3;
            ++tries;
        } while (race_signup_counts[race] > 3 && tries < 50);
        if (tries < 50) {
            do {
                if (race == 0) {
                    tries = 0;
                    do {
                        profile = rand() % 20;
                        ++tries;
                    } while (player_profiles[profile].car_model != 0 &&
                             player_profiles[profile].car_model != 1 &&
                             player_profiles[profile].car_model != 2 &&
                             tries < 100);
                }
                if (race == 1) {
                    tries = 0;
                    do {
                        profile = rand() % 20;
                        ++tries;
                        if (player_profiles[current_profile].car_model >= 0 &&
                            player_profiles[current_profile].car_model <= 2 &&
                            player_profiles[profile].car_model >= 1 &&
                            player_profiles[profile].car_model <= 3)
                            break;
                        if (player_profiles[current_profile].car_model >= 3 &&
                            player_profiles[current_profile].car_model <= 5 &&
                            player_profiles[profile].car_model >= 2 &&
                            player_profiles[profile].car_model <= 4)
                            break;
                    } while (tries < 100);
                }
                if (race == 2) {
                    tries = 0;
                    do {
                        profile = rand() % 20;
                        ++tries;
                    } while (player_profiles[profile].car_model != 3 &&
                             player_profiles[profile].car_model != 4 &&
                             player_profiles[profile].car_model != 5 &&
                             tries < 100);
                }
            } while (race_profile_used[profile] == 1);
            race_profile_used[profile] = 1;
            race_lineups[race][race_signup_counts[race]] = profile;
            ++race_signup_counts[race];
            itoa(player_profiles[profile].rank, number, 10);
            strcpy(text, "");
            if (strlen(number) < 2)
                strcat(text, " ");
            strcat(text, number);
            strcat(text, ".");
            strcat(text, player_profiles[profile].name);
            draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                             (256 + 18 * race_signup_counts[race]) * 640 +
                             race * 160 + 34);
            present_menu_buffer();
        }
    }
}

void sort_player_profiles(int first, int last)
{
    struct { int first, last; } bounds;
    int left, pivot, peer, right;
    bounds.last = last;
    bounds.first = first;
    for (;;) {
        left = bounds.first;
        right = bounds.last;
        pivot = player_profiles[(bounds.first + bounds.last) / 2].points;
        do {
            while (pivot > player_profiles[left].points)
                ++left;
            while (pivot < player_profiles[right].points)
                --right;
            if (left <= right) {
                if (left == current_profile)
                    current_profile = right;
                else if (current_profile == right)
                    current_profile = left;
                memcpy(&profile_swap_buffer, &player_profiles[left], sizeof(profile_swap_buffer));
                memcpy(&player_profiles[left], &player_profiles[right], sizeof(profile_swap_buffer));
                memcpy(&player_profiles[right], &profile_swap_buffer, sizeof(profile_swap_buffer));
                if (multiplayer_enabled) {
                    for (peer = 0; peer < 4; ++peer) {
                        if (race_network_order[peer] == left)
                            race_network_order[peer] = right;
                        else if (race_network_order[peer] == right)
                            race_network_order[peer] = left;
                    }
                    memcpy(&profile_swap_buffer, &race_states[left], sizeof(race_states[0]));
                    memcpy(&race_states[left], &race_states[right], sizeof(race_states[0]));
                    memcpy(&race_states[right], &profile_swap_buffer, sizeof(race_states[0]));
                }
                ++left;
                --right;
            }
        } while (left < right);
        if (bounds.first < right)
            sort_player_profiles(bounds.first, right);
        if (left >= bounds.last)
            break;
        bounds.first = left;
    }
}

void rank_player_profiles(int count)
{
    struct PlayerProfile *copy;
    int index;
    struct PlayerProfile *multiplayer_copy;
    int current;
    int multiplayer_index;

    copy = allocate_memory(20 * sizeof(*copy));
    memcpy(copy, player_profiles, 20 * sizeof(*copy));
    for (index = 0; index < count; index++) {
        memcpy(&player_profiles[index], &copy[count - 1 - index], sizeof(*copy));
    }
    free_memory(copy);
    current = current_profile;
    current_profile = count - 1 - current;
    for (current = 0; current < count; ++current) {
        if (player_profiles[current].points == player_profiles[current - 1].points
            && current > 0) {
            player_profiles[current].rank = player_profiles[current - 1].rank;
        } else {
            player_profiles[current].rank = current + 1;
        }
    }
    if (multiplayer_enabled) {
        multiplayer_copy = allocate_memory(20 * sizeof(*multiplayer_copy));
        memcpy(multiplayer_copy, player_profiles, 20 * sizeof(*multiplayer_copy));
        for (multiplayer_index = 0; multiplayer_index < count; ++multiplayer_index) {
            memcpy(&player_profiles[multiplayer_index],
                   &multiplayer_copy[count - 1 - multiplayer_index],
                   sizeof(*multiplayer_copy));
        }
        free_memory(multiplayer_copy);
        current = current_profile;
        current_profile = count - 1 - current;
    }
}

void draw_race_offers(void)
{
    unsigned char *dst;
    memcpy(menu_screen_buffer + 367 * 640, menu_background + 367 * 640, 16 * 640);
    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    copy_menu_frame_words(menu_screen_buffer + 128 * 640 + 32,
                           track_snapshots[race_track_choices[0]], 128, 112);
    dst = menu_screen_buffer + 128 * 640 + 192;
    copy_menu_frame_words(dst, track_snapshots[race_track_choices[1]], 128, 112);
    copy_menu_frame_words(menu_screen_buffer + 128 * 640 + 352,
                           track_snapshots[race_track_choices[2]], 128, 112);
    draw_bitmap_text(small_font_white, notice_font_widths, "$750", 224 * 640 + 73);
    draw_bitmap_text(small_font_white, notice_font_widths, "$3000", 224 * 640 + 226);
    draw_bitmap_text(small_font_white, notice_font_widths, "$12000", 224 * 640 + 383);
    draw_menu_box(22, 256, 148, 105, 1);
    draw_menu_box(182, 256, 148, 105, 1);
    draw_menu_box(342, 256, 148, 105, 1);
    copy_menu_frame_pixels(menu_screen_buffer + 80 * 640, enter_name_graphic, 640, 32);
    draw_shop_profile();
}

void show_adversary_challenge(void)
{
    unsigned char used_positions[40];
    int level, scale, volume, color, index, highest_points, position;
    unsigned char key;

    for (color = 176; color < 183; ++color)
        set_palette_bgr(
            (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], 100 << 16) + 32768) >> 16),
            (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], 100 << 16) + 32768) >> 16),
            (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], 100 << 16) + 32768) >> 16),
            (unsigned char)color);
    memcpy(menu_transition_buffer, menu_screen_buffer, 640 * 480);
    menu_screen_buffer = menu_transition_buffer;
    memcpy(menu_screen_buffer + 90 * 640, menu_background + 90 * 640, 273 * 640);
    memcpy(menu_screen_buffer + 367 * 640, menu_background + 367 * 640, 16 * 640);
    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    draw_shop_profile();
    copy_menu_frame_pixels(menu_screen_buffer + 92 * 640 + 40, bad_title_graphic, 440, 16);
    copy_menu_frame_pixels(menu_screen_buffer + 128 * 640 + 176, bad_snapshot_graphic, 256, 228);
    copy_menu_frame_pixels(menu_screen_buffer + 242 * 640 + 28, escape_box_graphic, 115, 104);
    draw_menu_border(170, 120, 268, 244);
    color = 0;
    menu_screen_buffer = menu_primary_buffer;
    wipe_menu_background();
    present_title_buffer();
    key = 0;
    while (color < 480 && key != KEY_ENTER && key != KEY_KP_ENTER && key != KEY_ESC) {
        update_menu_frame();
        ++color;
        key = read_key();
    }
    if (key != KEY_ESC) {
        result_race_class = 3;
        network_profile_index = 1;
        race_bonus_award = 0;
        race_cash_award = 0;
        run_race_sequence(2);
        if (race_exit_requested == 1) {
            menu_item_enabled[0][1] = 1;
            menu_item_enabled[1][1] = 0;
            menu_item_enabled[1][2] = 0;
            menu_item_enabled[1][4] = 0;
            menu_selection[0] = menu_selection[1] = menu_selection[2] = menu_selection[3] = 0;
            strcpy(new_game_label, "Start A New Game");
            strcpy(start_racing_label, "Start Racing");
            reset_menu_state();
            game_menu_ready = 1;
            menu_return_state = 0;
            racing_menu_exit = 1;
            race_exit_requested = 0;
            return;
        }
    } else {
        play_sound_effect(1, 23, 0, menu_sound_volume, message_sound_pitch - 0x1000, MIXER_PAN_CENTER);
        prepare_profile_menu_palette();
        volume = 65500;
        for (level = 100; level >= 0; level -= 2) {
            if (discounted_repairs && shop_market_available)
                set_master_gain(volume);
            wait_for_tick();
            scale = level << 16;
            for (color = 0; color < 256; ++color)
                set_palette_bgr(
                    (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], scale) + 32768) >> 16),
                    (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], scale) + 32768) >> 16),
                    (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], scale) + 32768) >> 16),
                    (unsigned char)color);
            volume -= 1310;
        }
        if (discounted_repairs && shop_market_available) {
            set_music_position(saved_menu_music_position);
            menu_music_resume_pending = 1;
            stop_mixer_channel(1);
        }
        load_default_menu_palette();
        for (color = 0; color < 256; ++color)
            set_palette_bgr(0, 0, 0, (unsigned char)color);
        do {
            add_random_race_signup(1);
        } while (race_signup_counts[0] < 4 || race_signup_counts[1] < 4 || race_signup_counts[2] < 4);
        for (color = 0; color < 4; ++color)
            used_positions[color] = 0;
        for (color = 0; color < 4; ++color) {
            do {
                race_states[color].finish_position = rand() % 4 + 1;
            } while (used_positions[race_states[color].finish_position - 1]);
            used_positions[race_states[color].finish_position - 1] = 1;
        }
        show_statistics_screen(1);
        highest_points = 0;
        for (color = 0; color < 20; ++color) {
            if (highest_points < player_profiles[color].points && color != current_profile)
                highest_points = player_profiles[color].points;
        }
        if (!multiplayer_enabled && highest_points < player_profiles[current_profile].points)
            race_offer_enabled = 0;
        else
            race_offer_enabled = 1;
        race_menu_refresh_pending = 1;
    }
}

void prepare_race_choices(void)
{
    int first = current_profile - 7;
    int index, offset;

    if (first < 0)
        first = 0;
    if (first > 5)
        first = 5;
    offset = 0;
    for (index = 0; index < 14; ++index) {
        if (first + index == current_profile)
            ++offset;
        race_opponent_choices[index] = first + offset;
        ++offset;
    }
    for (index = 0; index < 20; ++index)
        race_profile_used[index] = 0;
    race_profile_used[current_profile] = 1;
    for (index = 0; index < 3; ++index)
        race_signup_counts[index] = 0;
    for (index = 0; index < 3; ++index)
        for (offset = 0; offset < 4; ++offset)
            race_lineups[index][offset] = 0;

    do {
        race_track_choices[0] = track_selection_order[rand() % 5];
        if (rand() % 2 == 0)
            race_track_choices[0] += 9;
    } while (race_track_choices[0] == previous_race_tracks[0]);
    previous_race_tracks[0] = race_track_choices[0];

    do {
        race_track_choices[1] = track_selection_order[2 + rand() % 6];
        if (rand() % 2 == 0)
            race_track_choices[1] += 9;
    } while (race_track_choices[1] == previous_race_tracks[1] ||
             race_track_choices[1] == race_track_choices[0]);
    previous_race_tracks[1] = race_track_choices[1];

    do {
        race_track_choices[2] = track_selection_order[5 + rand() % 4];
        if (rand() % 2 == 0)
            race_track_choices[2] += 9;
    } while (race_track_choices[2] == previous_race_tracks[2] ||
             race_track_choices[2] == race_track_choices[1]);
    previous_race_tracks[2] = race_track_choices[2];
}

void show_race_event_message(int message)
{
    int line;

    memcpy(menu_saved_screen, menu_screen_buffer + 170 * 640, 200 * 640);
    draw_menu_box(33, 182, 580, 145, 1);
    for (line = 0; line < 5; ++line) {
        draw_menu_text(race_event_messages[message][line], 196 * 640 + 60 + line * 16 * 640);
    }
    draw_bitmap_text(small_font_white, notice_font_widths, "Press any key to continue.",
                     295 * 640 + 208);
    present_menu_buffer();
    play_sound_effect(1, 23, 0, menu_sound_volume, message_sound_pitch - 4096, MIXER_PAN_CENTER);
    do {
        update_menu_frame();
    } while (!read_key());
    memcpy(menu_screen_buffer + 170 * 640, menu_saved_screen, 200 * 640);
    present_menu_buffer();
}

extern int hit_target_profile;
extern int mission_offer_chance;
extern char courier_offer_lines[10][80];
extern char hitman_offer_lines[10][80];

void kill_esi(void);
#pragma aux kill_esi = "" modify nomemory exact [esi];
void kill_edi(void);
#pragma aux kill_edi = "" modify nomemory exact [edi];
void use_ebx(int x);
#pragma aux use_ebx = "" parm [ebx] modify nomemory exact [];
void use_ecx(int x);
#pragma aux use_ecx = "" parm [ecx] modify nomemory exact [];
int pass_ebx(int x);
#pragma aux pass_ebx = "" parm [ebx] value [ebx] modify nomemory exact [];

int show_race_event_popup(void)
{
    char text[50];
    char reward[10];
    int choice;
    int shown;
    int tier;
    int x = 33;
    int y = 131;
    int target, frame, r, five;

    if (race_cheat_override)
        return 0;
    shown = 1;
    if (rand() % 100 < mission_offer_chance && discounted_repairs) {
        kill_esi();
        five = 5;
        use_ecx(five);
        mission_offer_chance = five;
        r = pass_ebx(rand() % 100);
        if (r < 50) {
            use_ebx(r);
            use_ecx(five);
            if (five == player_profiles[current_profile].car_model) {
                tier = 1;
                strcpy(reward, "12000");
            }
            if (player_profiles[current_profile].car_model == 4) {
                strcpy(reward, "8000");
                tier = 2;
            }
            if (player_profiles[current_profile].car_model == 3) {
                kill_edi();
                tier = 3;
                strcpy(reward, "6000");
            }
            if (player_profiles[current_profile].car_model == 2) {
                tier = 4;
                strcpy(reward, "4000");
            }
            if (player_profiles[current_profile].car_model == 1) {
                strcpy(reward, "2000");
                tier = 5;
            }
            if (player_profiles[current_profile].car_model == 0) {
                tier = 6;
                strcpy(reward, "1000");
            }
            draw_menu_box(x, y, 482, 230, 1);
            copy_menu_frame_pixels(menu_screen_buffer + (y + 37) * 640 + x + 12, event_dealer_portrait, 104, 128);
            draw_menu_text(courier_offer_lines[0], (y + 37) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[1], (y + 53) * 640 + x + 128);
            strcpy(text, courier_offer_lines[2]);
            strcat(text, reward);
            strcat(text, "{, anyone? You? This is");
            draw_menu_text(text, (y + 69) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[3], (y + 85) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[4], (y + 101) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[5], (y + 117) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[6], (y + 133) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[7], (y + 149) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[8], (y + 165) * 640 + x + 128);
            draw_menu_text(courier_offer_lines[9], (y + 181) * 640 + x + 128);
            present_menu_buffer();
            for (frame = 0; frame < 50; ++frame)
                update_menu_frame();
            play_sound_effect(5, 5, 0, menu_sound_volume, 0x24000, MIXER_PAN_CENTER);
            for (frame = 0; frame < 20; ++frame)
                update_menu_frame();
            choice = 1;
            confirm_menu_action(x + 128, y + 190, 0, &choice);
            if (choice == 1)
                steroid_mission_result = tier;
        } else {
            use_ebx(r);
            use_ecx(five);
            if (five == player_profiles[current_profile].car_model) {
                strcpy(reward, "6000");
                tier = 1;
            }
            if (player_profiles[current_profile].car_model == 4) {
                tier = 2;
                strcpy(reward, "4000");
            }
            if (player_profiles[current_profile].car_model == 3) {
                tier = 3;
                strcpy(reward, "3000");
            }
            if (player_profiles[current_profile].car_model == 2) {
                strcpy(reward, "2000");
                tier = 4;
            }
            if (player_profiles[current_profile].car_model == 1) {
                tier = 5;
                strcpy(reward, "1000");
            }
            if (player_profiles[current_profile].car_model == 0) {
                strcpy(reward, "500");
                tier = 6;
            }
            draw_menu_box(x, y, 482, 230, 1);
            copy_menu_frame_pixels(menu_screen_buffer + (y + 37) * 640 + x + 12, event_sabotage_portrait, 104, 128);
            draw_menu_text(hitman_offer_lines[0], (y + 37) * 640 + x + 128);
            draw_menu_text(hitman_offer_lines[1], (y + 53) * 640 + x + 128);
            draw_menu_text(hitman_offer_lines[2], (y + 69) * 640 + x + 128);
            draw_menu_text(hitman_offer_lines[3], (y + 85) * 640 + x + 128);
            draw_menu_text(hitman_offer_lines[4], (y + 101) * 640 + x + 128);
            do {
                target = rand() % 4;
            } while (race_lineups[result_race_class][target] == current_profile);
            strcpy(text, hitman_offer_lines[5]);
            strcat(text, player_profiles[race_lineups[result_race_class][target]].name);
            strcat(text, " won't reach the");
            draw_menu_text(text, (y + 117) * 640 + x + 128);
            draw_menu_text(hitman_offer_lines[6], (y + 133) * 640 + x + 128);
            strcpy(text, hitman_offer_lines[7]);
            strcat(text, reward);
            strcat(text, ".");
            draw_menu_text(text, (y + 149) * 640 + x + 128);
            draw_menu_text(hitman_offer_lines[8], (y + 165) * 640 + x + 128);
            draw_menu_text(hitman_offer_lines[9], (y + 181) * 640 + x + 128);
            present_menu_buffer();
            for (frame = 0; frame < 50; ++frame)
                update_menu_frame();
            play_sound_effect(5, 5, 0, menu_sound_volume, 0x24000, MIXER_PAN_CENTER);
            for (frame = 0; frame < 20; ++frame)
                update_menu_frame();
            choice = 1;
            confirm_menu_action(x + 128, y + 190, 0, &choice);
            if (choice == 1) {
                hit_mission_result = tier;
                hit_target_profile = race_lineups[result_race_class][target];
                strcpy(hit_target_name, player_profiles[hit_target_profile].name);
            }
        }
        stop_mixer_channel(5);
    } else {
        if (mission_offer_chance < 97)
            mission_offer_chance += 2;
        shown = 0;
    }
    return shown;
}

int show_sabotage_result(void)
{
    char text[50], name[15], amount[10];
    unsigned char ranks[40], lineup[4];
    int x = 45, y = 165, result, highest, slot, player, rank, damage;

    lineup[0] = race_lineups[result_race_class][0];
    lineup[1] = race_lineups[result_race_class][1];
    lineup[2] = race_lineups[result_race_class][2];
    lineup[3] = race_lineups[result_race_class][3];
    for (player = 0; player < 20; ++player)
        if (player != current_profile && multiplayer_enabled == 0)
            player_profiles[player].damage = 0;
    if (race_cheat_override)
        return 0;
    result = 1;
    highest = 0;
    for (slot = 0; slot < 20; ++slot)
        if (highest < player_profiles[slot].points && slot != current_profile)
            highest = player_profiles[slot].points;
    if (!multiplayer_enabled &&
        highest >= player_profiles[current_profile].points &&
        discounted_repairs &&
        player_profiles[current_profile].market_items[3] == 1) {
        for (player = 0; player < 4; ++player)
            ranks[player] = player_profiles[lineup[player]].rank;
        rank = ranks[0];
        if (rank == player_profiles[current_profile].rank)
            rank = ranks[1];
        for (player = 0; player < 4; ++player)
            if (ranks[player] < rank &&
                ranks[player] != player_profiles[current_profile].rank)
                rank = ranks[player];
        slot = 0;
        while (rank != player_profiles[lineup[slot]].rank)
            ++slot;
        srand(*(int *)0x46c);
        damage = rand() % 25 + 25;
        player_profiles[lineup[slot]].damage = damage;
        itoa(damage, amount, 10);
        strcpy(name, player_profiles[lineup[slot]].name);
        draw_menu_box(x, y, 458, 195, 1);
        draw_menu_text(loan_result_lines[0], (y + 40) * 640 + x + 56);
        strcpy(text, loan_result_lines[1]);
        strcat(text, amount);
        strcat(text, "% worth! Sabotage says that");
        draw_menu_text(text, (y + 56) * 640 + x + 56);
        strcpy(text, loan_result_lines[2]);
        strcat(text, name);
        strcat(text, " is going down{ and staying");
        draw_menu_text(text, (y + 72) * 640 + x + 56);
        draw_menu_text(loan_result_lines[3], (y + 88) * 640 + x + 56);
        draw_menu_text(loan_result_lines[4], (y + 104) * 640 + x + 56);
        draw_menu_text(loan_result_lines[5], (y + 115) * 640 + x + 56);
        draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 150) * 640 + 192);
        present_menu_buffer();
        wait_for_confirmation();
    } else {
        result = 0;
    }
    return result;
}

void show_racing_help(void);
void show_race_event_message(int index);
int show_race_event_popup(void);
void run_race_sequence(int count);
void show_statistics_screen(int mode);
void wipe_menu_background(void);

#define WRITE_COLOR \
    set_palette_bgr( \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][2], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][1], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][0], gain) + 32768) >> 16), \
        (unsigned char)i)

/* Zero-byte N_TEMP ShellSort tie-break guide for Watcom 10.6 (i @ 0x5c, volume @ 0x60). */
double gen_u8(void);
#pragma aux gen_u8 = "" value [8087] modify nomemory exact [8087];
void use_u8(double x);
#pragma aux use_u8 = "" parm [8087] modify nomemory exact [8087];
#define U8() use_u8(gen_u8())

void run_singleplayer_signup(void)
{
    char text[60];
    unsigned char num[20];
    unsigned char name[12];
    int i;
    int volume;
    int done;
    int gain;
    int fade;

    result_race_class = -1;
    prepare_race_choices();
    gain = 100 << 16;
    for (i = 176; i < 183; ++i)
        WRITE_COLOR;
    memcpy(menu_transition_buffer, menu_background, 307200);
    menu_screen_buffer = menu_transition_buffer;
    memcpy(menu_screen_buffer + 103 * 640, menu_background + 103 * 640, 260 * 640);
    draw_race_offers();
    if (!menu_selection[0])
        draw_menu_border(selected_race_class * 160 + 22, 118, 148, 132);
    if (menu_selection[0])
        show_racing_help();
    menu_screen_buffer = menu_primary_buffer;
    wipe_menu_background();
    present_title_buffer();
    if (menu_selection[0]) {
        wait_for_confirmation();
        memcpy(menu_screen_buffer + 103 * 640, menu_background + 103 * 640, 260 * 640);
        draw_race_offers();
        draw_menu_border(selected_race_class * 160 + 22, 118, 148, 132);
        present_menu_buffer();
    }
    done = 0;
    do {
        update_menu_frame();
        update_menu_frame();
        add_random_race_signup(75);
        switch (read_key()) {
        case 0x4b:
        case 0xcb:
            if (selected_race_class > 0) {
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                restore_menu_border(selected_race_class * 160 + 22, 118, 148, 132);
                --selected_race_class;
                draw_menu_border(selected_race_class * 160 + 22, 118, 148, 132);
                present_menu_buffer();
            }
            break;
        case 0x4d:
        case 0xcd:
            if (selected_race_class < 2) {
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                restore_menu_border(selected_race_class * 160 + 22, 118, 148, 132);
                ++selected_race_class;
                draw_menu_border(selected_race_class * 160 + 22, 118, 148, 132);
                present_menu_buffer();
            }
            break;
        case 0x1c:
        case 0x9c:
            if (selected_race_class == 1 && menu_selection[2] == 1 &&
                player_profiles[current_profile].car_model < 2) {
                show_race_event_message(0);
                menu_selection[2] = 0;
            } else if (selected_race_class == 2 && menu_selection[3] == 1 &&
                       player_profiles[current_profile].car_model < 4) {
                show_race_event_message(1);
                menu_selection[3] = 0;
            } else if (race_signup_counts[selected_race_class] < 4) {
                int sabotage, event, cls;
                play_sound_effect(1, 21, 0, menu_sound_volume, sound_effect_pitches[22], MIXER_PAN_CENTER);
                copy_menu_frame_pixels(
                    menu_screen_buffer + (262 + 18 * (race_signup_counts[selected_race_class] + 1)) * 640 +
                    selected_race_class * 160 + 27,
                    signup_line_graphic, 136, 2);
                itoa(player_profiles[current_profile].rank, (char *)num, 10);
                strcpy(text, "");
                if (strlen((char *)num) < 2)
                    strcat(text, " ");
                strcat(text, (char *)num);
                strcat(text, ".");
                strcpy((char *)name, player_profiles[current_profile].name);
                strupr((char *)name);
                strcat(text, (char *)name);
                draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                                 (256 + 18 * (race_signup_counts[selected_race_class] + 1)) * 640 +
                                 selected_race_class * 160 + 34);
                result_race_class = selected_race_class;
                race_lineups[selected_race_class][race_signup_counts[selected_race_class]] = current_profile;
                network_profile_index = race_signup_counts[selected_race_class];
                ++race_signup_counts[selected_race_class];
                present_menu_buffer();
                do {
                    update_menu_frame();
                    update_menu_frame();
                    add_random_race_signup(3);
                } while (race_signup_counts[0] < 4 || race_signup_counts[1] < 4 || race_signup_counts[2] < 4);
                for (cls = 0; cls < 3; ++cls) {
                    int slot;
                    memset(num, 0, 20);
                    name[0] = race_lineups[cls][0];
                    name[1] = race_lineups[cls][1];
                    name[2] = race_lineups[cls][2];
                    name[3] = race_lineups[cls][3];
                    for (slot = 0; slot < 4; ++slot) {
                        int k = 0;
                        do {
                            i = name[k];
                            ++k;
                        } while (num[i]);
                        if (name[1] > i && !num[name[1]])
                            i = name[1];
                        if (name[2] > i && !num[name[2]])
                            i = name[2];
                        if (name[3] > i && !num[name[3]])
                            i = name[3];
                        num[i] = 1;
                        race_lineups[cls][slot] = i;
                        if (i == current_profile)
                            network_profile_index = slot;
                    }
                }
                sabotage = show_sabotage_result();
                event = i = 0;
                if (!sabotage)
                    event = show_race_event_popup();
                if (!sabotage && !event) {
                    do {
                        update_menu_frame();
                        ++i;
                    } while (!read_key() && i < 280);
                }
                run_race_sequence(4);
                done = 1;
                race_menu_refresh_pending = 1;
            } else {
                play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
            }
            break;
        case 1:
            do {
                add_random_race_signup(1);
            } while (race_signup_counts[0] < 4 || race_signup_counts[1] < 4 || race_signup_counts[2] < 4);
            done = 0;
            break;
        }
        if (!done && race_signup_counts[0] == 4 && race_signup_counts[1] == 4 && race_signup_counts[2] == 4) {
            draw_menu_box(33, 200, 580, 112, 1);
            draw_bitmap_text(big_font_white, help_font_widths, "You did not sign up in any race.", 225 * 640 + 48);
            draw_bitmap_text(small_font_white, notice_font_widths, "Press any key to continue.", 261 * 640 + 208);
            present_menu_buffer();
            play_sound_effect(1, 23, 0, menu_sound_volume, message_sound_pitch - 0x1000, MIXER_PAN_CENTER);
            do {
                update_menu_frame();
            } while (!read_key());
            prepare_profile_menu_palette();
            volume = 65500;
            for (fade = 100 << 16; fade != -(2 << 16); fade -= 2 << 16) {
                if (discounted_repairs && shop_market_available)
                    set_master_gain(volume);
                wait_for_tick();
                i = 0;
                gain = fade;
                for (; i < 256; ++i)
                    WRITE_COLOR;
                volume -= 1310;
            }
            if (discounted_repairs && shop_market_available) {
                set_music_position(saved_menu_music_position);
                menu_music_resume_pending = 1;
                stop_mixer_channel(1);
            }
            load_default_menu_palette();
            for (i = 0; i < 256; ++i)
                set_palette_bgr(0, 0, 0, (unsigned char)i);
            show_statistics_screen(1);
            done = 1;
            race_menu_refresh_pending = 1;
        }
    } while (!done);
    U8();
}
