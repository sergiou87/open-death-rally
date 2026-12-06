#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "glyphs.h"
#include "profile.h"
#include "fixed.h"
#include "network.h"
#include "palette.h"
#include "race.h"
#include "soundcfg.h"
#include <fcntl.h>
#include "pcx.h"
#include "racerun.h"
#include "splitscreen.h"
#include <stdio.h>

int measure_text_rank(const char *text);

void draw_multiplayer_rank_rows(void)
{
    char text[20];
    int gap, first_row, row_step, row, h;

    h = signup_player_count * 64;
    gap = (350 - h) / (signup_player_count + 1);
    first_row = 108 + gap;
    row_step = 64 + gap;
    row = 0;
    if (signup_player_count <= 0) {
        return;
    }
    {
        unsigned char *destination;
        unsigned char *source;
        do {
            destination = menu_screen_buffer + (first_row + row_step * row) * 640 + 54;
            source = multiplayer_banner_bg;
            copy_menu_frame_words(destination, source, 184, 64);
            itoa(player_profiles[signup_player_count - row - 1].rank, text, 10);

            if (player_profiles[signup_player_count - row - 1].rank == 1) {   
                draw_bitmap_text(big_font_white, help_font_widths, text,
                                 (first_row + 16 + row_step * row) * 640 + 70);
            } else {   
                draw_bitmap_text(big_font_white, help_font_widths, text,
                                 (first_row + 16 + row_step * row) * 640 + 66);
            }
            strcpy(text, player_profiles[signup_player_count - row - 1].name);
            strupr(text);
            draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                             (first_row + 25 + row_step * row) * 640 + 96);
            itoa(player_profiles[signup_player_count - row - 1].points, text, 10);
            draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                             (first_row + 25 + row_step * row) * 640 + 226
                             - measure_text_rank(text));
            ++row;
        } while (row < signup_player_count);
    }

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    

    
}

void draw_race_signup_slots(void);
void blink_continue_prompt(void);
void load_ui_graphics(void);
void load_shop_graphics(void);
void load_race_menu_graphics(void);
void initialize_multiplayer_menu(void);
void leave_multiplayer_menu(int mode);

#define WRITE_COLOR \
    set_palette_bgr( \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][2], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][1], gain) + 32768) >> 16), \
        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][0], gain) + 32768) >> 16), \
        (unsigned char)i)


void show_multiplayer_results_screen(void)
{
    char num[40];
    char text[40];
    unsigned char places[4];
    int player_count;
    int i;
    int fade;
    int gain;
    int right, left;

    player_count = signup_player_count;
    memcpy(menu_screen_buffer, menu_background, 307200);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 300, rank_column_graphic, 54, 386);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 354, results_panel_graphic, 272, 386);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640 + 10, results_panel_graphic, 272, 386);
    strcpy(text, "Status after ");
    itoa(player_profiles[current_profile].races, num, 10);
    strcat(text, num);
    strcat(text, " race(s)");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 452 * 640 + 46);
    draw_bitmap_text(small_font_white, notice_font_widths, "Multiplayer Ranking", 86 * 640 + 56);
    draw_race_signup_slots();

    i = 0;
L1:
    if (i < signup_player_count - 1) {
        if (player_profiles[i].total_income > player_profiles[i + 1].total_income) {
            int peer;
            left = i;
            right = i + 1;
            if (current_profile == left)
                current_profile = right;
            else if (right == current_profile)
                current_profile = left;
            memcpy(&profile_swap_buffer, &player_profiles[left], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[left], &player_profiles[right], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[right], &profile_swap_buffer, sizeof(profile_swap_buffer));
            for (peer = 0; peer < 4; ++peer) {
                if (race_network_order[peer] == left)
                    race_network_order[peer] = right;
                else if (race_network_order[peer] == right)
                    race_network_order[peer] = left;
            }
            {
                struct RaceState *rl = &race_states[left];
                struct RaceState *rr;
                memcpy(&profile_swap_buffer, rl, sizeof(race_states[0]));
                rr = &race_states[right];
                memcpy(rl, rr, sizeof(race_states[0]));
                memcpy(rr, &profile_swap_buffer, sizeof(race_states[0]));
            }
            i = 0;
        } else {
            ++i;
        }
        goto L1;
    }

    i = 0;
L2:
    if (i < signup_player_count - 1) {
        if ((player_profiles[i].points) > player_profiles[i + 1].points) {
            int peer;
            left = i;
            right = i + 1;
            if (current_profile == left)
                current_profile = right;
            else if (right == current_profile)
                current_profile = left;
            memcpy(&profile_swap_buffer, &player_profiles[left], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[left], &player_profiles[right], sizeof(profile_swap_buffer));
            memcpy(&player_profiles[right], &profile_swap_buffer, sizeof(profile_swap_buffer));
            for (peer = 0; peer < 4; ++peer) {
                if (race_network_order[peer] == left)
                    race_network_order[peer] = right;
                else if (race_network_order[peer] == right)
                    race_network_order[peer] = left;
            }
            {
                struct RaceState *rl = &race_states[left];
                struct RaceState *rr;
                memcpy(&profile_swap_buffer, rl, sizeof(race_states[0]));
                rr = &race_states[right];
                memcpy(rl, rr, sizeof(race_states[0]));
                memcpy(rr, &profile_swap_buffer, sizeof(race_states[0]));
            }
            i = 0;
        } else {
            ++i;
        }
        goto L2;
    }

    for (i = 0; i < signup_player_count; ++i)
        player_profiles[i].rank = signup_player_count - i;
    draw_multiplayer_rank_rows();

    strcpy(text, track_names[multiplayer_race_tracks[network_track_index]]);
    itoa(signup_player_count, num, 10);
    strcat(text, " ");
    strcat(text, num);
    strcat(text, "-player race:");
    draw_bitmap_text(small_font_white, notice_font_widths, text, 86 * 640 + 490 - measure_help_text(text) / 2);

    for (i = 0; i < 4; ++i)
        places[i] = i;
    for (i = 0; i < player_count; ++i) {
        if (race_states[i].finish_position == 1)
            places[0] = i;
        if (race_states[i].finish_position == 2)
            places[1] = i;
        if (race_states[i].finish_position == 3)
            places[2] = i;
        if (race_states[i].finish_position == 4)
            places[3] = i;
    }
    draw_race_result_rows(signup_player_count, places);
    restore_menu_footer();
    {
        char prompt[48];
        format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
        draw_bitmap_text(small_font_white, notice_font_widths, prompt, 452 * 640 + 366);
    }
    present_title_buffer();

    for (fade = 0; fade != (100 << 16); fade += 2 << 16) {
        wait_for_tick();
        gain = fade;
        for (i = 0; i < 256; ++i)
            WRITE_COLOR;
    }
    do {
        update_menu_frame();
        blink_continue_prompt();
    } while (!read_continue_input());

    if (split_screen_active) {
        int human_slots[SPLIT_SCREEN_MAX_PLAYERS];
        int human_count = 0;
        int h;

        for (i = 0; i < split_screen_player_count; ++i) {
            if (!split_screen_is_bot(split_screen_input_devices[i]) &&
                !split_screen_is_removed(split_screen_input_devices[i])) {
                human_slots[human_count++] = i;
            }
        }
        if (human_count == 0)
            human_slots[human_count++] = 0;

        for (h = 0; h < human_count; ++h) {
            split_screen_load_player_stats(human_slots[h]);
            draw_race_statistics();
            draw_multiplayer_rank_rows();
            restore_menu_footer();
            if (h == 0) {
                draw_bitmap_text(small_font_white, notice_font_widths,
                                 "Please wait while loading...", 452 * 640 + 366);
                present_title_buffer();
                load_ui_graphics();
                load_shop_graphics();
                load_race_menu_graphics();
                restore_menu_footer();
            }
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            {
                char prompt[48];
                format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
                draw_bitmap_text(small_font_white, notice_font_widths, prompt, 452 * 640 + 366);
            }
            present_title_buffer();
            do {
                update_menu_frame();
                blink_continue_prompt();
            } while (!read_continue_input());
            read_extended_key();
        }
    } else {
        draw_race_statistics();
        draw_multiplayer_rank_rows();
        restore_menu_footer();
        draw_bitmap_text(small_font_white, notice_font_widths, "Please wait while loading...", 452 * 640 + 366);
        present_title_buffer();
        load_ui_graphics();
        load_shop_graphics();
        load_race_menu_graphics();
        restore_menu_footer();
        play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
        {
            char prompt[48];
            format_press_any_prompt(prompt, sizeof(prompt), " to continue...");
            draw_bitmap_text(small_font_white, notice_font_widths, prompt, 452 * 640 + 366);
        }
        present_title_buffer();
        do {
            update_menu_frame();
            blink_continue_prompt();
        } while (!read_continue_input());
    }

    for (i = 0; i < 4; ++i) {
        if (race_states[i].difficulty == -1 && !network_menu_ready) {
            initialize_multiplayer_menu();
            if (network_io_mode != 2)
                leave_multiplayer_menu(0);
            current_profile = 19;
            break;
        }
    }
    prepare_profile_menu_palette();
    if (!discounted_repairs && !multiplayer_results_pending && !network_menu_ready) {
        for (fade = 100 << 16; fade != -(2 << 16); fade -= 2 << 16) {
            wait_for_tick();
            gain = fade;
            for (i = 0; i < 96; ++i)
                WRITE_COLOR;
            i = 128;
            gain = fade;
            for (; i < 256; ++i)
                WRITE_COLOR;
        }
    }
    read_key();
    multiplayer_menu_idle = 1;
}

int encode_pcx_row(const unsigned char *data, int length)
{
    unsigned char previous = data[0];
    unsigned char count = 1;
    int total = 0;
    int index;
    int written;

    for (index = 1; index < length; ++index) {
        unsigned char next = *++data;

        if (next == previous) {
            ++count;
            if (count == 63) {
                written = write_pcx_run(previous, count);
                if (written == 0) {
                    return 0;
                }
                total += written;
                count = 0;
            }
        } else {
            if (count != 0) {
                written = write_pcx_run(previous, count);
                if (written == 0) {
                    return 0;
                }
                total += written;
            }
            count = 1;
            previous = next;
        }
    }
    if (count != 0) {
        written = write_pcx_run(previous, count);
        if (written == 0) {
            return 0;
        }
        total += written;
    }
    return total;
}

int write_pcx_run(unsigned char value, unsigned char count)
{
    if (count) {
        if (count == 1 && (value & 0xc0) != 0xc0) {
            if (putc(value, pcx_stream) == EOF) {
                return 0;
            }
            return 1;
        } else {
            if (putc(count | 0xc0, pcx_stream) == EOF) {
                return 0;
            }
            if (putc(value, pcx_stream) == EOF) {
                return 0;
            }
            return 2;
        }
    }
    return 0;
}

#pragma function(inp,outp)
void capture_menu_screenshot(void)
{
    char filename[16], number[4];
    unsigned char blue, red, green;
    int index;
    for (index = 0; index < 100; ++index) {
        itoa(index, number, 10);
        if (strlen(number) != 2) {
            number[1] = number[0];
            number[0] = '0';
            number[2] = 0;
        }
        strcpy(filename, "HS-PIC");
        strcat(filename, number);
        strcat(filename, ".PCX");
        if (get_file_length(filename) < 1)
            break;
    }
    pcx_stream = fopen(filename, "wb");
    fwrite(&pcx_header, 1, sizeof(pcx_header), pcx_stream);
    for (index = 0; index < 480; ++index)
        encode_pcx_row(menu_screen_buffer + index * 640, 640);
    (fputc)(12, pcx_stream);
    for (index = 0; index <= 255; ++index) {
        outp(VGA_DAC_READ_INDEX, index);
        red = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        green = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        blue = (unsigned char)(inp(VGA_DAC_DATA) << 2);
        fwrite(&red, 1, 1, pcx_stream);
        fwrite(&green, 1, 1, pcx_stream);
        fwrite(&blue, 1, 1, pcx_stream);
    }
    fclose(pcx_stream);
}

void begin_windows_critical_section(void)
{
}

void end_windows_critical_section(void)
{
}

static void copy_masked_menu_tile(const unsigned char *mask, const unsigned char *background,
                                  unsigned char *destination, unsigned width, unsigned height)
{
    unsigned char rows = (unsigned char)height;
    do {
        unsigned char cols = (unsigned char)width;
        do {
            unsigned char m = *mask++;
            if (m != 0)
                *destination = *background;
            destination++;
            background++;
        } while (--cols != 0);
        destination = destination + 640 - width;
        background = background + 640 - width;
    } while (--rows != 0);
}

void wipe_menu_background(void)
{
    int frame;
    int sweep;
    int row;
    int y;
    int mask_offset;
    int x;

    for (sweep = 0; sweep < 43; ++sweep) {
        tick_menu_palette();
        row = 0;
        y = 75 * 640;
        do {
            int row_offset = y;

            frame = 0;
            mask_offset = 0;
            x = sweep * 15;
            for (; frame < 10; ++frame) {
                copy_masked_menu_tile(
                    color_bar_graphic + mask_offset,
                    menu_saved_screen + row_offset + x,
                    menu_screen_buffer + row_offset + x, 15, 15);
                x += 15;
                mask_offset += 225;
            }
            y += 15 * 640;
        } while (++row < 22);
        present_menu_rectangle(75 * 640 + sweep * 15,
                               menu_screen_buffer + 75 * 640 + sweep * 15, 150, 330);
    }
    read_key();
    read_extended_key();
}
#pragma aux tick_menu_palette modify [ebp];
void reveal_menu_background(int direction)
{
    int sweep;
    int row;
    int y;
    int frame;

    for (sweep = 0; sweep < 43; ++sweep) {
        int x;
        int mask_offset;

        tick_menu_palette();
        row = 0;
        y = 75 * 640;
        do {
            int row_offset;

            x = sweep * 15;
            frame = 0;
            mask_offset = 0;
            row_offset = y;
            for (; frame < 10; ++frame) {
                copy_masked_menu_tile(color_bar_graphic + mask_offset,
                                     menu_saved_screen + row_offset + x,
                                     menu_screen_buffer + row_offset + x, 15, 15);
                x += 15;
                mask_offset += 225;
            }
            y += 15 * 640;
        } while (++row < 22);
        present_menu_rectangle(75 * 640 + sweep * 15,
                               menu_screen_buffer + 75 * 640 + sweep * 15,
                               150, 22 * 15);
        if (direction == -1)
            set_master_gain(43 * (65536 / 43) - sweep * (65536 / 43));
        if (direction == 1)
            set_master_gain(sweep * (65536 / 43));
    }
    read_key();
    read_extended_key();
}
void reveal_tall_menu_background(int direction)
{
    int sweep;
    int frame;
    int row;
    int mask_offset;
    int x;
    int y;

    for (sweep = 0; sweep < 43; ++sweep) {
        tick_menu_palette();
        row = 0;
        y = 75 * 640;
        do {
            int row_offset, step;

            frame = 0;
            mask_offset = 0;
            for (step = 0; step < 1; ++step)
                row_offset = y + step;
            x = sweep * 15 + row_offset;
            for (; frame < 10; ++frame) {
                copy_masked_menu_tile(color_bar_graphic + mask_offset,
                                     menu_saved_screen + x - 1280,
                                     menu_screen_buffer + x - 1280, 15, 15);
                x += 15;
                mask_offset += 225;
            }
            y += 15 * 640;
        } while (++row < 27);
        present_menu_rectangle(73 * 640 + sweep * 15,
                               menu_screen_buffer + 75 * 640 + sweep * 15 - 1280,
                               150, 27 * 15);
        if (direction == -1)
            set_master_gain(43 * (65536 / 43) - sweep * (65536 / 43));
        if (direction == 1)
            set_master_gain(sweep * (65536 / 43));
    }
    read_key();
    read_extended_key();
}

void quit_on_ctrl_alt_del(void)
{
    save_configuration();
    release_menu_buffers();
    release_ui_buffers();
    release_game_buffers();
    release_race_buffers();
    close_sound_driver();
    shutdown_runtime();
    restore_keyboard();
    if (multiplayer_enabled) {
        shutdown_multiplayer();
    }
    restore_text_mode();
    printf("DEATH RALLY Exit: CTRL+ALT+DEL pressed.\n");
    exit(0x70);
}
