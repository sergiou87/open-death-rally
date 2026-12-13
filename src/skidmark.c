#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "drally.h"
#include "objects.h"
#include "race.h"
#include "racerun.h"
#include "soundcfg.h"
#include "splitscreen.h"

#define track_rm1_table track_shade_table_1
#define track_rm2_table track_shade_table_2
#define track_rm3_table track_shade_table_3

void load_race_assets_from_disk_unused(void)
{
    char path[16];
    int i;
    FILE *fp;
    unsigned char r, g, b;

    fp = fopen("flame1a.scx", "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(flame_graphics, 1, 0x1800, fp);
        fclose(fp);
    }
    fp = fopen("mines1a.scx", "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(mine_graphics, 1, 0x140, fp);
        fclose(fp);
    }
    fp = fopen("blowi.scx", "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(explosion_graphics, 1, 0x600, fp);
        fclose(fp);
    }
    fp = fopen("shots.scx", "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(shot_graphics, 1, 0x480, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "_OHI.DAT");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_overtaking_data, 1, 0x400, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-DRV.DAT");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_driving_data, 1, 0x400, fp);
        fread(track_driver_directions, 1, 0x400, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-VAI.SCX");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(vai_buffer, 1, vai_width * vai_height, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-LR1.SCX");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(lr1_buffer, 1, lr1_width * lr1_height, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-RM1.TAB");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_rm1_table, 1, 0x100, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-RM2.TAB");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_rm2_table, 1, 0x100, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-RM3.TAB");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_rm3_table, 1, 0x100, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-SKI.TAB");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_ski_table, 1, 0x100, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-BLO.TAB");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_blo_table, 1, 0x100, fp);
        fclose(fp);
    }
    strcpy(path, track_prefix);
    strcat(path, "-LIT.TAB");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fread(track_lit_table, 1, 0x100, fp);
        fclose(fp);
    }
    fp = fopen("varjo.tab", "rb");
    if (fp != NULL) {
        fread(shadow_color_table, 1, 0x100, fp);
        fclose(fp);
    }
    fp = fopen("rata.scx", "rb");
    if (fp != NULL) {
        fseek(fp, 10, SEEK_SET);
        for (i = 0; i < 256; ++i) {
            r = getc(fp);
            g = getc(fp);
            b = getc(fp);
            track_palette[i * 3] = r;
            track_palette[i * 3 + 1] = g;
            track_palette[i * 3 + 2] = b;
            set_palette_bgr(b, g, r, i);
        }
        fclose(fp);
    }

    

    fp = fopen("pale.scx", "rb");
    if (fp != NULL) {
        fseek(fp, 10, SEEK_SET);
        for (i = 0; i < 80; ++i) {
            r = getc(fp);
            g = getc(fp);
            b = getc(fp);
            track_palette[i * 3] = r;
            track_palette[i * 3 + 1] = g;
            track_palette[i * 3 + 2] = b;
            set_palette_bgr(b, g, r, i);
        }
        fclose(fp);
    }

    
    fp = fopen("rata.scx", "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(track_image, 1, mask_width * mask_height, fp);
        fclose(fp);
        memset(mask_buffer, 0x0f, mask_width * mask_height);
    }
    strcpy(path, track_prefix);
    strcat(path, "-MAS.SCX");
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fseek(fp, 0x30a, SEEK_SET);
        fread(mask_buffer, 1, mask_width * mask_height, fp);
        fclose(fp);
    }
    fp = fopen("maskvaih.raw", "rb");
    if (fp != NULL) {
        fread(mask_buffer, 1, mask_width * mask_height, fp);
        fclose(fp);
    }
    fp = fopen("reitit.raw", "rb");
    if (fp != NULL) {
        fread(lr1_buffer, 1, mask_width * mask_height, fp);
        fclose(fp);
    }
    fp = fopen("auto1.dat", "rb");
    if (fp != NULL) {
        fread(race_car_graphics, 1, 0x25800, fp);
        fclose(fp);
    }
    fp = fopen("auto2.dat", "rb");
    if (fp != NULL) {
        fread(race_car_graphics + 0x25800, 1, 0x25800, fp);
        fclose(fp);
    }
    fp = fopen("auto3.dat", "rb");
    if (fp != NULL) {
        fread(race_car_graphics + 0x4b000, 1, 0x25800, fp);
        fclose(fp);
    }
    fp = fopen("auto4.dat", "rb");
    if (fp != NULL) {
        fread(race_car_graphics + 0x70800, 1, 0x25800, fp);
        fclose(fp);
    }
    fp = fopen("scene.scn", "rb");
    if (fp != NULL) {
        track_object_count = fgetc(fp);
        for (race_loop_index = 0; race_loop_index < track_object_count; ++race_loop_index)
            fread(&track_objects[race_loop_index], sizeof(track_objects[0]), 1, fp);
        track_decoration_count = fgetc(fp);
        for (race_loop_index = 0; race_loop_index < track_decoration_count; ++race_loop_index)
            fread(&track_decorations[race_loop_index], sizeof(track_decorations[0]), 1, fp);
        fread(track_scene_textures, 1, 0x80000, fp);
        fclose(fp);
    }
}

extern int race_skid_volume;
#define skid_sound_volume race_skid_volume

#define ROUND_F(v) ((v) - (int)(v) >= 0.5f ? (int)((v) + 1) : (int)(v))
#define ABS_F(v) ((v) < 0 ? -(v) : (v))

#define NRC (network_race_cars[network_racer])
#define SLIP (NRC.slip)
#define W0X (NRC.wheels[0].x)
#define W0Y (NRC.wheels[0].y)
#define P0X (NRC.wheels[0].prev_x)
#define P0Y (NRC.wheels[0].prev_y)
#define W1X (NRC.wheels[1].x)
#define W1Y (NRC.wheels[1].y)
#define P1X (NRC.wheels[1].prev_x)
#define P1Y (NRC.wheels[1].prev_y)
#define W2X (NRC.wheels[2].x)
#define W2Y (NRC.wheels[2].y)
#define P2X (NRC.wheels[2].prev_x)
#define P2Y (NRC.wheels[2].prev_y)
#define W3X (NRC.wheels[3].x)
#define W3Y (NRC.wheels[3].y)
#define P3X (NRC.wheels[3].prev_x)
#define P3Y (NRC.wheels[3].prev_y)
#define SMOKE_CNT (NRC.smoke_count)

#define STAMP2X2(px, py, tbl) do { \
    pos = ROUND_F(py) * mask_width + ROUND_F(px); \
    if ((mask_buffer[pos] & 0x0f) == 0x0f) { \
        *(track_image + pos) = tbl[*(track_image + pos)]; \
        *(track_image + pos + 1) = tbl[*(track_image + pos + 1)]; \
        *(track_image + pos + mask_width) = tbl[*(track_image + pos + mask_width)]; \
        *(track_image + pos + mask_width + 1) = tbl[*(track_image + pos + mask_width + 1)]; \
    } \
} while (0)

void update_car_skidmarks(void)
{
    float dx0, dy0, dx1, dy1, dx2, dy2, dx3, dy3;
    int steps;
    int done0;
    int i;
    int done1;
    int pos;

    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        W0X = sin((NRC.angle + 180.0f + -22.0f) * 3.14159265359 / 180.0) * 12.0 + NRC.x;
        W0Y = cos((NRC.angle + 180.0f + -22.0f) * 3.14159265359 / 180.0) * 0.833333 * 12.0 + NRC.y;
        W1X = sin((NRC.angle + 180.0f + 22.0f) * 3.14159265359 / 180.0) * 12.0 + NRC.x;
        W1Y = cos((NRC.angle + 180.0f + 22.0f) * 3.14159265359 / 180.0) * 0.833333 * 12.0 + NRC.y;
        W2X = sin((NRC.angle + -22.0f) * 3.14159265359 / 180.0) * 12.0 + NRC.x;
        W2Y = cos((NRC.angle + -22.0f) * 3.14159265359 / 180.0) * 0.833333 * 12.0 + NRC.y;
        W3X = sin((NRC.angle + 22.0f) * 3.14159265359 / 180.0) * 12.0 + NRC.x;
        W3Y = cos((NRC.angle + 22.0f) * 3.14159265359 / 180.0) * 0.833333 * 12.0 + NRC.y;

        if (race_cars[network_racer].damage > 0 &&
            NRC.speed > 0 &&
            NRC.speed < race_cars[network_racer].max_speed * 0.55 &&
            (NRC.control_flags[race_control_tick] & 1)) {
            NRC.spin += rand() / 65536.0;
            NRC.spin -= rand() / 65536.0;
        }

        if (NRC.spin_ticks > 0 && race_cars[current_racer].board_variant) {
            --NRC.spin_ticks;
            steps = (int)NRC.speed;
            dx0 = (W0X - P0X) / steps;
            dy0 = (W0Y - P0Y) / steps;
            dx1 = (W1X - P1X) / steps;
            dy1 = (W1Y - P1Y) / steps;
            dx2 = (W2X - P2X) / steps;
            dy2 = (W2Y - P2Y) / steps;
            dx3 = (W3X - P3X) / steps;
            dy3 = (W3Y - P3Y) / steps;
            for (race_loop_index = 0; race_loop_index < steps; ++race_loop_index) {
                STAMP2X2(P0X, P0Y, track_blo_table);
                STAMP2X2(P1X, P1Y, track_blo_table);
                STAMP2X2(P2X, P2Y, track_blo_table);
                STAMP2X2(P3X, P3Y, track_blo_table);
                P0X += dx0;
                P0Y += dy0;
                P1X += dx1;
                P1Y += dy1;
                P2X += dx2;
                P2Y += dy2;
                P3X += dx3;
                P3Y += dy3;
            }
        } else if ((ABS_F(SLIP) > race_cars[network_racer].model + 13 ||
                    (NRC.speed > 0 && (NRC.control_flags[race_control_tick] & 2)) ||
                    (NRC.speed > 0 && NRC.speed < race_cars[network_racer].max_speed * 0.55 &&
                     (NRC.control_flags[race_control_tick] & 1))) &&
                   (!(NRC.control_flags[race_control_tick] & 2) ||
                     !(NRC.control_flags[race_control_tick] & 0x40))) {
            if (network_racer == current_racer ||
                (split_screen_active && split_screen_is_human(network_racer) &&
                 race_cars[network_racer].damage > 0 && !NRC.finished)) {
                int vol = 0;
                if (ABS_F(SLIP) > race_cars[network_racer].model + 13)
                    vol = (int)(ABS_F(SLIP) * 2048.0f);
                if (vol > 0x10000)
                    vol = 0x10000;
                if ((NRC.speed > 0 && (NRC.control_flags[race_control_tick] & 2)) ||
                    (NRC.speed > 0 && NRC.speed < race_cars[network_racer].max_speed * 0.85 &&
                     (NRC.control_flags[race_control_tick] & 1)))
                    vol = 0x10000;
                if (vol > skid_sound_volume)
                    skid_sound_volume = vol;
            }
            steps = (int)NRC.speed;
            dx0 = (W0X - P0X) / steps;
            dy0 = (W0Y - P0Y) / steps;
            dx1 = (W1X - P1X) / steps;
            dy1 = (W1Y - P1Y) / steps;
            dx2 = (W2X - P2X) / steps;
            dy2 = (W2Y - P2Y) / steps;
            dx3 = (W3X - P3X) / steps;
            dy3 = (W3Y - P3Y) / steps;
            ++SMOKE_CNT;
            if (SMOKE_CNT == 6) {
                i = 0;
                done0 = 0;
                done1 = 0;
                while (i < 15) {
                    if (done0 || done1)
                        break;
                    if (NRC.smoke_frame[i] == 0) {
                        NRC.smoke_frame[i] = 1;
                        NRC.smoke_x[i] = ROUND_F(W2X);
                        NRC.smoke_y[i] = ROUND_F(W2Y);
                        done0 = 1;
                    }
                    if (NRC.smoke_frame_2[i] == 0) {
                        NRC.smoke_frame_2[i] = 1;
                        NRC.smoke_x_2[i] = ROUND_F(W3X);
                        NRC.smoke_y_2[i] = ROUND_F(W3Y);
                        done1 = 1;
                    }
                    ++i;
                }
                SMOKE_CNT = 0;
            }
            for (race_loop_index = 0; race_loop_index < steps; ++race_loop_index) {
                if (!(NRC.speed >= 0 && NRC.speed <= race_cars[network_racer].max_speed * 0.85 &&
                      (NRC.control_flags[race_control_tick] & 1))) {
                    STAMP2X2(P0X, P0Y, track_ski_table);
                    STAMP2X2(P1X, P1Y, track_ski_table);
                }
                STAMP2X2(P2X, P2Y, track_ski_table);
                STAMP2X2(P3X, P3Y, track_ski_table);
                P0X += dx0;
                P0Y += dy0;
                P1X += dx1;
                P1Y += dy1;
                P2X += dx2;
                P2Y += dy2;
                P3X += dx3;
                P3Y += dy3;
            }
        }

        P0X = W0X;
        P0Y = W0Y;
        P1X = W1X;
        P1Y = W1Y;
        P2X = W2X;
        P2Y = W2Y;
        P3X = W3X;
        P3Y = W3Y;
    }
}

#define rp_checkpoint_count _rc_vol_ignore
#undef rp_checkpoint_count
extern volatile int race_checkpoint_count;
#define rp_checkpoint_count race_checkpoint_count

extern int race_lap_count;
extern int race_total_minutes;
extern int race_total_seconds;
extern int race_total_centiseconds;
extern int race_best_lap_minutes;
extern int race_best_lap_seconds;
extern int race_best_lap_centiseconds;
extern int race_record_minutes;
extern int race_record_seconds;
extern int race_record_centiseconds;
extern int result_current_disqualified;

void update_race_progress(void)
{
    int index;
    int saved;
    int best;

    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        if (*(vai_buffer + ((int)network_race_cars[network_racer].wheels[0].x >> 2)
                + ((int)network_race_cars[network_racer].wheels[0].y >> 2) * vai_width)
                == network_race_cars[network_racer].checkpoint + 1
            || *(vai_buffer + ((int)network_race_cars[network_racer].wheels[1].x >> 2)
                + ((int)network_race_cars[network_racer].wheels[1].y >> 2) * vai_width)
                == network_race_cars[network_racer].checkpoint + 1)
            ++network_race_cars[network_racer].checkpoint;
        saved = *(vai_buffer + ((int)network_race_cars[network_racer].x >> 2)
                  + ((int)network_race_cars[network_racer].y >> 2) * vai_width);
        if (saved == rp_checkpoint_count && network_race_cars[network_racer].checkpoint < rp_checkpoint_count)
            network_race_cars[network_racer].checkpoint = 0;
    }

    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        for (index = 0; index < race_car_count; ++index) {
            if (network_race_cars[index].finished == 0
                && index != network_racer
                && network_race_cars[network_racer].checkpoint > network_race_cars[index].checkpoint
                && network_race_cars[network_racer].lap >= network_race_cars[index].lap
                && network_race_cars[network_racer].race_position > network_race_cars[index].race_position) {
                saved = network_race_cars[network_racer].race_position;
                network_race_cars[network_racer].race_position = network_race_cars[index].race_position;
                network_race_cars[index].race_position = saved;
            }
        }
    }

    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        if (network_race_cars[network_racer].checkpoint == rp_checkpoint_count) {
            if (race_winner_finished) {
                network_race_cars[network_racer].finished = 1;
                race_cars[network_racer].max_speed = 0.0f;
            }
            if (!race_winner_finished) {
                int split_lap_ticks = 0;
                ++network_race_cars[network_racer].lap;
                if (split_screen_active)
                    split_lap_ticks = split_screen_on_lap_complete(network_racer);
                if (network_racer == current_racer) {
                    if (network_race_cars[network_racer].lap == race_lap_count) {
                        play_sound_effect(2, 2, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
                        lap_record_announce_delay = 210;
                    }
                    if (race_total_minutes * 6000 + race_total_seconds * 100 + race_total_centiseconds
                            < race_best_lap_minutes * 6000 + race_best_lap_seconds * 100 + race_best_lap_centiseconds
                        || (race_best_lap_minutes == 0 && race_best_lap_seconds == 0 && race_best_lap_centiseconds == 0)) {
                        race_best_lap_minutes = race_total_minutes;
                        race_best_lap_seconds = race_total_seconds;
                        race_best_lap_centiseconds = race_total_centiseconds;
                    }
                    if ((race_total_minutes * 6000) + race_total_seconds * 100 + race_total_centiseconds
                            < race_record_minutes * 6000 + race_record_seconds * 100 + race_record_centiseconds
                        || (race_record_minutes == 0 && race_record_seconds == 0 && race_record_centiseconds == 0)) {
                        if (track_prefix[2] != '0' && lap_record_announce_delay == 0)
                            play_sound_effect(2, 4, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
                        race_record_minutes = race_total_minutes;
                        race_record_seconds = race_total_seconds;
                        race_record_centiseconds = race_total_centiseconds;
                    } else {
                        lap_record_announce_delay = 0;
                    }
                    last_lap_ticks = current_lap_ticks;
                    lap_time_display_ticks = 210;
                    race_total_centiseconds = 0;
                    race_total_seconds = 0;
                    race_total_minutes = 0;
                    current_lap_ticks = 0;
                } else if (split_screen_active && split_screen_is_human(network_racer)) {
                    int lap_min = split_lap_ticks / 70 / 60;
                    int lap_sec = (split_lap_ticks / 70) % 60;
                    int lap_cs = (int)((split_lap_ticks % 70) * 1.42);
                    if (network_race_cars[network_racer].lap == race_lap_count) {
                        play_sound_effect(2, 2, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
                        lap_record_announce_delay = 210;
                    }
                    if (split_lap_ticks > 0 &&
                        (lap_min * 6000 + lap_sec * 100 + lap_cs
                             < race_record_minutes * 6000 + race_record_seconds * 100 + race_record_centiseconds
                         || (race_record_minutes == 0 && race_record_seconds == 0 && race_record_centiseconds == 0))) {
                        if (track_prefix[2] != '0' && lap_record_announce_delay == 0)
                            play_sound_effect(2, 4, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
                        race_record_minutes = lap_min;
                        race_record_seconds = lap_sec;
                        race_record_centiseconds = lap_cs;
                    }
                }
            }
            network_race_cars[network_racer].checkpoint = 0;
            if (network_race_cars[network_racer].lap > race_lap_count) {
                network_race_cars[network_racer].finished = 1;
                network_race_cars[network_racer].lap = race_lap_count;
                if (network_racer == current_racer) {
                    lap_time_display_ticks = 9999;
                    network_race_cars[network_racer].drug_ticks = 0;
                } else if (split_screen_active) {
                    network_race_cars[network_racer].drug_ticks = 0;
                }
                race_cars[network_racer].max_speed = 0.0f;
                race_winner_finished = 1;
                if (strcmp(race_states[network_racer].name, "DUKE NUKEM") == 0
                    && network_race_cars[network_racer].race_position == 1)
                    play_sound_effect(2, 31, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
            }
        }
    }

    network_racer = 0;
    best = 0;
    for (; network_racer < race_car_count; ++network_racer) {
        if (network_race_cars[network_racer].lap * rp_checkpoint_count
                + network_race_cars[network_racer].checkpoint > best
            && network_racer != current_racer)
            best = network_race_cars[network_racer].lap * rp_checkpoint_count
                + network_race_cars[network_racer].checkpoint;
    }

    if (best > (network_race_cars[current_racer].lap + 1) * rp_checkpoint_count
               + network_race_cars[current_racer].checkpoint
        && result_current_disqualified == 0
        && race_cars[0].model != 6
        && multiplayer_enabled == 0
        && !split_screen_active) {
        result_current_disqualified = 1;
        play_sound_effect(2, 22, 0, MIXER_FULL_VOLUME, 0x50000, MIXER_PAN_CENTER);
    }

    if (best < (network_race_cars[current_racer].lap + 1) * rp_checkpoint_count
               + network_race_cars[current_racer].checkpoint
        && result_current_disqualified == 1
        && race_cars[0].model != 6
        && multiplayer_enabled == 0
        && !split_screen_active)
        result_current_disqualified = 0;

}

void update_player_car_order(void)
{
    int saved_order;

    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        if (network_racer != current_racer
            && network_race_cars[network_racer].finished == 0
            && network_race_cars[current_racer].finished == 0
            && network_race_cars[current_racer].race_position
                < network_race_cars[network_racer].race_position) {
            saved_order = network_race_cars[network_racer].race_position;
            network_race_cars[network_racer].race_position =
                network_race_cars[current_racer].race_position;
            network_race_cars[current_racer].race_position = saved_order;
        }
    }
}

void update_destroyed_car_order(void)
{
    int index;
    int slot;

    for (network_racer = 0; network_racer < race_car_count; ++network_racer)
        for (index = 0; index < race_car_count; ++index)
            if (index != network_racer &&
                    network_race_cars[network_racer].race_position > network_race_cars[index].race_position &&
                    race_cars[network_racer].damage > 0 && race_cars[index].damage <= 0) {
                slot = network_race_cars[network_racer].race_position;
                network_race_cars[network_racer].race_position = network_race_cars[index].race_position;
                network_race_cars[index].race_position = slot;
            }
    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        if (race_cars[network_racer].damage == 0) {
            slot = 0;
            for (index = 0; index < eliminated_car_count; ++index)
                if (race_target_slots[index] == network_racer)
                    slot = 1;
            if (!slot)
                race_target_slots[eliminated_car_count++] = network_racer;
        }
        if (race_cars[network_racer].damage > 0) {
            slot = -1;
            for (index = 0; index < eliminated_car_count; ++index)
                if (race_target_slots[index] == network_racer)
                    slot = index;
            if (slot != -1) {
                --eliminated_car_count;
                for (index = slot; index < eliminated_car_count; ++index)
                    race_target_slots[index] = race_target_slots[index + 1];
                race_target_slots[eliminated_car_count] = -1;
            }
        }
    }
    for (index = 0; index < eliminated_car_count; ++index)
        network_race_cars[race_target_slots[index]].race_position = race_car_count - index;
}

void print_race_debug_value(int value)
{
    set_palette_bgr(0, 0, 60, 7);
    _settextposition(0, 0);
    printf("Debug: %i      \n", value);
}

void update_car_control_sounds(void)
{
    int tick, sample, x, active, y, volume;

    if (race_elapsed_ticks > 190) {
        for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
            active = 0;
            for (tick = 0; tick < pending_race_ticks; ++tick) {
                if ((network_race_cars[network_racer].control_flags[tick] & 2) &&
                        (network_race_cars[network_racer].control_flags[tick] & 64)) {
                    active = 1;
                    network_race_cars[network_racer].control_flags[tick] &= 0xbd;
                }
            }
            sample = 33 + (race_cars[network_racer].model > 1);
            if (active == 1 && network_race_cars[network_racer].finished == 0) {
                if (network_race_cars[network_racer].control_sound_active == 0) {
                    int pitch = 0x21000 + (network_racer << 12);
                    unsigned char channel;

                    network_race_cars[network_racer].control_sound_active = 1;
                    channel = network_racer + 11;
                    if (network_racer == current_racer ||
                        (split_screen_active && split_screen_is_human(network_racer)))
                        play_sound_effect(channel, (unsigned char)sample, 0, MIXER_FULL_VOLUME, pitch, MIXER_PAN_CENTER);
                    else {
                        x = (int)(network_race_cars[network_racer].x -
                                  network_race_cars[current_racer].x);
                        y = (int)(network_race_cars[network_racer].y -
                                  network_race_cars[current_racer].y);
                        volume = 0x9500 - 88 * (int)sqrt(x * x + y * y);
                        if (volume > 0)
                            play_sound_effect(channel, (unsigned char)sample, 0, volume, pitch, MIXER_PAN_CENTER);
                    }
                }
            } else if (network_race_cars[network_racer].control_sound_active == 1) {
                network_race_cars[network_racer].control_sound_active = 0;
                stop_mixer_channel((unsigned char)(network_racer + 11));
            }
        }
    }
}

void update_race_cheats(void)
{
    unsigned char key;
    int index;

    key = read_key();
    if (key) {
        for (index = 0; index < 14; ++index) {
            cheat_history[index] = cheat_history[index + 1];
        }
        cheat_history[14] = key;
        if (cheat_history[11] == 0x20 && cheat_history[12] == 0x13
            && cheat_history[13] == 0x16 && cheat_history[14] == 0x22) {
            network_race_cars[current_racer].drug_ticks = 999999;
        }
        if (cheat_history[10] == 0x20 && cheat_history[11] == 0x13
            && cheat_history[12] == 0x17 && cheat_history[13] == 0x31
            && cheat_history[14] == 0x25) {
            race_cars[current_racer].drunk = 1;
        }
        if ((cheat_history[11] == 0x20 && cheat_history[12] == 0x13
             && cheat_history[13] == 0x16 && cheat_history[14] == 0x30)
            || race_cheat_override) {
            cheat_god_mode = 1;
        }
        if (cheat_history[10] == 0x20 && cheat_history[11] == 0x13
            && cheat_history[12] == 0x12 && cheat_history[13] == 0x1e
            && cheat_history[14] == 0x20) {
            cheat_infinite_ammo = 1;
        }
        if (cheat_history[11] == 0x20 && cheat_history[12] == 0x13
            && cheat_history[13] == 0x1e && cheat_history[14] == 0x22) {
            cheat_infinite_turbo = 1;
        }
    }
    if (cheat_god_mode) {
        race_cars[current_racer].damage = 102400;
    }
    if (cheat_infinite_ammo) {
        race_cars[current_racer].ammo = 102400;
    }
    if (cheat_infinite_turbo) {
        race_cars[current_racer].turbo_fuel = 102400;
    }
}
