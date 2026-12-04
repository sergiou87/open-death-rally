#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include "drally.h"
#include "glyphs.h"
#include "controls.h"
#include "network.h"
#include "net_udp.h"
#include "net_upnp.h"
#include "profile.h"
#include "cfgdefs.h"
#include "soundcfg.h"
#include "rotbyte.h"
#include "assets.h"
#include "fixed.h"
#include "palette.h"
#include "bpa.h"
#include "platform/platform.h"

extern long get_menu_file_length(const char *filename);
extern int race_shadows_enabled;
extern int track_decorations_enabled;
extern int race_hud_minimized;

void load_configuration(void)
{
    int size, file, count;
    unsigned char key;
    int index;
    unsigned char *data;
    FILE *stream;

    size = 5000;
    file = open("dr.cfg", O_RDONLY | O_BINARY);
    if (file < 0 || filelength(file) <= 0) {
        if (file >= 0)
            close(file);
        configuration_sound_device = 0x13;
        configuration_sound_irq = 7;
        configuration_sound_dma = 1;
        configuration_sound_port = 0x220;
        initialize_default_configuration();
        configure_sound(configuration_sound_device, configuration_sound_port,
                        configuration_sound_irq, configuration_sound_dma);
        return;
    }
    if (filelength(file) == 7) {
        close(file);
        stream = fopen("dr.cfg", "rb");
        fread(&configuration_sound_device, 1, 1, stream);
        fread(&configuration_sound_irq, 1, 1, stream);
        fread(&configuration_sound_dma, 1, 1, stream);
        fread(&configuration_sound_port, 4, 1, stream);
        fclose(stream);
        initialize_default_configuration();
    } else {
        close(file);
        data = allocate_memory(size);
        stream = fopen("dr.cfg", "rb");
        fread(&configuration_sound_device, 1, 1, stream);
        fread(&configuration_sound_irq, 1, 1, stream);
        fread(&configuration_sound_dma, 1, 1, stream);
        fread(&configuration_sound_port, 4, 1, stream);
        key = fgetc(stream);
        count = fread(data, 1, size, stream);
        fclose(stream);
        for (index = 0; index < count; ++index) {
            rotate_byte_left(data + index, index % 5);
            data[index] -= (unsigned char)(index * 12);
            data[index] += key;
        }
        memcpy(&music_volume, data, 4);
        memcpy(&menu_sound_volume, data + 4, 4);
        memcpy(&configuration_serial_port, data + 8, 4);
        memcpy(&game_difficulty, data + 12, 4);
        memcpy(modem_initial_string, data + 20, 21);
        memcpy(modem_reset_command, data + 41, 21);
        memcpy(&modem_tone_dialing, data + 62, 4);
        memcpy(&selected_com_port, data + 66, 4);
        memcpy(&network_serial_port, data + 70, 4);
        memcpy(&network_serial_irq, data + 74, 4);
        memcpy(default_lap_records, data + 78, 2592);
        memcpy(default_opponents, data + 2670, 200);
        memcpy(&keyboard_accelerate, data + 2870, 4);
        memcpy(&keyboard_brake, data + 2874, 4);
        memcpy(&keyboard_left, data + 2878, 4);
        memcpy(&keyboard_right, data + 2882, 4);
        memcpy(&keyboard_turbo, data + 2886, 4);
        memcpy(&keyboard_gun, data + 2890, 4);
        memcpy(&keyboard_mine, data + 2894, 4);
        memcpy(&keyboard_horn, data + 2898, 4);
        memcpy(&joystick_accelerate, data + 2902, 4);
        memcpy(&joystick_brake, data + 2906, 4);
        memcpy(&joystick_left, data + 2910, 4);
        memcpy(&joystick_right, data + 2914, 4);
        memcpy(&joystick_turbo, data + 2918, 4);
        memcpy(&joystick_gun, data + 2922, 4);
        memcpy(&joystick_mine, data + 2926, 4);
        memcpy(&game_launch_count, data + 2930, 4);
        if (count >= 2938) {
            int scaling_mode = PLATFORM_SCALING_ASPECT_FIT;
            memcpy(&scaling_mode, data + 2934, 4);
            platform_video_set_scaling_mode((PlatformScalingMode)scaling_mode);
        } else {
            platform_video_set_scaling_mode(PLATFORM_SCALING_ASPECT_FIT);
        }
        if (count >= 2942) {
            int show_fps = 0;
            memcpy(&show_fps, data + 2938, 4);
            platform_video_set_show_fps(show_fps);
        } else {
            platform_video_set_show_fps(0);
        }
        if (count >= 2946) {
            int window_mode = (int)platform_video_default_window_mode();
            memcpy(&window_mode, data + 2942, 4);
            platform_video_set_window_mode((PlatformWindowMode)window_mode);
        } else {
            platform_video_set_window_mode(platform_video_default_window_mode());
        }
        if (count >= 2954) {
            int win_w = 0, win_h = 0;
            memcpy(&win_w, data + 2946, 4);
            memcpy(&win_h, data + 2950, 4);
            platform_video_set_resolution(win_w, win_h);
        }
        if (count >= 2966) {
            int shadows = 1, details = 1, status_bar = 1;
            memcpy(&shadows, data + 2954, 4);
            memcpy(&details, data + 2958, 4);
            memcpy(&status_bar, data + 2962, 4);
            race_shadows_enabled = shadows ? 1 : 0;
            track_decorations_enabled = details ? 1 : 0;
            race_hud_minimized = status_bar ? 1 : 0;
        } else {
            race_shadows_enabled = 1;
            track_decorations_enabled = 1;
            race_hud_minimized = 1;
        }
        if (count >= 2970) {
            int upnp_enabled = 0;
            memcpy(&upnp_enabled, data + 2966, 4);
            net_upnp_set_enabled(upnp_enabled ? 1 : 0);
        } else {
            net_upnp_set_enabled(0);
        }
        switch (configuration_serial_port) {
        case 0:
            selected_com_port = 0;
            network_serial_port = 0x3f8;
            network_serial_irq = 4;
            break;
        case 1:
            selected_com_port = 1;
            network_serial_port = 0x2f8;
            network_serial_irq = 3;
            break;
        case 2:
            selected_com_port = 2;
            network_serial_port = 0x3e8;
            network_serial_irq = 4;
            break;
        case 3:
            selected_com_port = 3;
            network_serial_port = 0x2e8;
            network_serial_irq = 3;
            break;
        }
    }
    configure_sound(configuration_sound_device, configuration_sound_port,
                    configuration_sound_irq, configuration_sound_dma);
}

void save_configuration(void)
{
    unsigned char *buffer;
    FILE *stream;
    int index, size;
    unsigned char key;

    key = rand();
    buffer = allocate_memory(5000);
    memcpy(buffer, &music_volume, 4);
    memcpy(buffer + 4, &menu_sound_volume, 4);
    memcpy(buffer + 8, &configuration_serial_port, 4);
    memcpy(buffer + 12, &game_difficulty, 4);
    memcpy(buffer + 16, &joystick_enabled, 4);
    memcpy(buffer + 20, modem_initial_string, 21);
    memcpy(buffer + 41, modem_reset_command, 21);
    memcpy(buffer + 62, &modem_tone_dialing, 4);
    memcpy(buffer + 66, &selected_com_port, 4);
    memcpy(buffer + 70, &network_serial_port, 4);
    memcpy(buffer + 74, &network_serial_irq, 4);
    memcpy(buffer + 78, default_lap_records, 2592);
    memcpy(buffer + 2670, default_opponents, 200);
    memcpy(buffer + 2870, &keyboard_accelerate, 4);
    memcpy(buffer + 2874, &keyboard_brake, 4);
    memcpy(buffer + 2878, &keyboard_left, 4);
    memcpy(buffer + 2882, &keyboard_right, 4);
    memcpy(buffer + 2886, &keyboard_turbo, 4);
    memcpy(buffer + 2890, &keyboard_gun, 4);
    memcpy(buffer + 2894, &keyboard_mine, 4);
    memcpy(buffer + 2898, &keyboard_horn, 4);
    memcpy(buffer + 2902, &joystick_accelerate, 4);
    memcpy(buffer + 2906, &joystick_brake, 4);
    memcpy(buffer + 2910, &joystick_left, 4);
    memcpy(buffer + 2914, &joystick_right, 4);
    memcpy(buffer + 2918, &joystick_turbo, 4);
    memcpy(buffer + 2922, &joystick_gun, 4);
    memcpy(buffer + 2926, &joystick_mine, 4);
    memcpy(buffer + 2930, &game_launch_count, 4);
    {
        int scaling_mode = (int)platform_video_get_scaling_mode();
        int show_fps = platform_video_get_show_fps();
        int window_mode = (int)platform_video_get_window_mode();
        int win_w = 0, win_h = 0;
        int shadows = race_shadows_enabled ? 1 : 0;
        int details = track_decorations_enabled ? 1 : 0;
        int status_bar = race_hud_minimized ? 1 : 0;
        int upnp_enabled = net_upnp_is_enabled() ? 1 : 0;
        platform_video_get_resolution(&win_w, &win_h);
        memcpy(buffer + 2934, &scaling_mode, 4);
        memcpy(buffer + 2938, &show_fps, 4);
        memcpy(buffer + 2942, &window_mode, 4);
        memcpy(buffer + 2946, &win_w, 4);
        memcpy(buffer + 2950, &win_h, 4);
        memcpy(buffer + 2954, &shadows, 4);
        memcpy(buffer + 2958, &details, 4);
        memcpy(buffer + 2962, &status_bar, 4);
        memcpy(buffer + 2966, &upnp_enabled, 4);
    }
    size = 2970;
    for (index = 0; index < size; ++index) {
        buffer[index] -= key;
        buffer[index] += (unsigned char)(index * 12);
        rotate_byte_right(buffer + index, index % 5);
    }
    stream = fopen("dr.cfg", "rb");
    if (stream != NULL) {
        fread(&configuration_sound_device, 1, 1, stream);
        fread(&configuration_sound_irq, 1, 1, stream);
        fread(&configuration_sound_dma, 1, 1, stream);
        fread(&configuration_sound_port, 4, 1, stream);
        fclose(stream);
    }
    stream = fopen("dr.cfg", "wb");
    if (stream != NULL) {
        fwrite(&configuration_sound_device, 1, 1, stream);
        fwrite(&configuration_sound_irq, 1, 1, stream);
        fwrite(&configuration_sound_dma, 1, 1, stream);
        fwrite(&configuration_sound_port, 4, 1, stream);
        fputc(key, stream);
        fwrite(buffer, size, 1, stream);
        fclose(stream);
    }
}

void initialize_default_configuration(void)
{
    int car, track, opponent;

    music_volume = 0x8000;
    menu_sound_volume = 0xc000;
    selected_com_port = 0;
    network_serial_port = 0x3f8;
    network_serial_irq = 4;
    game_difficulty = 1;
    modem_tone_dialing = 1;
    game_launch_count = 0;
    platform_video_set_scaling_mode(PLATFORM_SCALING_ASPECT_FIT);
    platform_video_set_show_fps(0);
    platform_video_set_window_mode(platform_video_default_window_mode());
    race_shadows_enabled = 1;
    track_decorations_enabled = 1;
    race_hud_minimized = 1;
    net_upnp_set_enabled(0);
    strcpy(modem_initial_string, "");
    strcpy(modem_reset_command, "atz");
    for (car = 0; car < 6; ++car) {
        for (track = 0; track < 18; ++track) {
            default_lap_records[car][track].minutes =
                default_lap_records[car][track].seconds =
                default_lap_records[car][track].hundredths = 0;
            strcpy(default_lap_records[car][track].name, "Remedy");
        }
    }
    default_lap_records[5][0].seconds = 11;
    default_lap_records[5][0].hundredths = 36;
    default_lap_records[4][0].seconds = 13;
    default_lap_records[4][0].hundredths = 22;
    default_lap_records[3][0].seconds = 13;
    default_lap_records[3][0].hundredths = 89;
    default_lap_records[2][0].seconds = 14;
    default_lap_records[2][0].hundredths = 13;
    default_lap_records[1][0].seconds = 14;
    default_lap_records[1][0].hundredths = 49;
    default_lap_records[0][0].seconds = 15;
    default_lap_records[0][0].hundredths = 55;
    default_lap_records[5][1].seconds = 13;
    default_lap_records[5][1].hundredths = 36;
    default_lap_records[4][1].seconds = 14;
    default_lap_records[4][1].hundredths = 51;
    default_lap_records[3][1].seconds = 15;
    default_lap_records[3][1].hundredths = 52;
    default_lap_records[2][1].seconds = 16;
    default_lap_records[2][1].hundredths = 23;
    default_lap_records[1][1].seconds = 17;
    default_lap_records[1][1].hundredths = 8;
    default_lap_records[0][1].seconds = 18;
    default_lap_records[0][1].hundredths = 16;
    default_lap_records[5][2].seconds = 20;
    default_lap_records[5][2].hundredths = 38;
    default_lap_records[4][2].seconds = 22;
    default_lap_records[4][2].hundredths = 15;
    default_lap_records[3][2].seconds = 24;
    default_lap_records[3][2].hundredths = 2;
    default_lap_records[2][2].seconds = 24;
    default_lap_records[2][2].hundredths = 58;
    default_lap_records[1][2].seconds = 25;
    default_lap_records[1][2].hundredths = 85;
    default_lap_records[0][2].seconds = 27;
    default_lap_records[0][2].hundredths = 89;
    default_lap_records[5][3].seconds = 10;
    default_lap_records[5][3].hundredths = 42;
    default_lap_records[4][3].seconds = 11;
    default_lap_records[4][3].hundredths = 2;
    default_lap_records[3][3].seconds = 11;
    default_lap_records[3][3].hundredths = 88;
    default_lap_records[2][3].seconds = 11;
    default_lap_records[2][3].hundredths = 95;
    default_lap_records[1][3].seconds = 12;
    default_lap_records[1][3].hundredths = 21;
    default_lap_records[0][3].seconds = 12;
    default_lap_records[0][3].hundredths = 83;
    default_lap_records[5][4].seconds = 19;
    default_lap_records[5][4].hundredths = 91;
    default_lap_records[4][4].seconds = 21;
    default_lap_records[4][4].hundredths = 80;
    default_lap_records[3][4].seconds = 24;
    default_lap_records[3][4].hundredths = 82;
    default_lap_records[2][4].seconds = 25;
    default_lap_records[2][4].hundredths = 55;
    default_lap_records[1][4].seconds = 26;
    default_lap_records[1][4].hundredths = 42;
    default_lap_records[0][4].seconds = 26;
    default_lap_records[0][4].hundredths = 79;
    default_lap_records[5][5].seconds = 9;
    default_lap_records[5][5].hundredths = 66;
    default_lap_records[4][5].seconds = 10;
    default_lap_records[4][5].hundredths = 96;
    default_lap_records[3][5].seconds = 11;
    default_lap_records[3][5].hundredths = 66;
    default_lap_records[2][5].seconds = 12;
    default_lap_records[2][5].hundredths = 1;
    default_lap_records[1][5].seconds = 12;
    default_lap_records[1][5].hundredths = 81;
    default_lap_records[0][5].seconds = 13;
    default_lap_records[0][5].hundredths = 42;
    default_lap_records[5][6].seconds = 10;
    default_lap_records[5][6].hundredths = 86;
    default_lap_records[4][6].seconds = 12;
    default_lap_records[4][6].hundredths = 5;
    default_lap_records[3][6].seconds = 13;
    default_lap_records[3][6].hundredths = 12;
    default_lap_records[2][6].seconds = 14;
    default_lap_records[2][6].hundredths = 0;
    default_lap_records[1][6].seconds = 14;
    default_lap_records[1][6].hundredths = 89;
    default_lap_records[0][6].seconds = 15;
    default_lap_records[0][6].hundredths = 90;
    default_lap_records[5][7].seconds = 19;
    default_lap_records[5][7].hundredths = 58;
    default_lap_records[4][7].seconds = 21;
    default_lap_records[4][7].hundredths = 30;
    default_lap_records[3][7].seconds = 22;
    default_lap_records[3][7].hundredths = 78;
    default_lap_records[2][7].seconds = 24;
    default_lap_records[2][7].hundredths = 50;
    default_lap_records[1][7].seconds = 26;
    default_lap_records[1][7].hundredths = 96;
    default_lap_records[0][7].seconds = 27;
    default_lap_records[0][7].hundredths = 80;
    default_lap_records[5][8].seconds = 13;
    default_lap_records[5][8].hundredths = 1;
    default_lap_records[4][8].seconds = 13;
    default_lap_records[4][8].hundredths = 85;
    default_lap_records[3][8].seconds = 14;
    default_lap_records[3][8].hundredths = 15;
    default_lap_records[2][8].seconds = 15;
    default_lap_records[2][8].hundredths = 62;
    default_lap_records[1][8].seconds = 16;
    default_lap_records[1][8].hundredths = 72;
    default_lap_records[0][8].seconds = 17;
    default_lap_records[0][8].hundredths = 57;
    default_lap_records[5][9].seconds = 11;
    default_lap_records[5][9].hundredths = 48;
    default_lap_records[4][9].seconds = 13;
    default_lap_records[4][9].hundredths = 14;
    default_lap_records[3][9].seconds = 13;
    default_lap_records[3][9].hundredths = 76;
    default_lap_records[2][9].seconds = 14;
    default_lap_records[2][9].hundredths = 1;
    default_lap_records[1][9].seconds = 14;
    default_lap_records[1][9].hundredths = 63;
    default_lap_records[0][9].seconds = 15;
    default_lap_records[0][9].hundredths = 42;
    default_lap_records[5][10].seconds = 13;
    default_lap_records[5][10].hundredths = 31;
    default_lap_records[4][10].seconds = 14;
    default_lap_records[4][10].hundredths = 52;
    default_lap_records[3][10].seconds = 15;
    default_lap_records[3][10].hundredths = 62;
    default_lap_records[2][10].seconds = 16;
    default_lap_records[2][10].hundredths = 11;
    default_lap_records[1][10].seconds = 16;
    default_lap_records[1][10].hundredths = 98;
    default_lap_records[0][10].seconds = 18;
    default_lap_records[0][10].hundredths = 0;
    default_lap_records[5][11].seconds = 20;
    default_lap_records[5][11].hundredths = 25;
    default_lap_records[4][11].seconds = 21;
    default_lap_records[4][11].hundredths = 91;
    default_lap_records[3][11].seconds = 23;
    default_lap_records[3][11].hundredths = 76;
    default_lap_records[2][11].seconds = 24;
    default_lap_records[2][11].hundredths = 22;
    default_lap_records[1][11].seconds = 25;
    default_lap_records[1][11].hundredths = 63;
    default_lap_records[0][11].seconds = 27;
    default_lap_records[0][11].hundredths = 49;
    default_lap_records[5][12].seconds = 10;
    default_lap_records[5][12].hundredths = 31;
    default_lap_records[4][12].seconds = 11;
    default_lap_records[4][12].hundredths = 14;
    default_lap_records[3][12].seconds = 11;
    default_lap_records[3][12].hundredths = 71;
    default_lap_records[2][12].seconds = 11;
    default_lap_records[2][12].hundredths = 98;
    default_lap_records[1][12].seconds = 12;
    default_lap_records[1][12].hundredths = 11;
    default_lap_records[0][12].seconds = 12;
    default_lap_records[0][12].hundredths = 68;
    default_lap_records[5][13].seconds = 19;
    default_lap_records[5][13].hundredths = 69;
    default_lap_records[4][13].seconds = 21;
    default_lap_records[4][13].hundredths = 91;
    default_lap_records[3][13].seconds = 24;
    default_lap_records[3][13].hundredths = 96;
    default_lap_records[2][13].seconds = 25;
    default_lap_records[2][13].hundredths = 61;
    default_lap_records[1][13].seconds = 26;
    default_lap_records[1][13].hundredths = 37;
    default_lap_records[0][13].seconds = 26;
    default_lap_records[0][13].hundredths = 82;
    default_lap_records[5][14].seconds = 9;
    default_lap_records[5][14].hundredths = 81;
    default_lap_records[4][14].seconds = 11;
    default_lap_records[4][14].hundredths = 8;
    default_lap_records[3][14].seconds = 11;
    default_lap_records[3][14].hundredths = 71;
    default_lap_records[2][14].seconds = 12;
    default_lap_records[2][14].hundredths = 24;
    default_lap_records[1][14].seconds = 12;
    default_lap_records[1][14].hundredths = 62;
    default_lap_records[0][14].seconds = 13;
    default_lap_records[0][14].hundredths = 36;
    default_lap_records[5][15].seconds = 10;
    default_lap_records[5][15].hundredths = 78;
    default_lap_records[4][15].seconds = 11;
    default_lap_records[4][15].hundredths = 85;
    default_lap_records[3][15].seconds = 13;
    default_lap_records[3][15].hundredths = 1;
    default_lap_records[2][15].seconds = 14;
    default_lap_records[2][15].hundredths = 24;
    default_lap_records[1][15].seconds = 14;
    default_lap_records[1][15].hundredths = 67;
    default_lap_records[0][15].seconds = 16;
    default_lap_records[0][15].hundredths = 8;
    default_lap_records[5][16].seconds = 19;
    default_lap_records[5][16].hundredths = 47;
    default_lap_records[4][16].seconds = 21;
    default_lap_records[4][16].hundredths = 33;
    default_lap_records[3][16].seconds = 22;
    default_lap_records[3][16].hundredths = 57;
    default_lap_records[2][16].seconds = 24;
    default_lap_records[2][16].hundredths = 62;
    default_lap_records[1][16].seconds = 26;
    default_lap_records[1][16].hundredths = 82;
    default_lap_records[0][16].seconds = 27;
    default_lap_records[0][16].hundredths = 98;
    default_lap_records[5][17].seconds = 12;
    default_lap_records[5][17].hundredths = 94;
    default_lap_records[4][17].seconds = 13;
    default_lap_records[4][17].hundredths = 79;
    default_lap_records[3][17].seconds = 13;
    default_lap_records[3][17].hundredths = 98;
    default_lap_records[2][17].seconds = 15;
    default_lap_records[2][17].hundredths = 45;
    default_lap_records[1][17].seconds = 16;
    default_lap_records[1][17].hundredths = 86;
    default_lap_records[0][17].seconds = 17;
    default_lap_records[0][17].hundredths = 42;

    keyboard_accelerate = 30;
    keyboard_brake = 44;
    keyboard_left = 203;
    keyboard_right = 205;
    keyboard_turbo = 42;
    keyboard_gun = 29;
    keyboard_mine = 56;
    keyboard_horn = 57;
#ifdef __SWITCH__
    joystick_accelerate = joystick_actions[11]; /* ZR */
    joystick_brake = joystick_actions[10];      /* ZL */
    joystick_left = joystick_actions[0];
    joystick_right = joystick_actions[1];
    joystick_turbo = joystick_actions[4];       /* A */
    joystick_gun = joystick_actions[5];         /* B */
    joystick_mine = joystick_actions[6];        /* X */
#elif defined(__vita__) || defined(__PSP__)
    joystick_accelerate = joystick_actions[9];  /* R / RB */
    joystick_brake = joystick_actions[8];       /* L / LB */
    joystick_left = joystick_actions[0];
    joystick_right = joystick_actions[1];
    joystick_turbo = joystick_actions[5];
    joystick_gun = joystick_actions[6];
    joystick_mine = joystick_actions[7];
#else
    joystick_accelerate = joystick_actions[4];
    joystick_brake = joystick_actions[3];
    joystick_left = joystick_actions[0];
    joystick_right = joystick_actions[1];
    joystick_turbo = joystick_actions[5];
    joystick_gun = joystick_actions[6];
    joystick_mine = joystick_actions[7];
#endif
    strcpy(default_opponents[0].name, "SAM SPEED ");
    default_opponents[0].races = 50;
    strcpy(default_opponents[1].name, "JANE HONDA");
    default_opponents[1].races = 66;
    strcpy(default_opponents[2].name, "DUKE NUKEM");
    default_opponents[2].races = 82;
    strcpy(default_opponents[3].name, "NASTY NICK");
    default_opponents[3].races = 98;
    strcpy(default_opponents[4].name, "MOTOR MARY");
    default_opponents[4].races = 114;
    strcpy(default_opponents[5].name, "MAD MAC   ");
    default_opponents[5].races = 130;
    strcpy(default_opponents[6].name, "MATT MILER");
    default_opponents[6].races = 146;
    strcpy(default_opponents[7].name, "CLINT WEST");
    default_opponents[7].races = 162;
    strcpy(default_opponents[8].name, "LEE VICE  ");
    default_opponents[8].races = 178;
    strcpy(default_opponents[9].name, "DARK RYDER");
    default_opponents[9].races = 194;

    for (opponent = 0; opponent < 10; ++opponent)
        default_opponents[opponent].difficulty = 1;
    save_configuration();
}

void load_screen_palette(const char *entry)
{
    unsigned char palette[768];
    int color, component;
    bpa_read("MENU.BPA", palette, entry);
    for (color = 0; color < 256; ++color) {
        component = color;
        component *= 3;
        normalized_menu_palette[color][0] = fixed_divide((int)palette[component] << 16, 100 << 16);
        normalized_menu_palette[color][1] = fixed_divide((int)palette[component + 1] << 16, 100 << 16);
        normalized_menu_palette[color][2] = fixed_divide((int)palette[component + 2] << 16, 100 << 16);
    }
}

void fade_screen_in(void)
{
    int color, level, scale;
    for (level = 0; level < 100; level += 4) {
        wait_for_tick();
        scale = level << 16;
        for (color = 0; color < 256; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], scale) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], scale) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], scale) + 32768) >> 16),
                (unsigned char)color);
    }
}

void fade_screen_out(void)
{
    int color, level, scale;
    for (level = 100; level >= 0; level -= 4) {
        wait_for_tick();
        scale = level << 16;
        for (color = 0; color < 256; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], scale) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], scale) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], scale) + 32768) >> 16),
                (unsigned char)color);
    }
}

void show_publisher_logos(void)
{
    int index;

    for (index = 0; index < 256; ++index) {
        set_palette_bgr(0, 0, 0, (unsigned char)index);
    }
    load_screen_palette("apogee.pal");
    bpa_read("MENU.BPA", archive_scratch, "apogee.bpk");
    bpk_decode(menu_screen_buffer, archive_scratch);
    present_title_buffer();
    fade_screen_in();
    index = 0;
    do {
        wait_for_tick();
        ++index;
    } while (read_key() == 0 && index < 180);
    fade_screen_out();
    load_screen_palette("gtlogo4.pal");
    bpa_read("MENU.BPA", archive_scratch, "gtlogo4.bpk");
    bpk_decode(menu_screen_buffer, archive_scratch);
    present_title_buffer();
    fade_screen_in();
    index = 0;
    do {
        wait_for_tick();
        ++index;
    } while (read_key() == 0 && index < 180);
    fade_screen_out();
    load_screen_palette("remedy.pal");
    bpa_read("MENU.BPA", archive_scratch, "remedy.bpk");
    bpk_decode(menu_screen_buffer, archive_scratch);
    present_title_buffer();
    fade_screen_in();
    index = 0;
    do {
        wait_for_tick();
        ++index;
    } while (read_key() == 0 && index < 180);
    fade_screen_out();
}

void show_credits(void)
{
    int gain, level;
    struct {
        int outgoing, incoming, color_index;
    } state;

    memcpy(menu_saved_screen, menu_screen_buffer, 307200);
    prepare_profile_menu_palette();
    level = 50;
    state.outgoing = 100 << 16;
    for (; level >= 0; --level) {
        wait_for_tick();
        if (level % 2)
            draw_menu_selection_marker(0);
        state.color_index = 0;
        gain = state.outgoing;
        for (; state.color_index < 256; ++state.color_index)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][0], gain) + 32768) >> 16),
                (unsigned char)state.color_index);
        state.outgoing -= 2 << 16;
    }

    load_screen_palette("credit1.pal");
    bpa_read("MENU.BPA", archive_scratch, "credit1.bpk");
    bpk_decode(menu_screen_buffer, archive_scratch);
    present_title_buffer();
    fade_screen_in();
    while (!read_key()) {}
    fade_screen_out();
    load_screen_palette("credit2.pal");
    bpa_read("MENU.BPA", archive_scratch, "credit2.bpk");
    bpk_decode(menu_screen_buffer, archive_scratch);
    present_title_buffer();
    fade_screen_in();
    while (!read_key()) {}
    fade_screen_out();
    prepare_profile_menu_palette();
    memcpy(menu_screen_buffer, menu_saved_screen, 307200);
    present_title_buffer();
    level = 0;
    state.incoming = 0;
    for (; level < 50; ++level) {
        wait_for_tick();
        if (level % 2)
            draw_menu_selection_marker(0);
        state.color_index = 0;
        gain = state.incoming;
        for (; state.color_index < 256; ++state.color_index)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][0], gain) + 32768) >> 16),
                (unsigned char)state.color_index);
        state.incoming += 2 << 16;
    }
}

void fade_screen_and_audio_out(void)
{
    int color, level, scale, volume;
    prepare_profile_menu_palette();
    volume = 65500;
    for (level = 100; level >= 0; level -= 4) {
        wait_for_tick();
        set_master_gain(volume);
        scale = level << 16;
        for (color = 0; color < 256; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], scale) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], scale) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], scale) + 32768) >> 16),
                (unsigned char)color);
        volume -= 2620;
    }
}

void show_startup_screen(void)
{
    int index;

    for (index = 0; index < 256; ++index) {
        set_palette_bgr(0, 0, 0, (unsigned char)index);
    }
    load_screen_palette("startscr.pal");
    bpa_read("MENU.BPA", archive_scratch, "startscr.bpk");
    bpk_decode(menu_screen_buffer, archive_scratch);
    present_title_buffer();
    fade_screen_in();
}

void play_startup_animation(void)
{
    char filename[100];

    strcpy(filename, "");
    if (data_source_kind == 2) {
        strcat(filename, archive_directory);
    }
    strcat(filename, "sanim.haf");
    if (get_menu_file_length(filename) > 0) {
        play_animation("sanim.haf", 1, "tr0-mus.cmf", 2, "sanim-e.cmf", 1, 120);
        stop_music();
        close_sound_driver();
    }
}

int show_timed_picture(const char *palette, const char *image, int seconds)
{
    unsigned char key;

    load_screen_palette(palette);
    bpa_read("MENU.BPA", archive_scratch, image);
    bpk_decode(menu_screen_buffer, archive_scratch);
    present_title_buffer();
    fade_screen_in();
    seconds *= 60;
    key = 0;
    while (key == 0 && seconds > 0) {
        wait_vertical_retrace();
        --seconds;
        key = read_key();
    }
    fade_screen_out();
    if (key == KEY_ENTER || key == KEY_SPACE || key == KEY_KP_ENTER || key == 0) {
        return 0;
    }
    return 1;
}

static void program_pit(int rate, int vsync)
{
    set_timer_rate(rate, vsync);
}

static void adjust_pit_period(void)
{
}

static void set_vesa_640x480(void)
{
    set_video_mode_640x480();
}

void show_menu_preview(void)
{
    char filename[100];
    int gain, level;
    struct {
        int incoming, available, outgoing, color_index;
    } state;

    state.incoming = 0;
    strcpy(filename, "");
    if (data_source_kind == 2)
        strcat(filename, archive_directory);
    strcat(filename, "sanim.haf");
    state.available = get_menu_file_length(filename) > 0;
    memcpy(menu_saved_screen, menu_screen_buffer, 307200);
    prepare_profile_menu_palette();
    level = 50;
    state.outgoing = 100 << 16;
    for (; level >= 0; --level) {
        wait_for_tick();
        if (level % 2)
            draw_menu_selection_marker(0);
        state.color_index = 0;
        gain = state.outgoing;
        for (; state.color_index < 256; ++state.color_index)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][0], gain) + 32768) >> 16),
                (unsigned char)state.color_index);
        state.outgoing -= 2 << 16;
    }

    do {
        if (show_timed_picture("slide03.pal", "slide03.bpk", 10)) break;
        if (show_timed_picture("slide04.pal", "slide04.bpk", 10)) break;
        if (show_timed_picture("slide01.pal", "slide01.bpk", 10)) break;
        if (show_timed_picture("slide02.pal", "slide02.bpk", 10)) break;
        if (show_timed_picture("slide05.pal", "slide05.bpk", 10)) break;
        if (show_timed_picture("credit1.pal", "credit1.bpk", 10)) break;
        if (show_timed_picture("credit2.pal", "credit2.bpk", 10)) break;
        if (show_timed_picture("apogee.pal", "apogee.bpk", 2)) break;
        if (show_timed_picture("gtlogo4.pal", "gtlogo4.bpk", 2)) break;
        if (show_timed_picture("remedy.pal", "remedy.bpk", 2)) break;
        if (show_timed_picture("startscr.pal", "startscr.bpk", 10)) break;
        if (state.available == 1) {
            stop_music();
            close_sound_driver();
            play_animation("sanim.haf", 1, "tr0-mus.cmf", 2, "sanim-e.cmf", 1, 120);
            stop_music();
            close_sound_driver();
            load_mixer_context(1, "MEN-MUS.CMF", 2, "MEN-SAM.CMF", 5);
            set_music_gain(music_volume);
            set_effects_gain(menu_sound_volume);
            set_music_position(0x2d00);
            set_sound_rate(0x5622);
            start_sound_playback();
            set_sound_toggle(1);
            adjust_pit_period();
            set_vesa_640x480();
            program_pit(60, 0);
        }
    } while (key_esc_pressed != 1);

    prepare_profile_menu_palette();
    memcpy(menu_screen_buffer, menu_saved_screen, 307200);
    present_title_buffer();
    level = 0;
    state.incoming = 0;
    for (; level < 50; ++level) {
        wait_for_tick();
        if (level % 2)
            draw_menu_selection_marker(0);
        state.color_index = 0;
        gain = state.incoming;
        for (; state.color_index < 256; ++state.color_index)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][2], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][1], gain) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[state.color_index][0], gain) + 32768) >> 16),
                (unsigned char)state.color_index);
        state.incoming += 2 << 16;
    }
}

void queue_random_quote(void)
{
    int pass, item, choice;
    const char *source;
    char *destination;

    for (pass = 0; pass < 6; ++pass) {
        for (item = 0, destination = menu_text[item], source = menu_text[item + 1];
             item < 21; destination += 150, source += 150, ++item) {
            strcpy(destination, source);
            menu_item_states[item] = menu_item_states[item + 1];
        }
    }
    do {
        choice = rand() % 19;
    } while (quote_used[choice] == 1);
    quote_used[choice] = 1;
    strcpy(menu_text[17], random_quote_lines[choice][0]);
    menu_item_states[17] = 1;
    strcpy(menu_text[18], random_quote_lines[choice][1]);
    menu_item_states[18] = 1;
    strcpy(menu_text[19], random_quote_lines[choice][2]);
    menu_item_states[19] = 1;
    strcpy(menu_text[20], random_quote_lines[choice][3]);
    menu_item_states[20] = 1;
    ++quote_cycle_count;
    if (quote_cycle_count > 18) {
        for (item = 0; item < 19; ++item)
            quote_used[item] = 0;
        quote_cycle_count = 0;
    }
}

void queue_victory_messages(void)
{
    int pass, item;
    char *destination;
    const char *source;

    for (pass = 0; pass < 6; ++pass) {
        for (item = 0, destination = menu_text[item], source = menu_text[item + 1];
             item < 21; destination += 150, source += 150, ++item) {
            strcpy(destination, source);
            menu_item_states[item] = menu_item_states[item + 1];
        }
    }
    strcpy(menu_text[17], random_quote_lines[19][0]);
    menu_item_states[17] = 1;
    strcpy(menu_text[18], random_quote_lines[19][1]);
    menu_item_states[18] = 1;
    strcpy(menu_text[19], random_quote_lines[19][2]);
    menu_item_states[19] = 1;
    strcpy(menu_text[20], random_quote_lines[19][3]);
    menu_item_states[20] = 1;
}

void check_game_files(void)
{
    int file;
    long length;
    for (file = 0; file < 14; ++file) {
        length = get_menu_file_length(required_game_files[file].name);
        if (length < 1) {
            printf("\nOPEN DEATH RALLY ERROR: File %s not found in data directory '%s'!\n",
                   required_game_files[file].name, platform_get_data_dir());
            printf("Pass --data <path> pointing to your original Death Rally data files.\n");
            restore_keyboard();
            shutdown_runtime();
            platform_shutdown();
            exit(0x70);
        }
    }
    data_source_kind = 1;
    archive_directory[0] = '\0';
}

long get_cd_file_length(const char *filename)
{
    return get_file_length(filename);
}

void read_cdrom_path(void)
{
    /* Data files are loaded from --data <path>; CD-ROM / CDROM.INI is not required. */
    archive_directory[0] = '\0';
    data_source_kind = 1;
}

int check_cd_identification(void)
{
    /* Original CD-ROM DRM check is disabled; data files are loaded via --data. */
    return 1;
}

extern int network_menu_ready;
extern int network_io_mode;
extern int multiplayer_enabled;
extern int main_menu_intro_fade;
extern int modem_tone_dialing;
extern int game_launch_count;
extern int selected_track_count;
extern int ipx_socket_offset;

extern int racing_menu_exit;
extern int saved_menu_music_position;
extern int joystick_enabled;
extern int music_volume;

void run_singleplayer_menu(void);
void run_multiplayer_menu_entry(void);
void wait_network_drain(void);
void read_cdrom_path(void);
int check_cd_identification(void);


void run_game(void)
{
    int from_hof = 0;
    int quit = 0;
    int y;
    int x;
    int i;
    int step;
    int q;
    unsigned char key;
    char *dst;
    const char *src;

    x = 78;
    y = 175;
    read_cdrom_path();
    check_available_memory();
    check_game_files();
    ipx_socket_offset = 0;
    for (q = 0; q < 19; ++q)
        quote_used[q] = 0;
    quote_cycle_count = 0;
    reset_menu_state();
    load_configuration();
    keyboard_abort_handler = quit_on_ctrl_alt_del;
    ++game_launch_count;
    save_configuration();
    printf("\nLoading music & effects, please wait...\n");
    play_startup_animation();
    load_mixer_context(1, "MEN-MUS.CMF", 2, "MEN-SAM.CMF", 5);

    set_music_gain(music_volume);
    set_effects_gain(menu_sound_volume);
    set_music_position(0x2d00);
    set_sound_rate(0x5622);
    start_sound_playback();
    set_sound_toggle(1);
    selected_tracks[0] = track_selection_order[0];
    selected_tracks[1] = track_selection_order[1];
    selected_tracks[2] = track_selection_order[2];
    selected_tracks[3] = track_selection_order[3];
    selected_track_count = 4;
    if (modem_tone_dialing == 0)
        strcpy(menu_labels[7][6], "Pulse Dialing");
    srand((int)platform_bios_ticks());
    adjust_pit_period();
    set_vesa_640x480();
    if (probe_video_bank_alias()) {
        restore_text_mode();
        printf("DEATH RALLY Error: Your VGA-adapter is not fully VESA (VBE 1.0) compliant.\n"
               "                   Use UNIVBE or similar emulator to fix the problem.\n");
        printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
        close_sound_driver();
        shutdown_runtime();
        restore_keyboard();
        exit(0x70);
    }
    program_pit(60, 0);
    allocate_render_buffer();
    show_publisher_logos();
    show_startup_screen();
    load_menu_graphics();
    load_ui_graphics();
    menu_startup_hook();
    load_shop_graphics();
    load_race_menu_graphics();
    fade_screen_out();
    load_default_menu_palette();

    build_menu_palette_ramp(
        copper_palette[player_profiles[current_profile].car_color * 3],
        copper_palette[player_profiles[current_profile].car_color * 3 + 1],
        copper_palette[player_profiles[current_profile].car_color * 3 + 2]);
    memcpy(menu_screen_buffer, menu_background, 0x4b000);
    player_profiles[current_profile].portrait = 0;
    strcpy(player_profiles[current_profile].name, "");
    for (i = 0; i < 22; ++i) {
        strcpy(menu_text[i], "");
        menu_item_states[i] = 0;
    }
    strcpy(menu_text[21], "          Welcome to Death Rally - Full version 1.1");
    menu_item_states[21] = 1;
    for (i = 0, dst = menu_text[i], src = menu_text[i + 1];
         i < 21; ++i) {
        strcpy(dst, src);
        dst += 150;
        src = src + 150;
        menu_item_states[i] = menu_item_states[i + 1];
    }

    strcpy(menu_text[21], "    Developed by Remedy Entertainment for Apogee Software");
    menu_item_states[21] = 1;
    for (i = 0, dst = menu_text[i], src = menu_text[i + 1];
         i < 21; dst += 150, src = src + 150, ++i) {
        strcpy(dst, src);
        menu_item_states[i] = menu_item_states[i + 1];
    }
    strcpy(menu_text[21], "");
    menu_item_states[21] = 1;
    for (i = 0, dst = menu_text[i], src = menu_text[i + 1];
         i < 21; dst += 150, src += 150, ++i) {
        strcpy(dst, src);
        menu_item_states[i] = menu_item_states[i + 1];
    }
    format_menu_nav_hint(menu_text[21], 150);
    menu_item_states[21] = 1;
    for (i = 0, dst = menu_text[i], src = menu_text[i + 1];
         i < 21; dst += 150, src += 150, ++i) {
        strcpy(dst, src);
        menu_item_states[i] = menu_item_states[i + 1];
    }
    strcpy(menu_text[21], "");
    menu_item_states[21] = 1;

    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    while (!quit) {
        memcpy(menu_screen_buffer + 0xd200, menu_background + 0xd200, 0x2c380);
        draw_menu_section(0, 1);
        if ((main_menu_intro_fade || racing_menu_exit) && !network_menu_ready) {
            present_title_buffer();
            prepare_profile_menu_palette();
            for (step = 0; step < 50; ++step) {
                wait_for_tick();
                if (step % 2)
                    draw_menu_selection_marker(0);
                for (i = 0; i < 256; ++i)
                    set_palette_bgr(
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][2], ((step * 2) << 16)) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][1], ((step * 2) << 16)) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[i][0], ((step * 2) << 16)) + 32768) >> 16),
                        (unsigned char)i);
            }

            main_menu_intro_fade = 0;
            if (racing_menu_exit) {
                racing_menu_exit = 0;
                memcpy(menu_primary_buffer, menu_saved_screen, 0x4b000);
                menu_screen_buffer = menu_primary_buffer;
                menu_saved_screen = menu_transition_buffer;
            }
        }
        if (from_hof && !network_menu_ready) {
            menu_screen_buffer = menu_primary_buffer;
            reveal_menu_background(-1);
            stop_music();
            start_sound_playback();
            set_music_position(saved_menu_music_position);
            from_hof = 0;
            set_master_gain(0x10000);
        }
        if (!network_menu_ready)
            present_menu_buffer();
        switch (select_menu_item(0)) {
        case 0:
            if (!check_cd_identification()) {
                draw_menu_section(0, 0);
                draw_menu_box(x, y, 484, 97, 1);
                draw_bitmap_text(small_font_white, notice_font_widths, "Please insert Death Rally to CD-ROM drive!", (y + 18) * 640 + x + 40);
                draw_bitmap_text(big_font_white, help_font_widths, "CONTINUE", (y + 50) * 640 + x + 166);
                draw_confirmation_marker(x + 140, y + 56);
                present_title_buffer();
                do {
                    play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
                    read_key();
                    read_extended_key();
                    key = 0;
                    while (key != KEY_ESC && key != KEY_ENTER && key != KEY_KP_ENTER) {
                        key = read_key();
                        update_menu_frame();
                        update_menu_frame();
                        draw_confirmation_marker(x + 140, y + 56);
                    }
                    read_key();
                    read_extended_key();
                } while (!check_cd_identification() && key != KEY_ESC);
                if (key == KEY_ESC)
                    break;
            }

            run_singleplayer_menu();
            break;
        case -1:
        case 1:
            run_multiplayer_menu_entry();
            break;
        case 2:
            run_options_menu();
            break;
        case 3:
            show_hall_of_fame();
            from_hof = 1;
            break;
        case 4:
            show_credits();
            break;
        case 5:
            show_menu_preview();
            break;
        case 6:
            draw_menu_section(0, 0);
            draw_menu_box(170, 200, 300, 80, 1);
            draw_bitmap_text(small_font_white, notice_font_widths, "Are you sure?", 0x208fd);
            confirm_menu_action(180, 238, 1, &quit);
            break;
        }
    }
    if (multiplayer_enabled) {
        if (strcmp(menu_labels[2][1], "Abort Current Game") == 0) {
            strcpy(menu_text[21], "-- ");
            strcat(menu_text[21], player_profiles[current_profile].name);
            strcat(menu_text[21], " has left from Death Rally.");
            menu_item_states[21] = 0;
            write_network_message((const unsigned char *)menu_text[21], 100, 20);
            strcpy(menu_text[21], "-- ");
            strcat(menu_text[21], player_profiles[current_profile].name);
            strcat(menu_text[21], " aborted current netgame.");
            menu_item_states[21] = 0;
            switch (network_io_mode) {
            case 2:
                write_network_message((const unsigned char *)menu_text[21], 100, 6);
                break;
            default:
                write_network_message((const unsigned char *)menu_text[21], 100, 9);
                break;
            }
        } else {
            strcpy(menu_text[21], "-- ");
            strcat(menu_text[21], player_profiles[current_profile].name);
            strcat(menu_text[21], " has left from Death Rally.");
            menu_item_states[21] = 0;
            write_network_message((const unsigned char *)menu_text[21], 100, 6);
        }
        wait_network_drain();
        shutdown_multiplayer();
        net_udp_close();
        multiplayer_enabled = 0;
        network_io_mode = 0;
    }

    fade_screen_and_audio_out();
    save_configuration();
    release_menu_buffers();
    release_ui_buffers();
    release_game_buffers();
    release_race_buffers();
    stop_music();
    close_sound_driver();
}
