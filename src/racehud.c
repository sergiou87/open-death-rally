#include <math.h>
#include "race.h"
#include "racerun.h"
#include "drally.h"
#include <string.h>
#include "raceblit.h"
#include "fixed.h"
#include "network.h"
#include "blit.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <io.h>
#include "bpa.h"
#include "objects.h"
#include <conio.h>
#include "netdos.h"
#include "ipx.h"
#include "palette.h"
#include "soundcfg.h"
#include "particle.h"

extern int lamp_offset_x[];
extern int lamp_offset_y[];
extern int display_racers[4];
extern int display_orders[4];
extern int display_rows[4];
extern int display_row_targets[4];
extern int display_slides[4];
extern int current_racer;
extern int overlay_slide_step;
extern volatile int race_total_ticks;
extern int last_overlay_tick;
void prepare_race_positions(void)
{
    double sample;
    int x;
    int y;
    int k;
    int next;
    int angle = 11;
    for (k = 0; k < 162; ++k) {
        x = cos(angle * 3.14159265359 / 180.0) * -26.0 - sin(angle * 3.14159265359 / 180.0) - (int)(cos(angle * 3.14159265359 / 180.0) * -26.0 - sin(angle * 3.14159265359 / 180.0)) >= 0.5 ? (int)(cos(angle * 3.14159265359 / 180.0) * -26.0 - sin(angle * 3.14159265359 / 180.0) + 1.0) : (int)(cos(angle * 3.14159265359 / 180.0) * -26.0 - sin(angle * 3.14159265359 / 180.0));
        lamp_offset_x[k] = x + 30;
        y = sin(angle * 3.14159265359 / 180.0) * -26.0 + sin(angle * 3.14159265359 / 180.0) - (int)((sample = sin(angle * 3.14159265359 / 180.0)) * -26.0 + sin(angle * 3.14159265359 / 180.0)) >= 0.5 ? (int)(sin(angle * 3.14159265359 / 180.0) * -26.0 + sin(angle * 3.14159265359 / 180.0) + 1.0) : (int)(sin(angle * 3.14159265359 / 180.0) * -26.0 + sin(angle * 3.14159265359 / 180.0));
        lamp_offset_y[k] = y + 27;
        ++angle;
    }
    display_racers[0] = current_racer;
    next = 0;
    if (current_racer == 0)
        next = 1;
    display_racers[1] = next;
    ++next;
    if (next == current_racer)
        ++next;
    display_racers[2] = next;
    ++next;
    if (next == current_racer)
        ++next;
    display_racers[3] = next;
    display_orders[0] = network_race_cars[display_racers[0]].race_position;
    display_orders[1] = network_race_cars[display_racers[1]].race_position;
    display_orders[2] = network_race_cars[display_racers[2]].race_position;
    display_orders[3] = network_race_cars[display_racers[3]].race_position;
    display_rows[0] = (display_orders[0] - 1) * 7;
    display_row_targets[0] = display_rows[0] << 16;
    display_rows[1] = (display_orders[1] - 1) * 7;
    display_row_targets[1] = display_rows[1] << 16;
    display_rows[2] = (display_orders[2] - 1) * 7;
    display_row_targets[2] = display_rows[2] << 16;
    display_rows[3] = (display_orders[3] - 1) * 7;
    display_row_targets[3] = display_rows[3] << 16;
    display_slides[3] = 0;
    display_slides[2] = 0;
    display_slides[1] = 0;
    display_slides[0] = 0;
    last_overlay_tick = race_total_ticks;
    overlay_slide_step = 0;
}
void reset_race_overlays(void)
{
    flash_overlay_frame = 0;
    flash_overlay_offset = 80;
    lamp_overlay_offset = 80;
}
void draw_race_hud_status(void)
{
    int row, column, index, offset, gauge, level, bomb;
    index = 0;
    offset = 96;
    for (row = 0; row < 32; ++row) {
        for (column = 0; column < 64; ++column) {
            if (small_bar_graphics[index] > 0)
                race_frame_buffer[offset] = small_bar_graphics[index];
            ++index;
            ++offset;
        }
        offset += 448;
    }
    level = (int)(race_cars[current_racer].turbo_fuel * (0.57 / 1024.0));
    if (level < 0)
        level = 0;
    clear_bright_pixels(race_frame_buffer + 3684 + (unsigned char)level,
                        58 - (unsigned char)level, 7, 0);
    if (race_cars[current_racer].board_variant) {
        gauge = (int)(race_cars[current_racer].ammo * (0.55 / 1024.0));
        if (gauge < 0)
            gauge = 0;
        fill_race_rectangle(race_frame_buffer + 9828 + (unsigned char)gauge,
                            55 - (unsigned char)gauge, 3, 0);
        for (bomb = 0; bomb < race_cars[current_racer].side_bomb_count; ++bomb)
            copy_race_glyph(race_frame_buffer + 6656 + bomb * 8 + 96,
                             side_bomb_graphics, 8, 6);
    } else if (lap_time_display_ticks > 0) {
        draw_hud_number(small_font_graphics, 6, 6, last_lap_ticks / 70 / 60,
                        16, 8315, -6, 0);
        draw_hud_number(small_font_graphics, 6, 6, last_lap_ticks / 70 % 60,
                        16, 8329, 6, 0);
        draw_hud_number(small_font_graphics, 6, 6,
                        (int)(last_lap_ticks % 70 * 1.42), 16, 8343, 6, 0);
        lap_time_display_ticks -= overlay_slide_step;
        if (lap_time_display_ticks < 0)
            lap_time_display_ticks = 0;
    } else {
        draw_hud_number(small_font_graphics, 6, 6, current_lap_ticks / 70 / 60,
                        16, 8315, -6, 0);
        draw_hud_number(small_font_graphics, 6, 6, current_lap_ticks / 70 % 60,
                        16, 8329, 6, 0);
        draw_hud_number(small_font_graphics, 6, 6,
                        (int)(current_lap_ticks % 70 * 1.42), 16, 8343, 6, 0);
    }
    row = (int)(100.0 - ceil(race_cars[current_racer].damage * (1.0 / 1024.0)));
    copy_race_glyph(race_frame_buffer
                         + draw_hud_number(big_number_graphics, 8, 10, row,
                                           0, 11408, -8, -16),
                     percent_sign_graphics, 8, 10);
    if (race_cars[current_racer].damage < 20480) {
        if (!low_health_warned)
            play_sound_effect(2, 1, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
        low_health_warned = 1;
    }
    if (race_cars[current_racer].damage < 10240) {
        if (!critical_health_warned)
            play_sound_effect(2, 1, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
        critical_health_warned = 1;
    }
    if (race_cars[current_racer].damage == 0
        && !strcmp(race_states[current_racer].name, "DUKE NUKEM")) {
        if (!duke_taunt_played)
            play_sound_effect(2, 32, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
        duke_taunt_played = 1;
    }
}
extern int race_lap_minutes, race_lap_seconds, race_lap_centiseconds;
extern int race_total_minutes, race_total_seconds, race_total_centiseconds;
void update_race_clock(void)
{
    race_clock_ticks = race_clock_ticks;
    current_lap_ticks = current_lap_ticks;
    overlay_slide_step = race_total_ticks - last_overlay_tick;
    last_overlay_tick = race_total_ticks;
    overlay_frame_step = fixed_divide(overlay_slide_step << 16, 0x20000);
    if (race_elapsed_ticks > 190 && network_race_cars[current_racer].finished == 0) {
        race_clock_ticks += overlay_slide_step;
        current_lap_ticks += overlay_slide_step;
        race_lap_minutes = race_clock_ticks / 70 / 60;
        race_lap_seconds = race_clock_ticks / 70 % 60;
        race_lap_centiseconds = (int)((race_clock_ticks % 70) * 1.42);
        race_total_minutes = current_lap_ticks / 70 / 60;
        race_total_seconds = current_lap_ticks / 70 % 60;
        race_total_centiseconds = (int)((current_lap_ticks % 70) * 1.42);
    }
    if (lap_time_display_ticks > 0) {
        lap_time_display_ticks -= overlay_slide_step;
        if (lap_time_display_ticks < 0)
            lap_time_display_ticks = 0;
    }
    draw_race_hud_status();
}
extern int race_lap_count;
extern int overlay_frame_step;
extern int display_new_orders[4];
#ifdef __WATCOMC__
void clear_speedometer_ray(unsigned char *destination, int target_x, int start_x,
                           int height, int value);
#pragma aux clear_speedometer_ray = \
    "mov ch,cl" \
    "mov cl,bl" \
    "sub al,dl" \
    "shl ax,8" \
    "cwd" \
    "idiv bx" \
    "mov si,ax" \
    "xor eax,eax" \
    "step:" \
    "add ax,si" \
    "cwd" \
    "shl edx,16" \
    "cwd" \
    "mov dl,ah" \
    "cmp byte ptr [edi+edx],64" \
    "jl skip1" \
    "mov [edi+edx],ch" \
    "skip1:" \
    "inc edi" \
    "cmp byte ptr [edi+edx],64" \
    "jl skip2" \
    "mov [edi+edx],ch" \
    "skip2:" \
    "add edi,511" \
    "dec cl" \
    "jnz step" \
    parm [edi] [eax] [edx] [ebx] [ecx] modify [eax ebx ecx edx esi edi];
#else
#include <stdint.h>

static void clear_speedometer_ray(unsigned char *destination, int target_x, int start_x,
                                  int height, int value)
{
    unsigned char ch = (unsigned char)value;
    unsigned char rows = (unsigned char)height;
    int16_t delta = (int16_t)((uint16_t)((uint8_t)((uint8_t)target_x - (uint8_t)start_x)) << 8);
    int16_t step = (int16_t)((int32_t)delta / (int16_t)height);
    uint16_t accum = 0;

    do {
        int dx;
        accum = (uint16_t)(accum + (uint16_t)step);
        dx = (int)(signed char)(accum >> 8);
        if ((signed char)destination[dx] >= 64)
            destination[dx] = ch;
        destination++;
        if ((signed char)destination[dx] >= 64)
            destination[dx] = ch;
        destination += 511;
    } while (--rows != 0);
}
#endif
#ifdef __WATCOMC__
void copy_race_glyph_sd(const unsigned char *source, unsigned char *destination,
                        unsigned width, unsigned height);
#pragma aux copy_race_glyph_sd = \
    "row:" \
    "mov ch,dl" \
    "column:" \
    "mov al,[esi]" \
    "or al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec ch" \
    "jnz column" \
    "add ebx,512" \
    "sub ebx,edx" \
    "dec cl" \
    "jnz row" \
    parm [esi] [ebx] [edx] [ecx] modify [eax ebx ecx esi];
#else
static void copy_race_glyph_sd(const unsigned char *source, unsigned char *destination,
                               unsigned width, unsigned height)
{
    copy_race_glyph(destination, source, width, height);
}
#endif
void draw_race_hud(void)
{
    int i;
    int col;
    const unsigned char *source;
    int level;
    int sy;
    int w3;
    int gauge;
    int sx;
    int row;
    int width;
    int k;
    unsigned char *destination;
    int frame;
    overlay_slide_step = race_total_ticks - last_overlay_tick;
    last_overlay_tick = race_total_ticks;
    overlay_frame_step = fixed_divide(overlay_slide_step << 16, 0x20000);
    if (race_elapsed_ticks > 190 && network_race_cars[current_racer].finished == 0) {
        race_clock_ticks += overlay_slide_step;
        current_lap_ticks += overlay_slide_step;
        race_lap_minutes = race_clock_ticks / 70 / 60;
        race_lap_seconds = race_clock_ticks / 70 % 60;
        race_lap_centiseconds = (int)((race_clock_ticks % 70) * 1.42);
        race_total_minutes = current_lap_ticks / 70 / 60;
        race_total_seconds = current_lap_ticks / 70 % 60;
        race_total_centiseconds = (int)((current_lap_ticks % 70) * 1.42);
    }
    if (hud_panel_width < 64)
        draw_race_hud_status();
    for (row = 0; row < 200; ++row)
        copy_dwords(race_frame_buffer + row * 512 + 96 - (64 - hud_panel_width),
                    hud_board + row * 64, 16);
    for (row = 0; row < race_car_count; ++row) {
        if (network_race_cars[display_racers[row]].finished)
            copy_race_glyph_sd(goal_number_graphics,
                               race_frame_buffer + 0x9c64 + (row << 14) - (64 - hud_panel_width),
                               22, 28);
    }
    for (i = race_car_count - 1; i < 3; ++i) {
        for (row = 0; row < 32; ++row) {
            for (col = row % 2; col < 64; col += 2)
                *(race_frame_buffer + ((i * 32 + 104) * 512 + 96 - (64 - hud_panel_width)) + row * 512 + col) = 0;
        }
    }
    destination = race_frame_buffer + 90 * 512 + 117 - (64 - hud_panel_width);
    source = big_number_graphics + race_lap_count * 80;
    copy_race_glyph_sd(source, destination, 8, 10);
    for (frame = 1; frame < race_car_count; ++frame) {
        destination = race_frame_buffer + (frame * 32 + 90) * 512 + 122 - (64 - hud_panel_width);
        source = big_number_graphics + race_lap_count * 80;
        copy_race_glyph_sd(source, destination, 8, 10);
    }
    destination = race_frame_buffer + 90 * 512 + 98 - (64 - hud_panel_width);
    source = big_number_graphics + network_race_cars[display_racers[0]].lap * 80;
    copy_race_glyph_sd(source, destination, 8, 10);
    for (k = 1; k < race_car_count; ++k) {
        destination = race_frame_buffer + (k * 32 + 90) * 512 + 100 - (64 - hud_panel_width);
        source = big_number_graphics + network_race_cars[display_racers[k]].lap * 80;
        copy_race_glyph_sd(source, destination, 8, 10);
    }
    if (race_car_count > 1) {
        width = (int)(64.0 - ceil(race_cars[display_racers[1]].damage * (1.0 / 1024.0)) / 1.57);
        for (col = 0; col < 9; ++col)
            memcpy(race_frame_buffer + (col + 104) * 512 + 160 - width - (64 - hud_panel_width),
                   damage_slider_graphic + col * 64 + 64 - width, width);
    }
    if (race_car_count > 2) {
        width = (int)(64.0 - ceil(race_cars[display_racers[2]].damage * (1.0 / 1024.0)) / 1.57);
        for (col = 0; col < 9; ++col)
            memcpy(race_frame_buffer + (col + 136) * 512 + 160 - width - (64 - hud_panel_width),
                   damage_slider_graphic + col * 64 + 64 - width, width);
    }
    if (race_car_count > 3) {
        w3 = (int)(64.0 - ceil(race_cars[display_racers[3]].damage * (1.0 / 1024.0)) / 1.57);
        for (gauge = 0; gauge < 9; ++gauge)
            memcpy(race_frame_buffer + (gauge + 168) * 512 + 160 - w3 - (64 - hud_panel_width),
                   damage_slider_graphic + gauge * 64 + 64 - w3, w3);
    }
    draw_small_text(2 * 512 + 99 - (64 - hud_panel_width), race_cars[display_racers[0]].name);
    for (sx = 1; sx < race_car_count; ++sx)
        draw_small_text((sx * 32 + 74) * 512 + 99 - (64 - hud_panel_width),
                        race_cars[display_racers[sx]].name);
    display_new_orders[0] = network_race_cars[display_racers[0]].race_position;
    display_new_orders[1] = network_race_cars[display_racers[1]].race_position;
    display_new_orders[2] = network_race_cars[display_racers[2]].race_position;
    display_new_orders[3] = network_race_cars[display_racers[3]].race_position;
    for (w3 = 0; w3 < 4; ++w3) {
        if (display_new_orders[w3] < display_orders[w3]) {
            display_row_targets[w3] = ((display_orders[w3] - 1) * 7) << 16;
            display_rows[w3] = (display_new_orders[w3] - 1) * 7;
            display_slides[w3] = (-(display_orders[w3] - display_new_orders[w3])) << 16;
        }
        if (display_new_orders[w3] > display_orders[w3]) {
            display_row_targets[w3] = ((display_orders[w3] - 1) * 7) << 16;
            display_rows[w3] = (display_new_orders[w3] - 1) * 7;
            display_slides[w3] = (display_new_orders[w3] - display_orders[w3]) << 16;
        }
        if (((display_slides[w3] + 32768) >> 16) > 0) {
            display_row_targets[w3] += fixed_multiply_rounded(display_slides[w3], overlay_frame_step);
            if (((display_row_targets[w3] + 32768) >> 16) > display_rows[w3])
                display_row_targets[w3] = ((display_new_orders[w3] - 1) * 7) << 16;
        } else {
            display_row_targets[w3] += fixed_multiply_rounded(display_slides[w3], overlay_frame_step);
            if (((display_row_targets[w3] + 32768) >> 16) < display_rows[w3])
                display_row_targets[w3] = ((display_new_orders[w3] - 1) * 7) << 16;
        }
    }
    destination = race_frame_buffer + 72 * 512 + 128 - (64 - hud_panel_width);
    source = own_number_graphics + (((display_row_targets[0] + 32768) >> 16) << 10);
    copy_race_frame_words(destination, source, 32, 32);
    for (i = 1; i < race_car_count; ++i) {
        destination = race_frame_buffer + (i * 32 + 80) * 512 + 136 - (64 - hud_panel_width);
        source = other_number_graphics + ((display_row_targets[i] + 32768) >> 16) * 576;
        copy_race_frame_words(destination, source, 24, 24);
    }
    display_orders[0] = network_race_cars[display_racers[0]].race_position;
    display_orders[1] = network_race_cars[display_racers[1]].race_position;
    display_orders[2] = network_race_cars[display_racers[2]].race_position;
    display_orders[3] = network_race_cars[display_racers[3]].race_position;
    k = (int)(network_race_cars[current_racer].speed / race_cars[current_racer].max_speed * 162.0) + 1;
    if (k < 1)
        k = 1;
    for (i = k; i < 162; ++i) {
        sy = lamp_offset_y[i];
        sx = lamp_offset_x[i];
        clear_speedometer_ray(race_frame_buffer + sy * 512 + 96 + sx - (64 - hud_panel_width),
                              32, sx, 33 - sy, 0);
    }
    if (race_cars[current_racer].board_variant) {
        gauge = (int)(race_cars[current_racer].ammo * (0.55 / 1024.0));
        if (gauge < 0)
            gauge = 0;
        fill_race_rectangle(race_frame_buffer + 0x5E64 - (64 - hud_panel_width) + (unsigned char)gauge,
                            55 - (unsigned char)gauge, 3, 0);
        for (i = 0; i < race_cars[current_racer].side_bomb_count; ++i)
            copy_race_glyph_sd(side_bomb_graphics,
                               race_frame_buffer + 0x5200 + i * 8 + 96 - (64 - hud_panel_width),
                               8, 6);
    } else if (lap_time_display_ticks > 0) {
        draw_hud_number(small_font_graphics, 6, 6, last_lap_ticks / 70 / 60,
                        16, 0x587B - (64 - hud_panel_width), -6, 0);
        draw_hud_number(small_font_graphics, 6, 6, last_lap_ticks / 70 % 60,
                        16, 0x5889 - (64 - hud_panel_width), 6, 0);
        draw_hud_number(small_font_graphics, 6, 6,
                        (int)(last_lap_ticks % 70 * 1.42), 16, 0x5897 - (64 - hud_panel_width), 6, 0);
        lap_time_display_ticks -= overlay_slide_step;
        if (lap_time_display_ticks < 0)
            lap_time_display_ticks = 0;
    } else {
        draw_hud_number(small_font_graphics, 6, 6, current_lap_ticks / 70 / 60,
                        16, 0x587B - (64 - hud_panel_width), -6, 0);
        draw_hud_number(small_font_graphics, 6, 6, current_lap_ticks / 70 % 60,
                        16, 0x5889 - (64 - hud_panel_width), 6, 0);
        draw_hud_number(small_font_graphics, 6, 6,
                        (int)(current_lap_ticks % 70 * 1.42), 16, 0x5897 - (64 - hud_panel_width), 6, 0);
    }
    level = (int)(race_cars[current_racer].turbo_fuel * (0.57 / 1024.0));
    if (level < 0)
        level = 0;
    clear_bright_pixels(race_frame_buffer + 0x4464 - (64 - hud_panel_width) + (unsigned char)level,
                        58 - (unsigned char)level, 7, 0);
    row = (int)(100.0 - ceil(race_cars[current_racer].damage * (1.0 / 1024.0)));
    copy_race_glyph_sd(percent_sign_graphics,
                       race_frame_buffer + draw_hud_number(big_number_graphics, 8, 10, row,
                                                           0, 0x8E6E - (64 - hud_panel_width), -8, -16),
                       8, 10);
    if (race_cars[current_racer].damage < 20480) {
        if (!low_health_warned)
            play_sound_effect(2, 1, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
        low_health_warned = 1;
    }
    if (race_cars[current_racer].damage < 10240) {
        if (!critical_health_warned)
            play_sound_effect(2, 1, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
        critical_health_warned = 1;
    }
    if (race_cars[current_racer].damage == 0
        && !strcmp(race_states[current_racer].name, "DUKE NUKEM")) {
        if (!duke_taunt_played)
            play_sound_effect(2, 32, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
        duke_taunt_played = 1;
    }
    frame = (int)ceil(race_cars[current_racer].damage / 20480.0);
    if (frame < 0)
        frame = 0;
    destination = race_frame_buffer + 0x6460 - (64 - hud_panel_width);
    source = damage_board + (0x1A40 - frame * 1344);
    copy_race_frame_words(destination, source, 64, 21);
    for (i = 0; i < race_car_count; ++i) {
        if (race_cars[display_racers[i]].damage <= 0)
            copy_race_glyph_sd(race_marker_graphics,
                               race_frame_buffer + (i * 32 + 72) * 512 + 96 - (64 - hud_panel_width),
                               64, 32);
    }
}

void draw_flash_overlay_left(void)
{
    unsigned char *destination;
    int offset = flash_overlay_offset - overlay_slide_step;
    if (offset > 0)
        flash_overlay_offset = offset;
    else
        flash_overlay_offset = 0;
    destination = race_frame_buffer + 336 + flash_overlay_offset;
    copy_race_frame_words(destination,
                          flash_graphic + 4800 * ((flash_overlay_frame + 32768) >> 16),
                          80, 60);
    flash_overlay_frame += overlay_frame_step;
    if (((flash_overlay_frame + 32768) >> 16) > 63)
        flash_overlay_frame = 0;
}

#ifdef __WATCOMC__
void copy_race_frame_words(unsigned char *destination, const unsigned char *source,
                           unsigned width, unsigned height);
#pragma aux copy_race_frame_words = \
    "shr dl,2" \
    "row:" \
    "mov ch,dl" \
    "column:" \
    "mov eax,[esi]" \
    "mov [ebx],eax" \
    "add ebx,4" \
    "add esi,4" \
    "dec ch" \
    "jnz column" \
    "add ebx,512" \
    "shl dl,2" \
    "sub ebx,edx" \
    "shr dl,2" \
    "dec cl" \
    "jnz row" \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx edx esi];
#endif

void draw_race_overlay_slide(void)
{
    unsigned char *dst;
    const unsigned char *src;
    if (flash_overlay_offset + overlay_slide_step <= 80)
        flash_overlay_offset += overlay_slide_step;
    else
        flash_overlay_offset = 80;
    dst = race_frame_buffer + 336 + flash_overlay_offset;
    src = flash_graphic + ((flash_overlay_frame + 0x8000) >> 16) * 4800;
    copy_race_frame_words(dst, src, 80, 60);
    flash_overlay_frame += overlay_frame_step;
    if (((flash_overlay_frame + 0x8000) >> 16) > 63)
        flash_overlay_frame = 0;
}



extern int race_network_output_active;
int hh_ebx(void);
#pragma aux hh_ebx = "" value [ebx] modify exact [];
void dd_ebx(int v);
#pragma aux dd_ebx = "" parm nomemory [ebx] modify exact [];
int hh_ecx(void);
#pragma aux hh_ecx = "" value [ecx] modify exact [];
void dd_ecx(int v);
#pragma aux dd_ecx = "" parm nomemory [ecx] modify exact [];
void draw_lamp_overlay(void)
{
    unsigned char *destination;
    int h_ebx, h_ecx;
    unsigned char *source;
    if (race_elapsed_ticks > 10 && race_elapsed_ticks <= 130) {
        if (start_horn_played == 0) {
            play_sound_effect(2, 3, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
            start_horn_played = 1;
        }
        if (lamp_overlay_offset - overlay_slide_step > 0)
            lamp_overlay_offset -= overlay_slide_step;
        else
            lamp_overlay_offset = 0;
        destination = race_frame_buffer + 336 + lamp_overlay_offset;
        copy_race_frame_words(destination, lamp_graphic, 80, 60);
    }
    h_ebx = hh_ebx();
    h_ecx = hh_ecx();
    if (race_elapsed_ticks > 190) {
        dd_ebx(h_ebx);
        dd_ecx(h_ecx);
        if (start_light_stage == 1) {
            if (multiplayer_enabled) {
                synchronize_race(1);
                clear_race_network_buffers();
                race_network_output_active = 1;
            }
            race_frame_ticks = pending_race_ticks = race_total_ticks = last_overlay_tick = next_network_send_tick = 0;
            network_race_cars[current_racer].control_flags[32] =
                network_race_cars[current_racer].control_flags[33] = 0;
            play_sound_effect(5, 44, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
        }
        if (lamp_overlay_offset + overlay_slide_step <= 80)
            lamp_overlay_offset += overlay_slide_step * 2;
        else
            lamp_overlay_offset = 80;
        destination = race_frame_buffer + 336 + lamp_overlay_offset;
        source = lamp_graphic + 9600;
        copy_race_frame_words(destination, source, 80, 60);
        start_light_stage = 2;
    }
    if (race_elapsed_ticks > 130 && race_elapsed_ticks <= 190) {
        if (start_light_stage == 0) {
            if (multiplayer_enabled) {
                if (network_io_mode == 2)
                    synchronize_race_peer_addresses();
                else
                    synchronize_race(2);
            }
            play_sound_effect(5, 44, 0, MIXER_FULL_VOLUME, 0x20000, MIXER_PAN_CENTER);
        }
        start_light_stage = 1;
        destination = race_frame_buffer + 336;
        source = lamp_graphic + 4800;
        copy_race_frame_words(destination, source, 80, 60);
    }
}

#ifdef __WATCOMC__
void copy_small_glyph(unsigned char *destination, const unsigned char *source,
                       unsigned width, unsigned height);
#pragma aux copy_small_glyph = \
    "row:" \
    "mov ch,dl" \
    "column:" \
    "mov al,[esi]" \
    "or al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec ch" \
    "jnz column" \
    "add ebx,512" \
    "sub ebx,edx" \
    "dec cl" \
    "jnz row" \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx esi];
#else
static void copy_small_glyph(unsigned char *destination, const unsigned char *source,
                             unsigned width, unsigned height)
{
    copy_race_glyph(destination, source, width, height);
}
#endif
void draw_small_text(int offset, const char *text)
{
    const char *current;
    int index;
    int advance;
    unsigned char *destination;
    const unsigned char *source;
    index = 0;
    current = text;
    advance = 0;
    for (; index < strlen(text); ++index) {
        destination = race_frame_buffer + offset + advance;
        source = &small_font_graphics[36 * (*current - 32)];
        ++current;
        copy_small_glyph(destination, source, 6, 6);
        advance += 6;
    }
}
int id_esi(int v);
#pragma aux id_esi = "" parm [esi] value [esi] modify exact [];
int id_eax_i(int v);
#pragma aux id_eax_i = "" parm [eax] value [eax] modify exact [];
int id_edx(int v);
#pragma aux id_edx = "" parm [edx] value [edx] modify exact [];
int touch_ecx_d(int v);
#pragma aux touch_ecx_d = "" parm nomemory [edx] value [edx] modify exact [ecx];
int hh_esi(void);
#pragma aux hh_esi = "" value [esi] modify exact [esi];
void dd_esi(int s);
#pragma aux dd_esi = "" parm nomemory [esi] modify exact [];
int end_esi_d(int x, int s);
#pragma aux end_esi_d = "" parm nomemory [edx] [esi] value [edx] modify exact [];
void fence(void);
#pragma aux fence = "" modify exact [];
int draw_hud_number(const unsigned char *glyphs, int width, int height, int value,
                    int first_glyph, int offset, int align, int adjust)
{
    int glyph_size;
    unsigned char *destination;
    const unsigned char *source;
    int hs5;
    int tgs;
    int r4, hs4;
    int r7, hs7;
    glyph_size = (tgs = width * height);
    if (value < 0)
        value = 0;
    if (value >= 0 && value < 10) {
        if (align > 0) {
            offset -= align;
            copy_race_glyph(race_frame_buffer + offset, glyphs + glyph_size * first_glyph, width, height);
            offset += width;
        }
        copy_race_glyph(race_frame_buffer + offset, glyphs + (first_glyph + value) * glyph_size, width, height);
        offset += width;
    }
    if (value > 9 && value < 100) {
        if (align > 0)
            offset -= align * 2;
        offset += id_esi(align);
        destination = race_frame_buffer + offset;
        source = glyphs + id_eax_i((value / 10 + id_edx(first_glyph)) * glyph_size);
        copy_race_glyph(destination, source, width, height);
        offset += id_esi(width);
        r4 = touch_ecx_d(value % id_esi(10));
        hs4 = hh_esi();
        destination = race_frame_buffer + offset;
        source = glyphs + end_esi_d((r4 + first_glyph) * glyph_size, hs4);
        copy_race_glyph(destination, source, width, height);
        offset += width;
    }
    if (value > 99 && value < 1000) {
        hs5 = hh_esi();
        offset += id_eax_i(adjust);
        dd_esi(hs5);
        destination = race_frame_buffer + offset;
        source = glyphs + glyph_size * (value / 100 + first_glyph);
        copy_race_glyph(destination, source, width, height);
        value %= 100;
        offset += width;
        fence();
        destination = race_frame_buffer + offset;
        source = glyphs + glyph_size * (value / 10 + first_glyph);
        copy_race_glyph(destination, source, width, height);
        offset += id_esi(id_esi(id_esi(id_esi(id_esi(id_esi(width))))));
        r7 = id_edx(value % id_esi(10));
        hs7 = hh_esi();
        destination = race_frame_buffer + offset;
        source = glyphs + end_esi_d((r7 + first_glyph) * glyph_size, hs7);
        copy_race_glyph(destination, source, width, height);
        offset += width;
    }
    return offset;
}

void load_track_assets(void)
{
    strcpy(track_archive, track_prefix);
    strcat(track_archive, ".BPA");
    load_track_image();
    load_track_masks();
    load_race_car_graphics();
    load_effect_graphics();
    load_track_shadows();
    load_track_scene();
    load_track_tables();
    load_track_driving_data();
    load_flash_graphic();
    load_lamp_graphic();
    load_message_graphics();
    load_hud_graphics();
}

long get_file_length(const char *filename)
{
    int handle = open(filename, O_RDONLY | O_BINARY);
    long length = filelength(handle);

    close(handle);
    return length;
}

extern void restore_text_mode(void);
extern void shutdown_multiplayer(void);

void fatal_missing_file(const char *filename)
{
    close_sound_driver();
    shutdown_runtime();
    restore_text_mode();
    printf("DEATH RALLY Error: File %s is missing!\n", filename);
    printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
    if (multiplayer_enabled)
        shutdown_multiplayer();
    exit(0x70);
}


void fatal_error(const char *message)
{
    restore_text_mode();
    printf("DEATH RALLY Error: %s\n", message);
    printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
    restore_keyboard();
    exit(0x70);
}

void bpa_read(const char *archive, void *buffer, const char *entry)
{
    char error_message[80];
    char encoded_name[16];
    int found;
    int count;
    int index;
    int offset;
    FILE *stream;
    strcpy(encoded_name, entry);
    stream = fopen(archive, "rb");
    fread(&count, 4, 1, stream);
    fread(bpa_directory, sizeof(bpa_directory), 1, stream);
    fclose(stream);
    index = 0;
    strupr(encoded_name);
    for (; index < strlen(encoded_name); ++index) {
        encoded_name[index] += 0x75 - 3 * index;
    }
    found = -1;
    for (index = 0; index < count; ++index) {
        if (strcmp(bpa_directory[index].name, encoded_name) == 0) {
            found = index;
        }
        if (found != -1) {
            break;
        }
    }
    if (found == -1) {
        strcpy(error_message, "Problems with [");
        strcat(error_message, archive);
        strcat(error_message, "] ");
        strcat(error_message, entry);
        strcat(error_message, " file!");
        fatal_error(error_message);
    }
    stream = fopen(archive, "rb");
    fseek(stream, 4 + sizeof(bpa_directory), SEEK_SET);
    offset = 0;
    for (index = 0; index < found; ++index) {
        offset += bpa_directory[index].size;
    }
    fseek(stream, offset, SEEK_CUR);
    fread(buffer, bpa_directory[found].size, 1, stream);
    fclose(stream);
}

void load_hud_graphics(void)
{
    int opponent;

    bpa_read("IBFILES.BPA", archive_scratch, "BOARDS.BPK");
    if (race_cars[current_racer].board_variant) {
        bpk_decode_slice(0x1a00, current_racer * 0x2200, hud_board, archive_scratch);
    } else {
        bpk_decode_slice(0x1a00, current_racer * 0x1a00 + 0x8800,
                         hud_board, archive_scratch);
    }

    opponent = 0;
    if (current_racer == 0) {
        opponent = 1;
    }
    bpk_decode_slice(0x800, opponent++ * 0x2200 + 0x1a00,
                     opponent_boards[0], archive_scratch);
    if (opponent == current_racer) {
        opponent = current_racer + 1;
    }
    bpk_decode_slice(0x800, opponent++ * 0x2200 + 0x1a00,
                     opponent_boards[1], archive_scratch);
    if (opponent == current_racer) {
        opponent = current_racer + 1;
    }
    bpk_decode_slice(0x800, opponent * 0x2200 + 0x1a00,
                     opponent_boards[2], archive_scratch);

    bpa_read("IBFILES.BPA", archive_scratch, "RASTI1.BPK");
    bpk_decode(race_marker_graphics, archive_scratch);
    switch (race_cars[current_racer].model) {
    case 0:
        bpa_read("IBFILES.BPA", archive_scratch, "DAM-KUP.BPK");
        break;
    case 1:
        bpa_read("IBFILES.BPA", archive_scratch, "DAM-PIC.BPK");
        break;
    case 2:
        bpa_read("IBFILES.BPA", archive_scratch, "DAM-SED.BPK");
        break;
    case 3:
        bpa_read("IBFILES.BPA", archive_scratch, "DAM-CAM.BPK");
        break;
    case 4:
        bpa_read("IBFILES.BPA", archive_scratch, "DAM-POR.BPK");
        break;
    case 5:
        bpa_read("IBFILES.BPA", archive_scratch, "DAM-LOT.BPK");
        break;
    }
    bpk_decode_slice(0x1f80, current_racer * 0x1f80, damage_board, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "BIGNUM6.BPK");
    bpk_decode(big_number_graphics, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "SMALFO4A.BPK");
    bpk_decode(small_font_graphics, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "POSNUM2.BPK");
    bpk_decode(position_number_graphics, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "OWN-NUM1.BPK");
    bpk_decode(own_number_graphics, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "OTH-NUM1.BPK");
    bpk_decode(other_number_graphics, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "GOALNUM2.BPK");
    bpk_decode(goal_number_graphics, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "SIDEBOM1.BPK");
    bpk_decode(side_bomb_graphics, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "SMALLBAR.BPK");
    if (race_cars[current_racer].board_variant) {
        bpk_decode_slice(0x800, current_racer * 0x800, small_bar_graphics, archive_scratch);
    } else {
        bpk_decode_slice(0x800, current_racer * 0x800 + 0x2000,
                         small_bar_graphics, archive_scratch);
    }
}

void load_track_image(void)
{
    unsigned char palette[768];
    char name[16];
    int index;
    unsigned char red, green, blue;
    FILE *stream;

    strcpy(name, track_prefix);
    strcat(name, "-IMA.BPK");
    bpa_read(track_archive, mask_buffer, name);
    bpk_decode_slice(768, 10, palette, mask_buffer);
    for (index = 0; index < 256; ++index) {
        red = palette[index * 3];
        green = palette[index * 3 + 1];
        blue = palette[index * 3 + 2];

        track_palette[index * 3] = red;
        track_palette[index * 3 + 1] = green;
        track_palette[index * 3 + 2] = blue;
    }

    track_palette_count = 256;
    bpk_decode_slice(mask_width * mask_height, 0x30a, track_image, mask_buffer);
    if (reverse_track) {
        strcpy(name, track_prefix);
        strcat(name, "-FLIP.PAL");
        bpa_read(track_archive, palette, name);
        strcpy(name, track_prefix);
        strcat(name, "-FLIP.SCX");
        stream = fopen(name, "rb");
        if (stream != NULL) {
            fseek(stream, 10, SEEK_SET);
            fread(palette, 1, 768, stream);
            fclose(stream);
        }
        for (index = 0; index < 256; ++index) {
            red = palette[index * 3];
            green = palette[index * 3 + 1];
            blue = palette[index * 3 + 2];

            track_palette[index * 3] = red;
            track_palette[index * 3 + 1] = green;
            track_palette[index * 3 + 2] = blue;
        }
    }
    track_palette_count = 256;
}

void load_track_masks(void)
{
    char name[16];

    strcpy(name, track_prefix);
    strcat(name, "-MAS.BPK");
    bpa_read(track_archive, archive_scratch, name);
    bpk_decode_slice(mask_width * mask_height, 0x30a, mask_buffer, archive_scratch);

    strcpy(name, track_prefix);
    strcat(name, "-VAI.BPK");
    bpa_read(track_archive, archive_scratch, name);
    bpk_decode_slice(vai_width * vai_height, 0x30a, vai_buffer, archive_scratch);

    strcpy(name, track_prefix);
    strcat(name, "-LR1.BPK");
    bpa_read(track_archive, archive_scratch, name);
    bpk_decode_slice(lr1_width * lr1_height, 0x30a, lr1_buffer, archive_scratch);
}

void load_race_car_graphics(void)
{
    char filename[16];
    int car, pixel;

    for (car = 0; car < race_car_count; ++car) {
        strcpy(filename, car_asset_prefixes[race_cars[car].model]);
        if (race_states[car].special_sprite == 1 && race_cars[car].model < 6) {
            strcat(filename, "-S.BPK");
        } else {
            strcat(filename, ".BPK");
        }
        bpa_read("ENGINE.BPA", archive_scratch, filename);
        bpk_decode(race_car_graphics + car * 153600, archive_scratch);
        for (pixel = car * 153600; pixel < (car + 1) * 153600; ++pixel) {
            if (race_car_graphics[pixel] >= 15 && race_car_graphics[pixel] <= 24) {
                race_car_graphics[pixel] += car * 10;
            }
        }
    }
}

#define OBJECT_BYTES (track_object_count * sizeof(*track_objects))
#define DECORATION_BYTES (track_decoration_count * sizeof(*track_decorations))

void load_track_scene(void)
{
    char filename[16];

    strcpy(filename, track_prefix);
    strcat(filename, "-SCE.BPK");
    bpa_read(track_archive, archive_scratch, filename);
    bpk_decode_slice(1, 0, &track_object_count, archive_scratch);
    bpk_decode_slice(track_object_count * sizeof(*track_objects) + 1,
                     1, track_objects, archive_scratch);
    bpk_decode_slice(1, track_object_count * sizeof(*track_objects) + 1,
                     &track_decoration_count, archive_scratch);
    if (track_decoration_count * sizeof(*track_decorations) > 0) {
        bpk_decode_slice(track_decoration_count * sizeof(*track_decorations),
                         track_object_count * sizeof(*track_objects) + 2,
                         track_decorations, archive_scratch);
    }
    switch (track_prefix[2]) {
    case '1':
        bpk_decode_slice(0x5f370, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '2':
        bpk_decode_slice(0x5f370, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '3':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '4':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '5':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '6':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '7':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '8':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '9':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    case '0':
        bpk_decode_slice(0x493e0, OBJECT_BYTES + 2 + DECORATION_BYTES, track_scene_textures, archive_scratch);
        break;
    }
}

void load_track_tables(void)
{
    char name[16];

    strcpy(name, track_prefix);
    strcat(name, "-SKI.TAB");
    bpa_read(track_archive, track_ski_table, name);
    strcpy(name, track_prefix);
    strcat(name, "-BLO.TAB");
    bpa_read(track_archive, track_blo_table, name);
    strcpy(name, track_prefix);
    strcat(name, "-LIT.TAB");
    bpa_read(track_archive, track_lit_table, name);
    bpa_read("ENGINE.BPA", shadow_table, "VARJO.TAB");
}

void load_track_driving_data(void)
{
    char filename[16];

    strcpy(filename, track_prefix);
    strcat(filename, "-DRV.DAT");
    bpa_read(track_archive, track_driving_data, filename);
    for (race_loop_index = 0; race_loop_index < 256; race_loop_index++)
        track_driver_directions[race_loop_index] = track_driving_data[race_loop_index + 256];
    strcpy(filename, track_prefix);
    strcat(filename, "-OHI.DAT");
    bpa_read(track_archive, track_overtaking_data, filename);
}

void load_track_shadows(void)
{
    char name[16];

    strcpy(name, track_prefix);
    strcat(name, "-SHA.BPK");
    bpa_read(track_archive, archive_scratch, name);
    bpk_decode_slice(4, 0, &shadow_vertex_count, archive_scratch);
    bpk_decode_slice(4, 4, &shadow_triangle_count, archive_scratch);
    bpk_decode_slice(shadow_vertex_count * 4, 8, shadow_vertex_x, archive_scratch);
    bpk_decode_slice(shadow_vertex_count * 4, shadow_vertex_count * 4 + 8,
                     shadow_vertex_y, archive_scratch);
    bpk_decode_slice(shadow_vertex_count * 4, shadow_vertex_count * 8 + 8,
                     shadow_vertex_z, archive_scratch);
    bpk_decode_slice(shadow_triangle_count * 4, shadow_vertex_count * 12 + 8,
                     shadow_tri_v2, archive_scratch);
    bpk_decode_slice(shadow_triangle_count * 4,
                     shadow_vertex_count * 12 + 8 + shadow_triangle_count * 4,
                     shadow_tri_v1, archive_scratch);
    bpk_decode_slice(shadow_triangle_count * 4,
                     shadow_vertex_count * 12 + 8 + shadow_triangle_count * 8,
                     shadow_tri_v0, archive_scratch);
}

void load_effect_graphics(void)
{
    bpa_read("ENGINE.BPA", archive_scratch, "MINES1A.BPK");
    bpk_decode(mine_graphics, archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "BLOWI.BPK");
    bpk_decode(explosion_graphics, archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "FLAME1.BPK");
    bpk_decode(flame_graphics[0], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "FLAME2.BPK");
    bpk_decode(flame_graphics[1], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "FLAME3.BPK");
    bpk_decode(flame_graphics[2], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "FLAME4.BPK");
    bpk_decode(flame_graphics[3], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "FLAME5.BPK");
    bpk_decode(flame_graphics[4], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "FLAME6.BPK");
    bpk_decode(flame_graphics[5], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "SHOTS.BPK");
    bpk_decode(shot_graphics, archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch,
             reverse_track ? "OBST_REV.BPK" : "OBSTACLE.BPK");
    bpk_decode(obstacle_graphics, archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "PEDESTR.BPK");
    bpk_decode(pedestrian_graphics, archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "SPLAT3.BPK");
    bpk_decode(splat_graphics[0], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "SPLAT4.BPK");
    bpk_decode(splat_graphics[1], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "ROCKET1.BPK");
    bpk_decode(rocket_graphics[0], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "ROCKET2.BPK");
    bpk_decode(rocket_graphics[1], archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "BURN1A.BPK");
    bpk_decode(burn_graphics, archive_scratch);
    bpa_read("ENGINE.BPA", archive_scratch, "SMOKE.BPK");
    bpk_decode(smoke_graphics, archive_scratch);
}

void load_flash_graphic(void)
{
    bpa_read("ENGINE.BPA", archive_scratch, "GEN-FLA.BPK");
    bpk_decode(flash_graphic, archive_scratch);
}

void load_lamp_graphic(void)
{
    bpa_read("ENGINE.BPA", archive_scratch, "GEN-LAM.BPK");
    bpk_decode(lamp_graphic, archive_scratch);
}

void load_message_graphics(void)
{
    bpa_read("ENGINE.BPA", archive_scratch, "GEN-MES.BPK");
    bpk_decode(message_overlay_source, archive_scratch);
    bpa_read("IBFILES.BPA", archive_scratch, "DAMSLID.BPK");
    bpk_decode(damage_slider_graphic, archive_scratch);
}

int setup_console_multiplayer_unused(void)
{
    int choice;
    unsigned char prev, status;

    network_io_mode = 0;
    network_port_latch = 0;
    network_serial_baud = 14400;
    race_car_count = 4;
    printf("Select communication (0=NONE, 1-4=COM ports, 9=IPX-NET) [0");
    if (detect_uart(0x3f8))
        printf("/1");
    if (detect_uart(0x2f8))
        printf("/2");
    if (detect_uart(0x3e8))
        printf("/3");
    if (detect_uart(0x2e8))
        printf("/4");
    if (detect_ipx_driver())
        printf("/9");
    printf("]: ");
    scanf("%i", &choice);
    switch (choice) {
    case 1:
        network_io_mode = 1;
        network_serial_port = 0x3f8;
        network_serial_irq = 4;
        break;
    case 2:
        network_io_mode = 1;
        network_serial_port = 0x2f8;
        network_serial_irq = 3;
        break;
    case 3:
        network_io_mode = 1;
        network_serial_port = 0x3e8;
        network_serial_irq = 4;
        break;
    case 4:
        network_io_mode = 1;
        network_serial_port = 0x2e8;
        network_serial_irq = 3;
        break;
    case 9:
        network_io_mode = 2;
        network_port_latch = 0;
        break;
    case 0:
        network_io_mode = 0;
        break;
    default:
        network_io_mode = 0;
        break;
    }
    initialize_network_driver();
    printf("Establishing connection for %i players... (Press ESC to escape)\n", race_car_count);
    prev = 0;
    reset_network_buffers();
    while (!kbhit()) {
        wait_bios_ticks(2);
        status = poll_network_sync(0, race_car_count);
        if (status == 255)
            break;
        if (prev != status && status > 1)
            printf("Found a new player, totally %i connected\n", status);
        prev = status;
    }
    if (kbhit()) {
        shutdown_multiplayer();
        exit(0x70);
    }
    current_racer = configure_network_players(0, 0);
    multiplayer_enabled = 1;
    wait_network_drain();
    race_network_order[0] = 0;
    race_network_order[1] = 1;
    race_network_order[2] = 2;
    race_network_order[3] = 3;
    printf("Ready to start. This machine is #%i\n", current_racer);
    return current_racer;
}

int synchronize_race(int mode)
{
    reset_network_buffers();
    do {
        wait_bios_ticks(2);
    } while ((unsigned char)poll_network_sync(mode, race_car_count) != 0xff);
    configure_network_players(0, 0);
    wait_network_drain();
    pending_race_ticks = 0;
    race_frame_ticks = 0;
    race_total_ticks = 0;
    next_network_send_tick = 0;
    return last_overlay_tick = race_total_ticks;
}

void synchronize_race_peer_addresses(void)
{
    unsigned char *destinations[4];
    int index;

    for (index = 0; index < 10; ++index) {
        ipx_peer_addresses[0][index] = 0;
    }
    for (index = 0; index < 10; ++index) {
        ipx_peer_addresses[1][index] = 0;
    }
    for (index = 0; index < 10; ++index) {
        ipx_peer_addresses[2][index] = 0;
    }
    for (index = 0; index < 10; ++index) {
        ipx_peer_addresses[3][index] = 0;
    }
    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    destinations[0] = ipx_peer_addresses[race_network_order[0]];
    destinations[1] = ipx_peer_addresses[race_network_order[1]];
    destinations[2] = ipx_peer_addresses[race_network_order[2]];
    destinations[3] = ipx_peer_addresses[race_network_order[3]];
    reset_network_buffers();
    do {
        wait_bios_ticks(2);
    } while (poll_network_sync_ex(1, race_car_count, ipx_local_address, 10) != 255);
    configure_network_players(10, destinations);
    network_receive_ring->write_index = 0;
    network_receive_ring->read_index = 0;
    incoming_rings[0]->write_index = 0;
    incoming_rings[0]->read_index = 0;
    incoming_rings[1]->write_index = 0;
    incoming_rings[1]->read_index = 0;
    incoming_rings[2]->write_index = 0;
    incoming_rings[2]->read_index = 0;
    incoming_rings[3]->write_index = 0;
    incoming_rings[3]->read_index = 0;
}

extern int race_control_pending;
extern volatile int race_sending_state;
void poll_race_controls(void);

int to_ebx(int v);
#pragma aux to_ebx = "" parm nomemory [ebx] value [ebx] modify nomemory exact [ebx];
unsigned char to_bl_via_ebx(int v);
#pragma aux to_bl_via_ebx = "" parm nomemory [ebx] value [bl] modify nomemory exact [ebx];
unsigned char to_cl_via_ecx(int v);
#pragma aux to_cl_via_ecx = "" parm nomemory [ecx] value [cl] modify nomemory exact [ecx];
unsigned char to_cl(unsigned char v);
#pragma aux to_cl = "" parm nomemory [cl] value [cl] modify nomemory exact [ecx];
unsigned short to_bx(unsigned short v);
#pragma aux to_bx = "" parm nomemory [bx] value [bx] modify nomemory exact [ebx];

#define PUSH(value) do { \
    outgoing_ring->data[outgoing_ring->write_index & 4095] = (value); \
    ++outgoing_ring->write_index; \
} while (0)

void send_race_car_state(void)
{
    char flags;
    unsigned short wi;
    unsigned char val;

    if (race_total_ticks >= next_network_send_tick) {
        flags = network_race_cars[current_racer].lap << 4;
        flags += network_race_cars[current_racer].finished << 3;
        PUSH(0xfe);
        PUSH(current_racer);
        PUSH((race_cars[current_racer].damage >> 4));
        PUSH((race_cars[current_racer].damage >> 12));
        PUSH((race_cars[current_racer].turbo_fuel >> 10));
        PUSH((race_cars[current_racer].ammo >> 10));
        PUSH(race_cars[current_racer].money_pickups);
        PUSH(flags);
        PUSH(network_race_cars[current_racer].checkpoint);
        outgoing_ring->data[outgoing_ring->write_index & 4095] =
            (short)network_race_cars[current_racer].x >> 8;
        wi = ++outgoing_ring->write_index;
        val = to_bl_via_ebx((int)network_race_cars[current_racer].x);
        outgoing_ring->data[wi & 4095] = val;
        ++outgoing_ring->write_index;
        PUSH((short)network_race_cars[current_racer].y >> 8);
        val = to_cl(to_bl_via_ebx((int)network_race_cars[current_racer].y));
        outgoing_ring->data[to_bx(outgoing_ring->write_index) & 4095] = val;
        ++outgoing_ring->write_index;
        outgoing_ring->data[outgoing_ring->write_index & 4095] =
            (short)network_race_cars[current_racer].prev_x >> 8;
        wi = ++outgoing_ring->write_index;
        val = to_cl_via_ecx(to_ebx((int)network_race_cars[current_racer].prev_x));
        outgoing_ring->data[to_bx(wi) & 4095] = val;
        ++outgoing_ring->write_index;
        PUSH((short)network_race_cars[current_racer].prev_y >> 8);
        PUSH(((short)network_race_cars[current_racer].prev_y & 0xff));
        PUSH(network_race_cars[current_racer].animation_frame);
        PUSH(0xff);
        race_sending_state = 1;
        flush_network_output();
        if (race_control_pending > 0) {
            poll_race_controls();
            race_control_pending = 0;
        }
        race_sending_state = 0;
        if (network_io_mode == 2)
            next_network_send_tick = race_total_ticks + 1;
        if (network_io_mode == 1)
            next_network_send_tick = race_total_ticks + 2;
        if (network_io_mode == 3 || network_io_mode == 4)
            next_network_send_tick = race_total_ticks + 3;
    }
}

void read_network_packet(void)
{
    int index;

    for (index = 0; index < 19; ++index) {
        network_packet[index] =
            incoming_rings[network_peer]->data[
                (incoming_rings[network_peer]->read_index + index) & 4095];
    }
    for (index = 0; index < 19; ++index) {
        incoming_rings[network_peer]->data[
            incoming_rings[network_peer]->read_index++ & 4095] = 0;
    }
    network_packet_ready = 1;
}

void apply_network_race_packet(void)
{
    if (network_packet_ready) {
        if (network_packet[18] == 0xff) {
            network_race_cars[network_racer].lap = (network_packet[7] & 0xff) >> 4;
            network_race_cars[network_racer].finished =
                ((network_packet[7] & 0xff) >> 3) & 1;
            race_cars[network_racer].damage = network_packet[2];
            race_cars[network_racer].damage += network_packet[3] << 8;
            race_cars[network_racer].damage <<= 4;
            race_cars[network_racer].turbo_fuel = network_packet[4];
            race_cars[network_racer].turbo_fuel <<= 10;
            race_cars[network_racer].ammo = network_packet[5];
            race_cars[network_racer].ammo <<= 10;
            race_cars[network_racer].money_pickups = network_packet[6];
            network_race_cars[network_racer].checkpoint = network_packet[8];
            network_race_cars[network_racer].x = network_packet[9] * 256.0;
            network_race_cars[network_racer].x += network_packet[10];
            network_race_cars[network_racer].y = network_packet[11] * 256.0;
            network_race_cars[network_racer].y += network_packet[12];
            network_race_cars[network_racer].prev_x = network_packet[13] * 256.0;
            network_race_cars[network_racer].prev_x += network_packet[14];
            network_race_cars[network_racer].prev_y = network_packet[15] * 256.0;
            network_race_cars[network_racer].prev_y += network_packet[16];
            network_race_cars[network_racer].animation_frame = network_packet[17];
            network_race_cars[network_racer].angle =
                network_race_cars[network_racer].animation_frame * 3.75;
            network_race_cars[network_racer].sprite_offset =
                network_racer * 0x25800
                + network_race_cars[network_racer].animation_frame * 1600;
        }
        network_packet_ready = 0;
    }
}

void clear_race_network_buffers(void)
{
    wait_network_drain();
    network_receive_ring->read_index = network_receive_ring->write_index = 0;
    outgoing_ring->read_index = outgoing_ring->write_index = 0;
    incoming_rings[0]->write_index = 0;
    incoming_rings[0]->read_index = 0;
    incoming_rings[1]->write_index = 0;
    incoming_rings[1]->read_index = 0;
    incoming_rings[2]->write_index = 0;
    incoming_rings[2]->read_index = 0;
    incoming_rings[3]->write_index = 0;
    incoming_rings[3]->read_index = 0;
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    memset(incoming_rings[0]->data, 0, sizeof(incoming_rings[0]->data));
    memset(incoming_rings[1]->data, 0, sizeof(incoming_rings[1]->data));
    memset(incoming_rings[2]->data, 0, sizeof(incoming_rings[2]->data));
    memset(incoming_rings[3]->data, 0, sizeof(incoming_rings[3]->data));
    memset(outgoing_ring->data, 0, sizeof(outgoing_ring->data));
}

void _wait_hblank_one(void);
#pragma aux _wait_hblank_one = \
    "mov dx, 0x3da" \
    "l1: in al, dx" \
    "test al, 1" \
    "jnz l1" \
    "l2: in al, dx" \
    "test al, 1" \
    "jz l2" \
    modify exact [eax edx];

void wait_vga_hblank(int count)
{
    int i;
    for (i = 0; i < count; ++i)
        _wait_hblank_one();
}


extern volatile int race_network_input_active;
extern int network_receive_retries;
extern int network_last_input_index;
extern int network_peer_last_tick[4];
extern int network_race_disconnected;
extern int network_race_aborted;
void wait_display_blank_intervals(int count);

unsigned netin_gen_u4(void);
void netin_use_u4(unsigned x);
#pragma aux netin_gen_u4 = "" parm nomemory [] value [eax] modify nomemory exact [eax];
#pragma aux netin_use_u4 = "" parm nomemory [eax] modify nomemory exact [eax];
int netin_to_edx(int v);
#pragma aux netin_to_edx = "" parm nomemory [edx] value [edx] modify nomemory exact [edx];
void *netin_to_eax_p(void *v);
#pragma aux netin_to_eax_p = "" parm nomemory [eax] value [eax] modify nomemory exact [eax];
void netin_clob_eax(void);
#pragma aux netin_clob_eax = "" parm nomemory [] modify nomemory exact [eax];
#define U4() netin_use_u4(netin_gen_u4())

void receive_network_race_inputs(void)
{
    int timed_out;
    unsigned timeout_end;
    int i;

    race_network_input_active = 0;
    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        network_peer = network_racer;
        if (network_io_mode == 1 || network_io_mode == 3 || network_io_mode == 4)
            network_peer = 0;
        if (network_racer != current_racer) {
            for (i = 0; i < 16; ++i)
                network_race_cars[network_racer].control_flags[i] = 0;
            network_packet_ready = 0;
            race_loop_index = 0;
            network_receive_retries = 16;
            network_last_input_index = 0;
            while (race_loop_index < pending_race_ticks
                   && race_loop_index < 16
                   && network_race_aborted == 0
                   && network_receive_retries > 0
                   && network_race_disconnected == 0) {
                --network_receive_retries;
                poll_network_input();
                if (incoming_rings[network_peer]->read_index != incoming_rings[network_peer]->write_index) {
                    network_peer_last_tick[network_racer] = race_total_ticks;
                    if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] > 0x7f) {
                        if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xfe) {
                            timeout_end = timer_get_ticks() + 2;
                            timed_out = 0;
                            while (incoming_rings[network_peer]->data[(incoming_rings[network_peer]->read_index + 18) & 4095] != 0xff
                                   && !timed_out) {
                                poll_network_input();
                                if (timer_get_ticks() > timeout_end) {
                                    timed_out = 1;
                                    {
                                        int p0 = netin_to_edx(network_peer);
                                        incoming_rings[p0]->data[((struct NetworkRing *)netin_to_eax_p(incoming_rings[p0]))->read_index++ & 4095] = 0;
                                    }
                                }
                            }
                            if (timed_out != 1)
                                read_network_packet();
                        }
                        if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xd3
                            || incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xc5) {
                            timeout_end = timer_get_ticks() + 2;
                            timed_out = 0;
                            while (incoming_rings[network_peer]->data[(incoming_rings[network_peer]->read_index + 7) & 4095] != 0xff
                                   && !timed_out) {
                                poll_network_input();
                                if (timer_get_ticks() > timeout_end) {
                                    timed_out = 1;
                                    {
                                        int p1 = netin_to_edx(network_peer);
                                        incoming_rings[p1]->data[((struct NetworkRing *)netin_to_eax_p(incoming_rings[p1]))->read_index++ & 4095] = 0;
                                    }
                                }
                            }
                            if (timed_out != 1)
                                incoming_rings[network_peer]->read_index += 8;
                        }
                        if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xfd) {
                            network_race_aborted = 1;
                            incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                        }
                        if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xfc) {
                            network_race_disconnected = 1;
                            incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                        }
                    } else {
                        network_race_cars[network_racer].control_flags[race_loop_index] =
                            incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095];
                        incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                        network_last_input_index = race_loop_index++;
                    }
                } else {
                    wait_display_blank_intervals(4);
                }
            }
            U4(); U4(); U4(); U4(); U4(); U4(); U4(); U4(); U4(); U4(); U4();
            while (incoming_rings[network_peer]->read_index != incoming_rings[network_peer]->write_index) {
                if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] > 0x7f) {
                    if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xfe) {
                        timeout_end = timer_get_ticks() + 2;
                        timed_out = 0;
                        while (incoming_rings[network_peer]->data[(incoming_rings[network_peer]->read_index + 18) & 4095] != 0xff
                               && !timed_out) {
                            poll_network_input();
                            if (timer_get_ticks() > timeout_end) {
                                timed_out = 1;
                                incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                            }
                        }
                        if (timed_out != 1)
                            read_network_packet();
                    } else if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xd3
                               || incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xc5) {
                        timeout_end = timer_get_ticks() + 2;
                        timed_out = 0;
                        while (incoming_rings[network_peer]->data[(incoming_rings[network_peer]->read_index + 7) & 4095] != 0xff
                               && !timed_out) {
                            poll_network_input();
                            if (timer_get_ticks() > timeout_end) {
                                timed_out = 1;
                                incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                            }
                        }
                        if (timed_out != 1)
                            incoming_rings[network_peer]->read_index += 8;
                    } else if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xfd) {
                        network_race_aborted = 1;
                        incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                    } else if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] == 0xfc) {
                        network_race_disconnected = 1;
                        incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                    } else {
                        incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                    }
                } else {
                    if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] & 0x10)
                        network_race_cars[network_racer].control_flags[(netin_clob_eax(), network_last_input_index)] |= 0x10;
                    if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] & 0x20)
                        network_race_cars[network_racer].control_flags[(netin_clob_eax(), network_last_input_index)] |= 0x20;
                    if (incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index & 4095] & 0x40)
                        network_race_cars[network_racer].control_flags[(netin_clob_eax(), network_last_input_index)] |= 0x40;
                    incoming_rings[network_peer]->data[incoming_rings[network_peer]->read_index++ & 4095] = 0;
                }
            }
            U4();
            apply_network_race_packet();
            incoming_rings[network_peer]->read_index = incoming_rings[network_peer]->write_index;
        }
    }
    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        if (network_racer != current_racer
            && network_peer_last_tick[network_racer] + 700 < race_total_ticks)
            network_race_disconnected = 1;
    }
    race_network_input_active = 1;
}

int warp_demo_hold_eax(int v);
#pragma aux warp_demo_hold_eax = "" parm [eax] value [eax] modify nomemory exact [];
int warp_demo_hold_esi(int v);
#pragma aux warp_demo_hold_esi = "" parm [esi] value [esi] modify nomemory exact [];

void run_fullscreen_warp_demo_unused(void)
{
    int *cos_tbl, *sin_tbl;
    unsigned char *buf;
    int sine_index, cosine_index;
    int dy, dx;
    int phase, step_y, step_x, pos, base, y, x, angle, u, row_off;

    sin_tbl = allocate_memory(3601 * sizeof(int));
    cos_tbl = allocate_memory(3601 * sizeof(int));
    phase = 0;
    buf = allocate_memory(0x1f400);
    memset(buf, 0, 0x1f400);
    memcpy(buf + 0x7d00, VGA_FRAMEBUFFER, SCREEN_SIZE);
    for (sine_index = 0; sine_index < 3600; ++sine_index)
        sin_tbl[sine_index] = (int)(sin(sine_index * 0.0175) * 1024.0);
    for (cosine_index = 0; cosine_index < 3600; ++cosine_index)
        cos_tbl[cosine_index] = (int)(cos(cosine_index * 0.0175) * 1024.0);
    for (;;) {
        if (key_esc_pressed) break;
        phase += 3;
        if (phase >= 360)
            phase -= 360;
        step_y = sin_tbl[phase * 2] * 2 + 4000;
        step_x = sin_tbl[phase + 125] * 2 + 4000;
        pos = phase;
        base = phase * 2;
        for (y = 0, row_off = 0; y < 200; ) {
            pos += step_y;
            if (pos >= 0x5a000)
                pos -= 0x5a000;
            ++base;
            angle = phase + 75;
            u = sin_tbl[base] * 359;
            for (x = 0; x < 320; ++x) {
                if (++angle >= 360)
                    angle -= 360;
                dy = (sin_tbl[((sin_tbl[angle] * 359 + pos) >> 10) + 360] * 5) >> 10;
                dx = (sin_tbl[(u >> 10) + 360] * 5) >> 10;
                u += step_x;
                if (u >= 0x5a000)
                    u -= 0x5a000;
                VGA_FRAMEBUFFER[row_off + x] = *(buf + (y + dy) * 320 + x + dx + 0x7d00);
            }
            y = warp_demo_hold_eax(y) + 1;
            row_off = warp_demo_hold_esi(row_off) + 320;
        }
    }
    free_memory(sin_tbl);
    free_memory(cos_tbl);
    free_memory(buf);
    key_esc_pressed = 0;
}

void initialize_trig_tables(void)
{
    int cosine_index;
    int sine_index;

    warp_sin_table = allocate_memory(3601 * sizeof(*warp_sin_table));
    warp_cos_table = allocate_memory(3601 * sizeof(*warp_cos_table));
    for (sine_index = 0; sine_index < 3600; ++sine_index) {
        warp_sin_table[sine_index] = (int)(sin(sine_index * 0.0175) * 1024.0);
    }
    for (cosine_index = 0; cosine_index < 3600; ++cosine_index) {
        warp_cos_table[cosine_index] = (int)(cos(cosine_index * 0.0175) * 1024.0);
    }
}

void release_auxiliary_buffers(void)
{
    free_memory(warp_sin_table);
    free_memory(warp_cos_table);
    key_esc_pressed = 0;
}

extern int warp_phase;

#ifdef __WATCOMC__
void copy_warp_block(const unsigned char *source, unsigned char *destination);
#pragma aux copy_warp_block = \
    "movsw" \
    "add edi,318" \
    "add esi,510" \
    "movsw" \
    parm [esi] [edi] modify [esi edi];
#else
static void copy_warp_block(const unsigned char *source, unsigned char *destination)
{
    memcpy(destination, source, 2);
    memcpy(destination + 320, source + 512, 2);
}
#endif

#ifdef __WATCOMC__
void clear_warp_block(unsigned char *destination);
#pragma aux clear_warp_block = \
    "xor ax,ax" \
    "stosw" \
    "add edi,318" \
    "stosw" \
    parm [edi] modify [eax edi];
#else
static void clear_warp_block(unsigned char *destination)
{
    memset(destination, 0, 2);
    memset(destination + 320, 0, 2);
}
#endif

void draw_warped_view(void)
{
    int index;
    int step_y;
    int offset_y;
    int base;
    int position;
    int step_x;
    int y;
    int x;
    int angle;
    int u;
    int dx;
    int sx;
    int sy;
    int offset;
    unsigned char *row;
    unsigned char *screen;

    screen = VGA_FRAMEBUFFER;
    warp_phase += 3;
    if (warp_phase >= 360)
        warp_phase -= 360;
    step_y = warp_sin_table[warp_phase * 2] * 2 + 4000;
    row = VGA_FRAMEBUFFER;
    step_x = warp_sin_table[warp_phase + 125] * 2 + 4000;
    position = warp_phase;
    base = position * 2;
    for (offset = 0; offset != 0x19000; offset += 0x200) {
        memcpy(row, race_frame_buffer + 0x60 + offset, hud_panel_width);
        row += 320;
    }
    for (y = 0; y < 200; y += 2) {
        position += step_y;
        if (position >= 0x5a000)
            position -= 0x5a000;
        ++base;
        angle = warp_phase + 75;
        u = warp_sin_table[base] << 8;
        screen += hud_panel_width;
        for (x = hud_panel_width; x < 320; x += 2) {
            if (++angle >= 360)
                angle -= 360;
            index = ((warp_sin_table[angle] << 8) + position) >> 10;
            offset_y = warp_sin_table[index + 360] >> 7;
            index = u >> 10;
            dx = warp_sin_table[index + 360] >> 8;
            u += step_x;
            if (u >= 0x5a000)
                u -= 0x5a000;
            sx = dx + x;
            if (sx >= hud_panel_width && sx < 319) {
                sy = y + offset_y;
                if (sy >= 0 && sy < 199) {
                    copy_warp_block(race_frame_buffer + 0x60 + sy * 512 + x + dx, screen);
                    goto next;
                }
            }
            clear_warp_block(screen);
next:
            screen += 2;
        }
        screen += 320;
    }
}

extern int interlace_phase;

int interlace_hold_ecx(int v);
#pragma aux interlace_hold_ecx = "" parm [ecx] value [ecx] modify exact [];
int interlace_hold_edx(int v);
#pragma aux interlace_hold_edx = "" parm [edx] value [edx] modify exact [];
int interlace_hold_eax(int v);
#pragma aux interlace_hold_eax = "" parm [eax] value [eax] modify nomemory exact [];
int interlace_barrier_eax(int v);
#pragma aux interlace_barrier_eax = "" parm [eax] value [eax] modify exact [];
int interlace_barrier_eax_edx(int v);
#pragma aux interlace_barrier_eax_edx = "" parm [eax] value [eax] modify exact [edx];
int interlace_hold_ebx(int v);
#pragma aux interlace_hold_ebx = "" parm [ebx] value [ebx] modify nomemory exact [];

#ifdef __WATCOMC__
void blit_interlaced_frame(int margin, int x0, int y0, const unsigned char *src, int dst_off);
#pragma aux blit_interlaced_frame = \
    "mov ecx, 201" \
    "sub ecx, edi" \
    "mov edi, 320" \
    "add ebx, edx" \
    "sub edi, eax" \
    "add ebx, 0a0000h" \
    "add edi, edx" \
    "sar ecx, 1" \
    "sar edi, 1" \
    "row_loop:" \
    "mov edx, edi" \
    "col_loop:" \
    "mov ch, [esi]" \
    "mov [ebx], ch" \
    "inc esi" \
    "inc esi" \
    "inc ebx" \
    "inc ebx" \
    "dec edx" \
    "jnz col_loop" \
    "add ebx, 320" \
    "add ebx, eax" \
    "add esi, 704" \
    "add esi, eax" \
    "dec cl" \
    "jnz row_loop" \
    parm [eax] [edx] [edi] [esi] [ebx] modify [eax ebx ecx edx esi edi];
#else
static void blit_interlaced_frame(int margin, int x0, int y0, const unsigned char *src, int dst_off)
{
    unsigned char *dst = VGA_FRAMEBUFFER + dst_off + x0;
    unsigned char rows = (unsigned char)((201 - y0) >> 1);
    unsigned cols = (unsigned)((320 - margin + x0) >> 1);

    do {
        unsigned c = cols;
        do {
            *dst = *src;
            src += 2;
            dst += 2;
        } while (--c != 0);
        dst += 320 + margin;
        src += 704 + margin;
    } while (--rows != 0);
}
#endif

void present_interlaced_race_frame(void)
{
    int y0, x0, row;
    unsigned char *dst;
    int offset;

    if (interlace_phase == 0) { x0 = 0; y0 = 0; }
    if (interlace_phase == 1) { x0 = 1; y0 = 1; }
    if (interlace_phase == 2) { x0 = 1; y0 = 0; }
    if (interlace_phase == 3) { x0 = 0; y0 = 1; }
    offset = 0x60;
    if (hud_panel_width > 0) {
        dst = VGA_FRAMEBUFFER;
        for (row = 0; row < 200; ++row) {
            memcpy(dst, race_frame_buffer + offset, hud_panel_width);
            dst += 320;
            offset += 512;
        }
    }
    {
        int dst_off = hud_panel_width + ((y0 << 8) + (y0 << 6));
        int sy = interlace_barrier_eax(y0 << 9);
        int margin = interlace_hold_ecx(hud_panel_width);
        sy = interlace_barrier_eax_edx(sy + 0x60);
        {
            int x = interlace_hold_edx(x0);
            blit_interlaced_frame(margin, x, y0, race_frame_buffer + (sy + margin + x), dst_off);
        }
    }
    {
        int phase = interlace_hold_eax(interlace_phase) + 1;
        interlace_phase = phase;
        if (phase > 3)
            interlace_phase = interlace_hold_ebx(0);
    }
}

void fade_race_screen_and_audio_out(void)
{
    int color, level, red, green, blue;

    for (color = 0; color < 256; ++color) {
        outp(VGA_DAC_READ_INDEX, color);
        red = inp(VGA_DAC_DATA);
        race_palette[color * 3] = red;
        green = inp(VGA_DAC_DATA);
        race_palette[color * 3 + 1] = green;
        blue = inp(VGA_DAC_DATA);
        race_palette[color * 3 + 2] = blue;
    }
    for (level = 40; level >= 0; --level) {
        for (color = 0; color < 256; ++color)
            set_palette_bgr(
                (unsigned char)(int)(race_palette[color * 3 + 2] * (level / 40.0)),
                (unsigned char)(int)(race_palette[color * 3 + 1] * (level / 40.0)),
                (unsigned char)(int)(race_palette[color * 3] * (level / 40.0)),
                (unsigned char)color);
        wait_for_tick();
        set_master_gain((int)(level * 1638.4));
    }
}

void load_race_palette_and_ramp(void)
{
    int color, component;

    for (color = 0; color < 256; ++color) {
        component = color;
        component *= 3;
        set_palette_bgr(race_palette[component + 2], race_palette[component + 1], race_palette[component], (unsigned char)color);
        normalized_race_palette[color][0] = fixed_divide((int)race_palette[component] << 16, 63 << 16);
        normalized_race_palette[color][1] = fixed_divide((int)race_palette[component + 1] << 16, 63 << 16);
        normalized_race_palette[color][2] = fixed_divide((int)race_palette[component + 2] << 16, 63 << 16);
    }
}


void prepare_race_palette(void)
{
    int color, component;

    for (color = 0; color < 256; ++color) {
        set_palette_bgr(0, 0, 0, (unsigned char)color);
        component = color;
        component *= 3;
        normalized_race_palette[color][0] = fixed_divide((int)race_palette[component] << 16, 63 << 16);
        normalized_race_palette[color][1] = fixed_divide((int)race_palette[component + 1] << 16, 63 << 16);
        normalized_race_palette[color][2] = fixed_divide((int)race_palette[component + 2] << 16, 63 << 16);
    }
}

void normalize_race_palette(void)
{
    int color, component;

    for (color = 0; color < 256; ++color) {
        component = color;
        component *= 3;
        normalized_race_palette[color][0] = fixed_divide((int)race_palette[component] << 16, 63 << 16);
        normalized_race_palette[color][1] = fixed_divide((int)race_palette[component + 1] << 16, 63 << 16);
        normalized_race_palette[color][2] = fixed_divide((int)race_palette[component + 2] << 16, 63 << 16);
    }
}

void fade_race_palette_out_step(void)
{
    int color, component, red, green, blue;

    ++race_palette_fade_step;
    for (color = 0; color < 256; ++color) {
        component = color;
        component *= 3;
        red = (((int)race_palette[component] << 16) -
               fixed_multiply_rounded(normalized_race_palette[color][0],
                                      race_palette_fade_step << 16) + 32768) >> 16;
        green = (((int)race_palette[component + 1] << 16) -
                 fixed_multiply_rounded(normalized_race_palette[color][1],
                                        race_palette_fade_step << 16) + 32768) >> 16;
        blue = (((int)race_palette[component + 2] << 16) -
                fixed_multiply_rounded(normalized_race_palette[color][2],
                                       race_palette_fade_step << 16) + 32768) >> 16;
        set_palette_bgr((unsigned char)blue, (unsigned char)green,
                        (unsigned char)red, (unsigned char)color);
    }
}

void fade_race_palette_in_step(void)
{
    int color, red, green, blue;

    ++race_palette_fade_step;
    for (color = 0; color < 256; ++color) {
        red = (fixed_multiply_rounded(normalized_race_palette[color][0],
                                      race_palette_fade_step << 16) + 32768) >> 16;
        green = (fixed_multiply_rounded(normalized_race_palette[color][1],
                                        race_palette_fade_step << 16) + 32768) >> 16;
        blue = (fixed_multiply_rounded(normalized_race_palette[color][2],
                                       race_palette_fade_step << 16) + 32768) >> 16;
        set_palette_bgr((unsigned char)blue, (unsigned char)green,
                        (unsigned char)red, (unsigned char)color);
    }
}

extern unsigned char saved_race_palette[768];
extern float outro_palette[256][3];
extern float zoom_speed;
extern float zoom_angle;
extern int zoom_width, zoom_step, zoom_row, zoom_scale, zoom_accum, zoom_span;
extern volatile int race_frame_ticks, race_total_ticks, next_network_send_tick;

#ifdef __WATCOMC__
void clear_zoom_left(int row, int x);
#pragma aux clear_zoom_left = \
    "add ebx,edx" \
    "mov cl,10" \
    "xor al,al" \
    "left:" \
    "or dx,dx" \
    "jl skip" \
    "mov [ebx],al" \
    "skip:" \
    "inc ebx" \
    "inc dx" \
    "dec cl" \
    "jnz left" \
    parm [ebx] [edx] modify [eax ebx ecx edx esi];
#else
static void clear_zoom_left(int row, int x)
{
    unsigned char *dst = VGA_FRAMEBUFFER + (row - 0xa0000) + x;
    short cur = (short)x;
    int count;

    for (count = 0; count < 10; ++count) {
        if (cur >= 0)
            *dst = 0;
        ++dst;
        ++cur;
    }
}
#endif

#ifdef __WATCOMC__
void scale_zoom_row(int dest, const unsigned char *source, int step);
#pragma aux scale_zoom_row = \
    "mov ecx,256" \
    "pixel:" \
    "mov al,[ebx]" \
    "add dh,dl" \
    "mov [edi],al" \
    "adc edi,0" \
    "inc ebx" \
    "dec ecx" \
    "jnz pixel" \
    parm [edi] [ebx] [edx] modify [eax ebx ecx edx esi edi];
#else
static void scale_zoom_row(int dest, const unsigned char *source, int step)
{
    unsigned char *dst = VGA_FRAMEBUFFER + (dest - 0xa0000);
    unsigned char frac = (unsigned char)((step >> 8) & 0xff);
    unsigned char inc = (unsigned char)(step & 0xff);
    int count;

    for (count = 0; count < 256; ++count) {
        unsigned sum = (unsigned)frac + (unsigned)inc;
        frac = (unsigned char)sum;
        *dst = source[count];
        if (sum > 0xff)
            ++dst;
    }
}
#endif

#ifdef __WATCOMC__
void clear_zoom_right(int row, int x);
#pragma aux clear_zoom_right = \
    "add ebx,edx" \
    "mov cl,10" \
    "xor al,al" \
    "right:" \
    "cmp dx,255" \
    "jg done" \
    "mov [ebx],al" \
    "inc ebx" \
    "inc dx" \
    "dec cl" \
    "jnz right" \
    "done:" \
    parm [ebx] [edx] modify [eax ebx ecx edx];
#else
static void clear_zoom_right(int row, int x)
{
    unsigned char *dst = VGA_FRAMEBUFFER + (row - 0xa0000) + x;
    short cur = (short)x;
    int count;

    for (count = 0; count < 10; ++count) {
        if (cur > 255)
            break;
        *dst = 0;
        ++dst;
        ++cur;
    }
}
#endif

/* Zero-byte N_TEMP ShellSort tie-break guides for Watcom 10.6. */
double gen_u8(void);
#pragma aux gen_u8 = "" value [8087] modify nomemory exact [8087];
void use_u8(double x);
#pragma aux use_u8 = "" parm [8087] modify nomemory exact [8087];
#define U8() use_u8(gen_u8())

void play_race_intro_effect(void)
{
    int gray, i, r, g, b, k, blend, gain, n;

    memcpy(saved_race_palette, track_palette, 768);
    n = 256;
    for (blend = 0; blend < 256; blend += 8) {
        i = 0;
        do {
            if (i >= current_racer * 10 + 15 && i <= current_racer * 10 + 24) {
                int c = i;
                c *= 3;
                r = (saved_race_palette[c] * blend + 128) >> 8;
                g = (saved_race_palette[c + 1] * blend + 128) >> 8;
                b = (saved_race_palette[c + 2] * blend + 128) >> 8;
                outro_palette[i][0] = r / 90.0f;
                outro_palette[i][1] = g / 90.0f;
                outro_palette[i][2] = b / 90.0f;
            }
            if (i < current_racer * 10 + 15 || i > current_racer * 10 + 24) {
                int c = i;
                c *= 3;
                gray = (saved_race_palette[c + 1] * 58.8 +
                        saved_race_palette[c] * 29.9 +
                        saved_race_palette[c + 2] * 11.3) / 100.0;
                r = (gray * blend + 128) >> 8;
                outro_palette[i][0] = r / 90.0f;
                outro_palette[i][1] = r / 90.0f;
                outro_palette[i][2] = r / 90.0f;
            }
            ++i;
        } while (i < n);
    }
    memset(VGA_FRAMEBUFFER, 0, SCREEN_SIZE);
    for (k = 0; k < 200; ++k)
        memcpy(&archive_scratch[k * 256], race_frame_buffer + k * 512 + 160, 256);
    for (k = 0; k < 200; ++k)
        memcpy(&archive_scratch[0xc900 + k * 64], race_frame_buffer + k * 512 + 96, 64);
    memset(&archive_scratch[0xc800], 0, 256);
    zoom_speed = 0.9f;
    zoom_angle = 1.0f;
    race_frame_ticks = 0;
    while (1) {
        for (gray = 0; gray < 256; ++gray) {
            set_palette_bgr(
                (unsigned char)(outro_palette[gray][2] * zoom_angle),
                (unsigned char)(outro_palette[gray][1] * zoom_angle),
                (unsigned char)(outro_palette[gray][0] * zoom_angle),
                (unsigned char)gray);
        }
        gain = (int)zoom_angle * 728;
        if (gain > 0xffff)
            gain = 0xffff;
        set_master_gain(gain);
        zoom_step = 51200.0 / (sin(zoom_angle * 3.14159265359 / 180.0) * 200.0);
        zoom_scale = cos(zoom_angle * 3.14159265359 / 180.0) * 170.0;
        zoom_row = 0xa0040;
        zoom_accum = 0;
        {
            unsigned char *dst = VGA_FRAMEBUFFER;
            int off = 0xc940;
            do {
                memcpy(dst, &archive_scratch[off - (int)(zoom_angle / 1.4)], (int)(zoom_angle / 1.4));
                off += 64;
                dst += 320;
            } while (off != 0xfb40);
        }
        for (i = 0; i < 200; ++i) {
            zoom_span = zoom_accum & ~0xff;
            if (zoom_span > 0xc800)
                zoom_span = 0xc800;
            zoom_width = zoom_span * zoom_scale >> 16;
            clear_zoom_left(zoom_row, (zoom_span * zoom_scale >> 17) - 10);
            scale_zoom_row(zoom_row + (zoom_width >> 1), &archive_scratch[zoom_span - 1], 255 - zoom_width);
            clear_zoom_right(zoom_row, (zoom_width >> 1) + 255 - zoom_width);
            zoom_row += 320;
            zoom_accum += zoom_step;
        }
        if (zoom_angle == 90.0f)
            break;
        for (gray = 0; gray <= race_frame_ticks; ++gray)
            zoom_speed *= 1.02;
        zoom_angle += zoom_speed;
        if (zoom_angle > 90.0f)
            zoom_angle = 90.0f;
        race_frame_ticks = 0;
        wait_for_tick();
    }
    for (i = 0; i < 20; ++i)
        wait_for_tick();
    for (blend = 256; blend >= 0; blend -= 50) {
        for (i = 0; i < 256; ++i) {
            r = ((int)(saved_race_palette[i * 3] * 1.7 * (256 - blend)) + saved_race_palette[i * 3] * blend + 128) >> 8;
            g = ((int)(saved_race_palette[i * 3 + 1] * 1.7 * (256 - blend)) + saved_race_palette[i * 3 + 1] * blend + 128) >> 8;
            b = ((int)(saved_race_palette[i * 3 + 2] * 1.7 * (256 - blend)) + saved_race_palette[i * 3 + 2] * blend + 128) >> 8;
            if (r > 63) r = 63;
            if (g > 63) g = 63;
            if (b > 63) b = 63;
            if (i >= current_racer * 10 + 15 && i <= current_racer * 10 + 24)
                set_palette_bgr(b, g, r, i);
        }
        U8();
        wait_for_tick();
    }
    for (blend = 256; blend >= 0; blend -= 10) {
        for (i = 0; i < 256; ++i) {
            r = ((int)(saved_race_palette[i * 3] * 1.7 * blend) + saved_race_palette[i * 3] * (256 - blend) + 128) >> 8;
            g = ((int)(saved_race_palette[i * 3 + 1] * 1.7 * blend) + saved_race_palette[i * 3 + 1] * (256 - blend) + 128) >> 8;
            b = ((int)(saved_race_palette[i * 3 + 2] * 1.7 * blend) + saved_race_palette[i * 3 + 2] * (256 - blend) + 128) >> 8;
            if (r > 63) r = 63;
            if (g > 63) g = 63;
            if (b > 63) b = 63;
            if (i >= current_racer * 10 + 15 && i <= current_racer * 10 + 24)
                set_palette_bgr(b, g, r, i);
        }
        wait_for_tick();
    }
    U8(); U8();
    for (i = 0; i < 50; ++i)
        wait_for_tick();
    for (blend = 0; blend < 256; blend += 8) {
        for (i = 0; i < 256; ++i) {
            if (i < current_racer * 10 + 15 || i > current_racer * 10 + 24) {
                gray = (saved_race_palette[i * 3 + 1] * 58.8 +
                        saved_race_palette[i * 3] * 29.9 +
                        saved_race_palette[i * 3 + 2] * 11.3) / 100.0;
                r = (saved_race_palette[i * 3] * blend + gray * (256 - blend) + 128) >> 8;
                g = (saved_race_palette[i * 3 + 1] * blend + gray * (256 - blend) + 128) >> 8;
                b = (saved_race_palette[i * 3 + 2] * blend + gray * (256 - blend) + 128) >> 8;
                set_palette_bgr(b, g, r, i);
            }
        }
        wait_for_tick();
    }
    race_palette_fade_step = 63;
    race_frame_ticks = 0;
    pending_race_ticks = race_frame_ticks;
    race_total_ticks = 0;
    race_total_ticks = next_network_send_tick;
    last_overlay_tick = race_total_ticks;
    U8(); U8(); U8(); U8(); U8();
}

void clear_vga(void)
{
    memset(VGA_FRAMEBUFFER, 0, SCREEN_SIZE);
}

extern int outro_zoom_active;
extern void *memset_call(void *dst, int val, unsigned len);

void initialize_outro_zoom(void)
{
    int color, component;

    zoom_speed = 0.02f;
    zoom_angle = 57.0f;
    outro_zoom_active = 1;
    for (color = 0; color < 256; ++color) {
        component = color;
        component *= 3;
        outro_palette[color][0] = track_palette[component] / 90.0f;
        outro_palette[color][1] = track_palette[component + 1] / 90.0f;
        outro_palette[color][2] = track_palette[component + 2] / 90.0f;
    }
    memset_call(archive_scratch, 0, 256);
    memset_call(VGA_FRAMEBUFFER, 0, SCREEN_SIZE);
}



void clear_zoom_left(int row, int x);

void scale_zoom_row(int dest, const unsigned char *source, int step);

void clear_zoom_right(int row, int x);

void draw_zoomed_horizon(void)
{
    for (race_loop_index = 0; race_loop_index < 200; ++race_loop_index)
        memcpy(&archive_scratch[race_loop_index * 256 + 256],
               race_frame_buffer + race_loop_index * 512 + 160, 256);
    zoom_step = 51200.0 / (sin(zoom_angle * 3.14159265359 / 180.0) * 200.0);
    zoom_scale = cos(zoom_angle * 3.14159265359 / 180.0) * 170.0;
    zoom_row = 0xa0020;
    race_loop_index = 0;
    zoom_accum = zoom_step * 200;
    for (; race_loop_index < 200; zoom_row += 320, zoom_accum -= zoom_step, ++race_loop_index) {
        zoom_span = zoom_accum & ~0xff;
        if (zoom_span > 0xc900)
            zoom_span = 0xc900;
        zoom_width = zoom_span * zoom_scale >> 16;
        clear_zoom_left(zoom_row, (zoom_span * zoom_scale >> 17) - 10);
        scale_zoom_row(zoom_row + (zoom_width >> 1), &archive_scratch[0xc900 - zoom_span], 255 - zoom_width);
        clear_zoom_right(zoom_row, (zoom_width >> 1) + 255 - zoom_width);
    }
}

extern int zoom_hud_width;




#ifdef __WATCOMC__
void copy_outro_block(const unsigned char *source, unsigned char *destination);
#pragma aux copy_outro_block = \
    "movsw" \
    "add edi,318" \
    "add esi,318" \
    "movsw" \
    parm [esi] [edi] modify [esi edi];
#else
static void copy_outro_block(const unsigned char *source, unsigned char *destination)
{
    memcpy(destination, source, 2);
    memcpy(destination + 320, source + 320, 2);
}
#endif

#ifdef __WATCOMC__
void clear_outro_block(unsigned char *destination);
#pragma aux clear_outro_block = \
    "xor ax,ax" \
    "stosw" \
    "add edi,318" \
    "stosw" \
    parm [edi] modify [eax edi];
#else
static void clear_outro_block(unsigned char *destination)
{
    memset(destination, 0, 2);
    memset(destination + 320, 0, 2);
}
#endif

/* Zero-byte register & N_TEMP ShellSort tie-break guides for Watcom 10.6. */
unsigned char *pin_eax_p(unsigned char *p);
#pragma aux pin_eax_p = "" parm [eax] value [eax] modify nomemory exact [];
unsigned char *pin_esi_p(unsigned char *p);
#pragma aux pin_esi_p = "" parm [esi] value [esi] modify nomemory exact [];
int pin_ecx_i(int x);
#pragma aux pin_ecx_i = "" parm [ecx] value [ecx] modify nomemory exact [];
double gen_u8(void);
void use_u8(double x);
#define U8() use_u8(gen_u8())

void play_race_outro_effect(void)
{
    int i;
    int y;
    unsigned char *screen;
    float scale;
    int x;
    int sx;
    int sy;
    int cur_y;
    int step_x;
    int step_y;
    int base_x;
    int cur_x;
    int row_y;
    int ox;
    int row_x;
    unsigned char *end_fl;
    int oy;
    unsigned char *end_c1;
    int base_y;

    U8(); U8(); U8(); U8(); U8();
    if (hud_panel_width == 64) {
        for (i = 0; i < 256; ++i) {
            int c = i;
            c *= 3;
            outro_palette[i][0] = (float)track_palette[c] / 90.0f;
            outro_palette[i][1] = (float)track_palette[c + 1] / 90.0f;
            outro_palette[i][2] = (float)track_palette[c + 2] / 90.0f;
        }
        {
            unsigned char *d1 = archive_scratch;
            int off = 0;
            end_c1 = d1 + 0xc800;
            do {
                memcpy(d1, pin_esi_p(race_frame_buffer + off) + 160, 256);
                d1 += 256;
                off += 512;
            } while (d1 != end_c1);
        }
        for (base_x = 0; base_x < 200; ++base_x)
            memcpy(&archive_scratch[base_x * 64 + 0xc900],
                   pin_eax_p(race_frame_buffer + base_x * 512) + 96, 64);
        {
            unsigned char *d3 = archive_scratch;
            unsigned char *b3 = d3 + 0xc700;
            end_fl = d3 + 0x6400;
            do {
                memcpy(&archive_scratch[0xc800], b3, 256);
                memcpy(b3, d3, 256);
                memcpy(d3, &archive_scratch[0xc800], 256);
                d3 += 256;
                b3 -= 256;
            } while (d3 != end_fl);
        }
        memset(&archive_scratch[0xc800], 0, 256);
        zoom_speed = 0.9f;
        zoom_angle = 90.0f;
        zoom_hud_width = 64;
        race_frame_ticks = 0;
        for (;;) {
            for (i = 0; i < 256; ++i)
                set_palette_bgr(
                    (unsigned char)(int)(outro_palette[i][2] * zoom_angle),
                    (unsigned char)(int)(outro_palette[i][1] * zoom_angle),
                    (unsigned char)(int)(outro_palette[i][0] * zoom_angle),
                    (unsigned char)i);
            set_master_gain((int)zoom_angle * 728);
            zoom_step = 51200.0 / (sin(zoom_angle * 3.14159265359 / 180.0) * 200.0);
            zoom_scale = cos(zoom_angle * 3.14159265359 / 180.0) * 170.0;
            zoom_row = 0xa0040;
            zoom_accum = zoom_step * 200;
            for (y = 0; y < 200; ++y)
                memcpy((unsigned char *)(zoom_row - 64 + y * 320),
                       &archive_scratch[y * 64 + 0xc940 - (int)(zoom_angle / 1.4)],
                       (int)(zoom_angle / 1.4));
            for (y = 0; y < 200; ++y)
                memset((unsigned char *)(zoom_row - 64 + y * 320 + (int)(zoom_angle / 1.4)),
                       0, zoom_hud_width - (int)(zoom_angle / 1.4));
            zoom_hud_width = (int)(zoom_angle / 1.4);
            for (y = 0; y < 200; zoom_row += 320, zoom_accum -= zoom_step, ++y) {
                zoom_span = zoom_accum & ~0xff;
                if (zoom_span > 0xc800)
                    zoom_span = 0xc800;
                zoom_width = zoom_span * zoom_scale >> 16;
                clear_zoom_left(zoom_row, (zoom_span * zoom_scale >> 17) - 10);
                scale_zoom_row(zoom_row + (zoom_width >> 1), &archive_scratch[zoom_span - 1], 255 - zoom_width);
                clear_zoom_right(zoom_row, (zoom_width >> 1) + 255 - zoom_width);
            }
            if (zoom_angle == 1.0f)
                break;
            for (i = 0; i <= race_frame_ticks; ++i)
                zoom_speed *= 1.02;
            zoom_angle -= zoom_speed;
            if (zoom_angle < 1.0f)
                zoom_angle = 1.0f;
            race_frame_ticks = 0;
            wait_for_tick();
        }
    } else {
        for (i = 0; i < 256; ++i) {
            int c = i;
            c *= 3;
            outro_palette[i][0] = (float)track_palette[c] / 150.0f;
            outro_palette[i][1] = (float)track_palette[c + 1] / 150.0f;
            outro_palette[i][2] = (float)track_palette[c + 2] / 150.0f;
        }
        for (y = 0; y < 200; ++y)
            memcpy(&archive_scratch[y * 320],
                   race_frame_buffer + y * 512 + 96, pin_ecx_i(320));
        for (i = 0; i < 600; ++i) {
            warp_cos_table[i] = cos(i * 0.01046666666666667) * 1024.0;
            warp_sin_table[i] = sin(i * 0.01046666666666667) * 1024.0;
        }
        scale = 8.0f;
        while (scale != 150.0f) {
            race_frame_ticks = 0;
            pending_race_ticks = race_frame_ticks;
            wait_for_tick();
            for (i = 0; i < 256; ++i)
                set_palette_bgr(
                    (unsigned char)(int)(outro_palette[i][2] * (150.0 - scale)),
                    (unsigned char)(int)(outro_palette[i][1] * (150.0 - scale)),
                    (unsigned char)(int)(outro_palette[i][0] * (150.0 - scale)),
                    (unsigned char)i);
            set_master_gain((int)(150.0 - scale) * 436);
            screen = VGA_FRAMEBUFFER;
            step_x = warp_cos_table[599 - ((int)scale - 8)] * 2;
            step_y = warp_sin_table[599 - ((int)scale - 8)] * 2;
            row_y = step_y >> 1;
            row_x = step_x >> 1;
            base_x = row_x;
            base_y = row_y;
            for (y = 0; y < 200; y += 2) {
                ox = row_y >> 10;
                row_y += step_y;
                oy = row_x >> 10;
                row_x += step_x;
                cur_x = base_x;
                cur_y = base_y;
                for (x = 0; x < 320; x += 2) {
                    sx = (cur_x >> 10) - ox;
                    cur_x += step_x;
                    sy = (cur_y >> 10) + oy;
                    cur_y += step_y;
                    if (sx > 0 && sx < 319 && sy > 0 && sy < 199)
                        copy_outro_block(&archive_scratch[(sy << 8) + (sy << 6) + sx], screen);
                    else
                        clear_outro_block(screen);
                    screen += 2;
                }
                screen += 320;
            }
            for (i = 0; i <= race_frame_ticks; ++i) {
                if (scale < 150.0f)
                    scale *= 1.04;
            }
            if (scale > 150.0f)
                scale = 150.0f;
        }
    }
    race_frame_ticks = 0;
    pending_race_ticks = race_frame_ticks;
    race_total_ticks = 0;
    race_total_ticks = next_network_send_tick;
    last_overlay_tick = race_total_ticks;
    U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8();
    U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); U8();
}

void update_picture_particles(void)
{
    int particle, step, created, x, y;

    created = 0;
    particle_settled_count = 0;
    for (particle = 0; particle < 969; ++particle) {
        if (sprite_particles[particle].phase == 100) {
            ++created;
            if (particle_spawn_progress < 3876 && created < 20) {
                copy_particle_rows(&sprite_particles[particle].pixels[0][0],
                                        message_overlay_buffer + particle_source_y * 204 +
                                        particle_source_x, 4, 204);
                x = particle_source_x + 57 + (hud_panel_width >> 1);
                y = particle_source_y + 64;
                sprite_particles[particle].x = particle_launch_x[particle_launch_index] << 16;
                sprite_particles[particle].y = 196 << 16;
                sprite_particles[particle].x_velocity =
                    fixed_divide((x << 16) -
                                 sprite_particles[particle].x, 70 << 16);
                sprite_particles[particle].y_velocity =
                    fixed_divide((y << 16) -
                                 sprite_particles[particle].y, 70 << 16);
                sprite_particles[particle].phase = 0;
                particle_spawn_progress += 4;
                particle_source_y += 4;
                if (particle_source_y == 76) {
                    particle_source_y = 0;
                    particle_source_x += 4;
                }
                ++particle_launch_index;
                if (particle_launch_index > 99)
                    particle_launch_index = 0;
            }
        } else {
            if (sprite_particles[particle].phase + particle_step_count < 70) {
                sprite_particles[particle].phase += particle_step_count;
                for (step = 0; step < particle_step_count; ++step)
                    sprite_particles[particle].x += sprite_particles[particle].x_velocity;
                for (step = 0; step < particle_step_count; ++step)
                    sprite_particles[particle].y += sprite_particles[particle].y_velocity;
                y = (sprite_particles[particle].y + 32768) >> 16;
                x = (sprite_particles[particle].x + 32768) >> 16;
                copy_particle_rows(
                    particle_frame_buffer + y * 320 + x,
                    &sprite_particles[particle].pixels[0][0], 320, 4);
            } else {
                for (step = sprite_particles[particle].phase; step < 70; ++step)
                    sprite_particles[particle].x += sprite_particles[particle].x_velocity;
                for (step = sprite_particles[particle].phase; step < 70; ++step)
                    sprite_particles[particle].y += sprite_particles[particle].y_velocity;
                sprite_particles[particle].phase = 70;
            }
            if (sprite_particles[particle].phase >= 70) {
                y = (sprite_particles[particle].y + 32768) >> 16;
                x = (sprite_particles[particle].x + 32768) >> 16;
                copy_particle_rows(
                    particle_frame_buffer + y * 320 + x,
                    &sprite_particles[particle].pixels[0][0], 320, 4);
                ++particle_settled_count;
            }
        }
    }
}

int update_sprite_particles(void)
{
    int particle, step, x, y;
    int culled;

    culled = 0;
    for (particle = 0; particle < 969; ++particle) {
        if (sprite_particles[particle].phase <= 70) {
            for (step = 0; step < particle_step_count; ++step)
                sprite_particles[particle].y_velocity += particle_gravity;
            for (step = 0; step < particle_step_count; ++step)
                sprite_particles[particle].x += sprite_particles[particle].x_velocity;
            for (step = 0; step < particle_step_count; ++step)
                sprite_particles[particle].y += sprite_particles[particle].y_velocity;
            if (sprite_particles[particle].x <= 0) {
                sprite_particles[particle].x = 0;
                sprite_particles[particle].x_velocity = -sprite_particles[particle].x_velocity;
            }
            if (sprite_particles[particle].x >= (316 << 16)) {
                sprite_particles[particle].x = 316 << 16;
                sprite_particles[particle].x_velocity = -sprite_particles[particle].x_velocity;
            }
            y = (sprite_particles[particle].y + 32768) >> 16;
            x = (sprite_particles[particle].x + 32768) >> 16;
            if (y > 196) {
                sprite_particles[particle].phase = 70;
                ++culled;
            } else {
                copy_particle_rows(
                    particle_frame_buffer + y * 320 + x,
                    &sprite_particles[particle].pixels[0][0], 320, 4);
            }
        }
    }
    return culled;
}

void copy_overlay_buffer(void)
{
    memcpy(message_overlay_buffer, message_overlay_source, 0x3c90);
}
