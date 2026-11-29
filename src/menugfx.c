#include <stdarg.h>
#include <stdio.h>
#include "drally.h"
#include "network.h"
#include <conio.h>
#include <string.h>
#include "anim.h"
#include "soundcfg.h"
#include <stdlib.h>
#include "palette.h"
#include "fixed.h"
#include "assets.h"
#include "profile.h"
#include "blit.h"



void broadcast_network_tick(void)
{
    if (multiplayer_enabled && network_io_mode == 2)
        reset_network_message_counter(1, network_port_latch);
}

#pragma function(outp)

#define play_animation _play_anim_hdr_ignore
#undef play_animation

unsigned animation_code_masks[13] = {
    0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095
};

#define READ_ANIMATION_BLOCK() do { \
    animation_block_remaining = animation_input[animation_input_offset++]; \
    animation_next_byte = animation_block; \
    if (animation_block_remaining != 0) { \
        for (index = 0; index < animation_block_remaining; ++index) { \
            animation_block[index] = animation_input[animation_input_offset++]; \
        } \
    } \
} while (0)

int read_animation_code(void)
{
    int code;
    int index;

    if (animation_bits_remaining == 0) {
        if (animation_block_remaining <= 0) {
            READ_ANIMATION_BLOCK();
        }
        animation_current_byte = *animation_next_byte++;
        animation_bits_remaining = 8;
        --animation_block_remaining;
    }
    code = animation_current_byte >> (8 - animation_bits_remaining);
    while (animation_code_width > animation_bits_remaining) {
        if (animation_block_remaining <= 0) {
            READ_ANIMATION_BLOCK();
        }
        --animation_block_remaining;
        animation_current_byte = *animation_next_byte++;
        code |= animation_current_byte << animation_bits_remaining;
        animation_bits_remaining += 8;
    }
    animation_bits_remaining -= animation_code_width;
    return code & animation_code_masks[animation_code_width];
}

void decode_animation_frame(void)
{
    unsigned char minimum_width;
    unsigned char *top;
    unsigned first;
    int code;
    int previous;
    int current;
    int index;

    animation_output_offset = 0;
    animation_input_offset = 0;
    for (index = 0; index < 768;) {
        animation_palette[index++] = animation_input[animation_input_offset++];
        animation_palette[index++] = animation_input[animation_input_offset++];
        animation_palette[index++] = animation_input[animation_input_offset++];
    }
    minimum_width = animation_input[animation_input_offset++];
    animation_stack = allocate_memory(4097);
    animation_suffix = allocate_memory(4097);
    animation_prefix = allocate_memory(4097 * sizeof(*animation_prefix));
    animation_code_width = minimum_width + 1;
    animation_code_limit = 1 << animation_code_width;
    animation_clear_code = 1 << minimum_width;
    animation_end_code = animation_clear_code + 1;
    animation_first_code = animation_clear_code + 2;
    animation_next_code = animation_first_code;
    first = animation_block_remaining = animation_bits_remaining = 0;
    previous = 0;
    top = animation_stack;
    while ((code = read_animation_code()) != animation_end_code) {
        if (code == animation_clear_code) {
            animation_code_width = minimum_width + 1;
            animation_next_code = animation_first_code;
            animation_code_limit = 1 << animation_code_width;
            do {
                code = read_animation_code();
            } while (code == animation_clear_code);
            if (code == animation_end_code) {
                break;
            }
            if (code >= animation_next_code) {
                code = 0;
            }
            previous = first = code;
            animation_output[animation_output_offset++] = code;
        } else {
            current = code;
            if (current >= animation_next_code) {
                *top++ = first;
                current = previous;
            }
            while (current >= animation_first_code) {
                *top++ = animation_suffix[current];
                current = animation_prefix[current];
            }
            *top++ = current;
            if (animation_next_code < animation_code_limit) {
                animation_suffix[animation_next_code] = first = current;
                animation_prefix[animation_next_code++] = previous;
                previous = code;
            }
            if (animation_next_code >= animation_code_limit && animation_code_width < 12) {
                ++animation_code_width;
                animation_code_limit *= 2;
            }
            while (top > animation_stack) {
                animation_output[animation_output_offset++] = *--top;
            }
        }
    }
    free_memory(animation_stack);
    free_memory(animation_suffix);
    free_memory(animation_prefix);
}

extern int animation_frame_count;
extern unsigned char *animation_sounds;
extern unsigned char *animation_delays;
extern int animation_frame_index;
void adjust_pit_period(void);

void set_vga_mode_13h(void);
#pragma aux set_vga_mode_13h = \
    "mov eax, 13h" \
    "int 10h" \
    modify exact [eax];
void wait_vga_retrace(void);
#pragma aux wait_vga_retrace = \
    "cli" \
    "mov dx, 3DAh" \
    "w1:" \
    "in al, dx" \
    "test al, 8" \
    "jz w1" \
    "w2:" \
    "in al, dx" \
    "test al, 8" \
    "jnz w2" \
    "sti" \
    modify exact [eax edx];
unsigned char gen_u1(void);
#pragma aux gen_u1 = "" parm nomemory [] value [al] modify nomemory exact [al];
void use_u1(unsigned char x);
#pragma aux use_u1 = "" parm nomemory [al] modify nomemory exact [al];
unsigned short gen_u2(void);
#pragma aux gen_u2 = "" parm nomemory [] value [ax] modify nomemory exact [ax];
void use_u2(unsigned short x);
#pragma aux use_u2 = "" parm nomemory [ax] modify nomemory exact [ax];
unsigned gen_u4(void);
#pragma aux gen_u4 = "" parm nomemory [] value [ecx] modify nomemory exact [ecx];
void use_u4(unsigned x);
#pragma aux use_u4 = "" parm nomemory [ecx] modify nomemory exact [ecx];
float gen_f4(void);
#pragma aux gen_f4 = "" parm nomemory [] value [8087] modify nomemory exact [8087];
void use_f4(float x);
#pragma aux use_f4 = "" parm nomemory [8087] modify nomemory exact [8087];
double gen_u8(void);
#pragma aux gen_u8 = "" parm nomemory [] value [8087] modify nomemory exact [8087];
void use_u8(double x);
#pragma aux use_u8 = "" parm nomemory [8087] modify nomemory exact [8087];
#define U1() use_u1(gen_u1())
#define U2() use_u2(gen_u2())
#define U4() use_u4(gen_u4())
#define F4() use_f4(gen_f4())
#define U8() use_u8(gen_u8())

void play_animation(const char *filename, unsigned char mode, const char *music,
                    unsigned char channel, const char *effects, unsigned char skippable,
                    unsigned char height)
{
    unsigned char frame_palette[768];
    char path[256];
    int sound_channel = 1;
    FILE *file;
    int i, k, j;
    unsigned char lo, hi;
    unsigned start_tick, target_tick;

    strcpy(path, "");
    if (data_source_kind == 2)
        strcat(path, archive_directory);
    strcat(path, filename);
    animation_output = allocate_memory(64000);
    animation_input = allocate_memory(64000);
    if (mode)
        load_mixer_context(mode, music, channel, effects, 6);
    adjust_pit_period();
    set_vga_mode_13h();
    if (windows_mode)
        set_timer_rate(70, 0);
    else
        set_timer_rate(70, 1);
    if (mode) {
        set_sound_rate(22050);
        start_sound_playback();
        set_sound_toggle(1);
    }
    file = fopen(path, "rb");
    lo = getc(file);
    hi = getc(file);
    animation_frame_count = (hi << 8) + lo;
    U8(); U8();
    animation_sounds = allocate_memory(animation_frame_count);
    animation_delays = allocate_memory(animation_frame_count);
    for (i = 0; i < animation_frame_count; ++i)
        animation_sounds[i] = getc(file);
    F4(); F4();
    for (i = 0; i < animation_frame_count; ++i)
        animation_delays[i] = getc(file);
    for (k = 0; k < 255; ++k) {
        outp(VGA_DAC_WRITE_INDEX, k);
        outp(VGA_DAC_DATA, 0);
        outp(VGA_DAC_DATA, 0);
        outp(VGA_DAC_DATA, 0);
    }
    bpa_read("MENU.BPA", animation_input, "FRAMES.BPK");
    bpk_decode_slice(768, 0, frame_palette, animation_input);
    bpk_decode_slice(SCREEN_SIZE, PALETTE_BYTES, VGA_FRAMEBUFFER, animation_input);
    U4(); U4(); U4(); U4(); U4(); U4();
    for (k = 0, j = 0; k < 16; ++k, j += 3) {
        int g = frame_palette[j + 1];
        int r = frame_palette[j];
        int b = frame_palette[j + 2];
        outp(VGA_DAC_WRITE_INDEX, k);
        outp(VGA_DAC_DATA, r);
        outp(VGA_DAC_DATA, g);
        outp(VGA_DAC_DATA, b);
    }
    U4(); U4(); U4(); U4(); U4(); U4(); U2(); U2(); F4(); F4();
    for (animation_frame_index = 0; animation_frame_index < animation_frame_count; ++animation_frame_index) {
        { unsigned char _k = read_key(); if (skippable && _k) break; }
        start_tick = timer_get_ticks();
        lo = getc(file);
        hi = getc(file);
        fread(animation_input, (hi << 8) + lo, 1, file);
        decode_animation_frame();
        U2(); U2(); U2(); U2(); U2(); U2(); U2(); U8(); U8(); U8(); U8(); U8(); U8(); U8(); F4();
        target_tick = animation_delays[animation_frame_index] + start_tick;
        if (!windows_mode && timer_get_ticks() >= target_tick)
            target_tick = timer_get_ticks() + 1;
        while (timer_get_ticks() < target_tick)
            ;
        if (windows_mode)
            wait_vga_retrace();
        F4(); F4();
        for (i = 16, j = 48; i < 256; ++i) {
            outp(VGA_DAC_WRITE_INDEX, i);
            outp(VGA_DAC_DATA, animation_palette[j++]);
            outp(VGA_DAC_DATA, animation_palette[j++]);
            outp(VGA_DAC_DATA, animation_palette[j++]);
        }
        if (height == 100)
            memcpy((void *)0xa3e80, animation_output, 32000);
        else
            memcpy((void *)0xa3200, animation_output, 38400);
        if (animation_sounds[animation_frame_index] > 0) {
            play_sound_effect((unsigned char)sound_channel, animation_sounds[animation_frame_index],
                              0, MIXER_FULL_VOLUME, 0x10000, 0x8000);
            sound_channel++;
            if (sound_channel > 6)
                sound_channel = 1;
        }
    }
    U1(); U1(); F4(); F4(); F4(); F4(); F4(); U2(); U2(); U2();
    fclose(file);
    for (i = 0; i < 256; ++i) {
        outp(VGA_DAC_WRITE_INDEX, i);
        outp(VGA_DAC_DATA, 0);
        outp(VGA_DAC_DATA, 0);
        outp(VGA_DAC_DATA, 0);
    }
    U2();
    for (i = 1; i <= 6; ++i)
        stop_mixer_channel((unsigned char)i);
    free_memory(animation_output);
    free_memory(animation_input);
    free_memory(animation_sounds);
    free_memory(animation_delays);
}

void log_debug_printf(const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    FILE *stream;

    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
    stream = fopen("dr.log", "a");
    fwrite(buf, 1, strlen(buf), stream);
    fclose(stream);
}




void fatal_multiplayer_error(void)
{
    release_menu_buffers();
    release_ui_buffers();
    release_game_buffers();
    release_race_buffers();
    close_sound_driver();
    shutdown_runtime();
    restore_keyboard();
    restore_text_mode();
    switch (multiplayer_error) {
    case 100:
        printf("DEATH RALLY MP-ERROR: Not enough low memory available. About 570k needed!\n");
        break;
    case 101:
        printf("DEATH RALLY MP-ERROR: IPX-driver not installed!\n");
        break;
    case 102:
        printf("DEATH RALLY MP-ERROR: Socket table is full!\n");
        break;
    case 103:
        printf("DEATH RALLY MP-ERROR: Socket already open!\n");
        break;
    case 104:
        printf("DEATH RALLY MP-ERROR: COM-PORT not detected!\n");
        break;
    default:
        printf("DEATH RALLY MP-ERROR: Unknown error!\n");
        break;
    }
    printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
    exit(0x70);
}



void detect_video_bank_kind(void)
{
    unsigned char rom[400];
    int index;

    memcpy(rom, (const void *)0xc0000, sizeof(rom));
    for (index = 0; index < 400; ++index) {
        if (rom[index] > 0x60 && rom[index] < 0x84) {
            rom[index] -= 0x20;
        }
    }
    video_bank_kind = 0;
    index = 0;
    for (; index < 400; ++index) {
        if (rom[index] == 'C' && rom[index + 1] == 'I'
            && rom[index + 2] == 'R' && rom[index + 3] == 'R'
            && rom[index + 4] == 'U' && rom[index + 5] == 'S') {
            video_bank_kind = 2;
        }
    }
}

void build_menu_color_ramp(float red, float green, float blue)
{
    int red_value;
    float dark_red_step;
    int green_value;
    float light_green_step;
    float dark_green_step;
    float dark_blue_step;
    int blue_value;
    float light_blue_step;
    int light;
    float light_red_step;
    int color;
    int dark;
    dark_red_step = (red - red / 10.0) * 0.0625;
    dark_green_step = (green - green / 10.0) * 0.0625;
    dark_blue_step = (blue - blue / 10.0) * 0.0625;
    color = 64;
    for (dark = 0; dark < 16; ++dark) {
        red_value = red / 10.0 + dark * dark_red_step;
        green_value = green / 10.0 + dark * dark_green_step;
        blue_value = blue / 10.0 + dark * dark_blue_step;
        set_palette_bgr(
            (unsigned char)blue_value,
            (unsigned char)green_value,
            (unsigned char)red_value,
            (unsigned char)color);
        ++color;
    }
    light_red_step = (63.0f - red) * 0.0625f;
    light_green_step = (63.0f - green) * 0.0625f;
    light_blue_step = (63.0f - blue) * 0.0625f;
    for (light = 0; light < 16; ++light) {
        red_value = red + light * light_red_step;
        green_value = green + light * light_green_step;
        blue_value = blue + light * light_blue_step;
        set_palette_bgr(
            (unsigned char)blue_value,
            (unsigned char)green_value,
            (unsigned char)red_value,
            (unsigned char)color);
        ++color;
    }
}

void build_menu_palette_ramp(float red, float green, float blue)
{
    int red_value;
    float light_green_step;
    int green_value;
    float dark_red_step;
    float dark_green_step;
    int light;
    int blue_value;
    float dark_blue_step;
    float light_blue_step;
    int color;
    float light_red_step;
    int dark;
    dark_red_step = (red - red / 10.0) * 0.0625;
    dark_green_step = (green - green / 10.0) * 0.0625;
    dark_blue_step = (blue - blue / 10.0) * 0.0625;
    color = 64;
    for (dark = 0; dark < 16; ++dark) {
        red_value = red / 10.0 + dark * dark_red_step;
        green_value = green / 10.0 + dark * dark_green_step;
        blue_value = blue / 10.0 + dark * dark_blue_step;
        normalized_menu_palette[color][0] = fixed_divide((unsigned)red_value << 16, 100 << 16);
        normalized_menu_palette[color][1] = fixed_divide((unsigned)green_value << 16, 100 << 16);
        normalized_menu_palette[color][2] = fixed_divide((unsigned)blue_value << 16, 100 << 16);
        ++color;
    }
    light_red_step = (63.0f - red) * 0.0625f;
    light_green_step = (63.0f - green) * 0.0625f;
    light_blue_step = (63.0f - blue) * 0.0625f;
    for (light = 0; light < 16; ++light) {
        red_value = red + light * light_red_step;
        green_value = green + light * light_green_step;
        blue_value = blue + light * light_blue_step;
        normalized_menu_palette[color][0] = fixed_divide((unsigned)red_value << 16, 100 << 16);
        normalized_menu_palette[color][1] = fixed_divide((unsigned)green_value << 16, 100 << 16);
        normalized_menu_palette[color][2] = fixed_divide((unsigned)blue_value << 16, 100 << 16);
        ++color;
    }
}

void menu_startup_hook(void)
{
}

void allocate_render_buffer(void)
{
    menu_screen_buffer = allocate_memory(0x4b000);
    menu_primary_buffer = menu_screen_buffer;
}

void load_menu_graphics(void)
{
    box_corners_dark = allocate_memory(0xa00);
    box_corners_light = allocate_memory(0xa00);
    copper_palette = allocate_memory(0x300);
    car_color_palette = allocate_memory(0x300);
    bg_copper_palette = allocate_memory(0x600);
    color_bar_graphic = allocate_memory(0x8ca);
    big_font_white = allocate_memory(0x18000);
    small_font_yellow = allocate_memory(0x6000);
    small_font_gray = allocate_memory(0x6000);
    small_font_white = allocate_memory(0x6000);
    medium_font_graphic = allocate_memory(0x1a28);
    menu_background = allocate_memory(0x4b000);
    multiplayer_banner_bg = allocate_memory(0x2e00);
    rank_column_graphic = allocate_memory(0x516c);
    results_panel_graphic = allocate_memory(0x19a20);
    rank_header_rank = allocate_memory(0x22e);
    rank_header_name = allocate_memory(0x71a);
    rank_header_points = allocate_memory(0x3ba);
    race_easy_banner = allocate_memory(0x3fc0);
    race_medium_banner = allocate_memory(0x3fc0);
    race_hard_banner = allocate_memory(0x3fc0);
    podium_header_name = allocate_memory(0x71a);
    podium_header_points = allocate_memory(0x3ba);
    podium_header_rank = allocate_memory(0x22e);
    points_easy_label = allocate_memory(0x2f4);
    points_medium_label = allocate_memory(0x2f4);
    points_hard_label = allocate_memory(0x2f4);
    placing_banner_graphic = allocate_memory(0x3a64);
    car_results_graphic = allocate_memory(0x1e780);
    driver_portraits[0] = allocate_memory(0x1000);
    driver_portraits[1] = allocate_memory(0x1000);
    driver_portraits[2] = allocate_memory(0x1000);
    driver_portraits[3] = allocate_memory(0x1000);
    driver_portraits[4] = allocate_memory(0x1000);
    driver_portraits[5] = allocate_memory(0x1000);
    driver_portraits[6] = allocate_memory(0x1000);
    driver_portraits[7] = allocate_memory(0x1000);
    driver_portraits[8] = allocate_memory(0x1000);
    driver_portraits[9] = allocate_memory(0x1000);
    driver_portraits[10] = allocate_memory(0x1000);
    driver_portraits[11] = allocate_memory(0x1000);
    driver_portraits[12] = allocate_memory(0x1000);
    driver_portraits[13] = allocate_memory(0x1000);
    driver_portraits[14] = allocate_memory(0x1000);
    driver_portraits[15] = allocate_memory(0x1000);
    driver_portraits[16] = allocate_memory(0x1000);
    driver_portraits[17] = allocate_memory(0x1000);
    driver_portraits[18] = allocate_memory(0x1000);
    driver_portraits[19] = allocate_memory(0x1000);
    mystery_portrait = allocate_memory(0x1000);
    bpa_read("MENU.BPA", bg_copper_palette, "bgcop.pal");
    bpa_read("MENU.BPA", archive_scratch, "15x150.bpk");
    bpk_decode(color_bar_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-big3a.bpk");
    bpk_decode(big_font_white, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-sma3a.bpk");
    bpk_decode(small_font_white, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-sma3b.bpk");
    bpk_decode(small_font_yellow, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-sma3c.bpk");
    bpk_decode(small_font_gray, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-med1a.bpk");
    bpk_decode(medium_font_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "rank1c.bpk");
    bpk_decode(rank_column_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "resupok1.bpk");
    bpk_decode(results_panel_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "mulsbg2.bpk");
    bpk_decode(multiplayer_banner_bg, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "rankinf1.bpk");
    bpk_decode(rank_header_rank, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "rankinf2.bpk");
    bpk_decode(rank_header_name, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "rankinf3.bpk");
    bpk_decode(rank_header_points, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "race-eas.bpk");
    bpk_decode(race_easy_banner, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "race-med.bpk");
    bpk_decode(race_medium_banner, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "race-har.bpk");
    bpk_decode(race_hard_banner, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "p-name.bpk");
    bpk_decode(podium_header_name, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "p-pist.bpk");
    bpk_decode(podium_header_points, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "p-rank.bpk");
    bpk_decode(podium_header_rank, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "pts-easy.bpk");
    bpk_decode(points_easy_label, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "pts-med.bpk");
    bpk_decode(points_medium_label, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "pts-hard.bpk");
    bpk_decode(points_hard_label, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "placing.bpk");
    bpk_decode(placing_banner_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "carres.bpk");
    bpk_decode(car_results_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face01.bpk");
    bpk_decode(driver_portraits[0], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face02.bpk");
    bpk_decode(driver_portraits[1], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face03.bpk");
    bpk_decode(driver_portraits[2], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face04.bpk");
    bpk_decode(driver_portraits[3], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face05.bpk");
    bpk_decode(driver_portraits[4], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face06.bpk");
    bpk_decode(driver_portraits[5], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face07.bpk");
    bpk_decode(driver_portraits[6], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face08.bpk");
    bpk_decode(driver_portraits[7], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face09.bpk");
    bpk_decode(driver_portraits[8], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face10.bpk");
    bpk_decode(driver_portraits[9], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face11.bpk");
    bpk_decode(driver_portraits[10], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face12.bpk");
    bpk_decode(driver_portraits[11], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face13.bpk");
    bpk_decode(driver_portraits[12], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face14.bpk");
    bpk_decode(driver_portraits[13], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face15.bpk");
    bpk_decode(driver_portraits[14], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face16.bpk");
    bpk_decode(driver_portraits[15], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face17.bpk");
    bpk_decode(driver_portraits[16], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face18.bpk");
    bpk_decode(driver_portraits[17], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face19.bpk");
    bpk_decode(driver_portraits[18], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "face20.bpk");
    bpk_decode(driver_portraits[19], archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "facexx.bpk");
    bpk_decode(mystery_portrait, archive_scratch);
    bpa_read("MENU.BPA", copper_palette, "copper.pal");
    bpa_read("MENU.BPA", car_color_palette, "carcol.pal");
    bpa_read("MENU.BPA", archive_scratch, "corn3a.bpk");
    bpk_decode(box_corners_light, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "corn3b.bpk");
    bpk_decode(box_corners_dark, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "menubg5.bpk");
    bpk_decode(menu_background, archive_scratch);
}

void release_menu_buffers(void)
{
    free_memory(box_corners_dark);
    free_memory(box_corners_light);
    free_memory(copper_palette);
    free_memory(car_color_palette);
    free_memory(bg_copper_palette);
    free_memory(menu_screen_buffer);
    free_memory(color_bar_graphic);
    free_memory(menu_background);
    free_memory(big_font_white);
    free_memory(small_font_yellow);
    free_memory(small_font_gray);
    free_memory(small_font_white);
    free_memory(medium_font_graphic);
    free_memory(multiplayer_banner_bg);
    free_memory(rank_column_graphic);
    free_memory(results_panel_graphic);
    free_memory(rank_header_rank);
    free_memory(rank_header_name);
    free_memory(rank_header_points);
    free_memory(race_easy_banner);
    free_memory(race_medium_banner);
    free_memory(race_hard_banner);
    free_memory(podium_header_name);
    free_memory(podium_header_points);
    free_memory(podium_header_rank);
    free_memory(points_easy_label);
    free_memory(points_medium_label);
    free_memory(points_hard_label);
    free_memory(placing_banner_graphic);
    free_memory(car_results_graphic);
    free_memory(driver_portraits[0]);
    free_memory(driver_portraits[1]);
    free_memory(driver_portraits[2]);
    free_memory(driver_portraits[3]);
    free_memory(driver_portraits[4]);
    free_memory(driver_portraits[5]);
    free_memory(driver_portraits[6]);
    free_memory(driver_portraits[7]);
    free_memory(driver_portraits[8]);
    free_memory(driver_portraits[9]);
    free_memory(driver_portraits[10]);
    free_memory(driver_portraits[11]);
    free_memory(driver_portraits[12]);
    free_memory(driver_portraits[13]);
    free_memory(driver_portraits[14]);
    free_memory(driver_portraits[15]);
    free_memory(driver_portraits[16]);
    free_memory(driver_portraits[17]);
    free_memory(driver_portraits[18]);
    free_memory(driver_portraits[19]);
    free_memory(mystery_portrait);
}

void load_ui_graphics(void)
{
    int index;

    menu_cursor_frame = 0;
    chat_text_graphic = allocate_memory(0x7530);
    face_selector_graphic = allocate_memory(0x1b18);
    face_arrows_graphic = allocate_memory(0x1100);
    enter_name_graphic = allocate_memory(0x5000);
    shop_header_active = allocate_memory(0x2800);
    shop_header_inactive = allocate_memory(0x2800);
    hall_of_fame_header = allocate_memory(0x8700);
    records_header_graphic = allocate_memory(0x2800);
    records_bar_graphic = allocate_memory(0xaa00);
    license_line_graphic = allocate_memory(0x111c);
    chat_line_graphic = allocate_memory(0x1900);
    menu_cursor_graphic = allocate_memory(0x4e20);
    big_font_gray = allocate_memory(0x18000);
    big_font_yellow = allocate_memory(0x18000);
    track_select_header = allocate_memory(0x2800);
    track_arrows_graphic = allocate_memory(0x1500);
    track_snapshots[0] = allocate_memory(0x3800);
    track_snapshots[1] = allocate_memory(0x3800);
    track_snapshots[2] = allocate_memory(0x3800);
    track_snapshots[3] = allocate_memory(0x3800);
    track_snapshots[4] = allocate_memory(0x3800);
    track_snapshots[5] = allocate_memory(0x3800);
    track_snapshots[6] = allocate_memory(0x3800);
    track_snapshots[7] = allocate_memory(0x3800);
    track_snapshots[8] = allocate_memory(0x3800);
    track_snapshots[9] = allocate_memory(0x3800);
    track_snapshots[10] = allocate_memory(0x3800);
    track_snapshots[11] = allocate_memory(0x3800);
    track_snapshots[12] = allocate_memory(0x3800);
    track_snapshots[13] = allocate_memory(0x3800);
    track_snapshots[14] = allocate_memory(0x3800);
    track_snapshots[15] = allocate_memory(0x3800);
    track_snapshots[16] = allocate_memory(0x3800);
    track_snapshots[17] = allocate_memory(0x3800);
    track_snapshots[18] = allocate_memory(0x3800);
    track_clear_snapshot = allocate_memory(0x3800);
    track_accept_snapshot = allocate_memory(0x3800);
    for (index = 0; index < 19; ++index) {
        bpa_read("MENU.BPA", archive_scratch, "trsnap2m.bpk");
        bpk_decode_slice(0x3800, index * 0x3800, track_snapshots[index], archive_scratch);
    }
    bpa_read("MENU.BPA", archive_scratch, "trsnap2m.bpk");
    bpk_decode_slice(0x3800, 0x3f000, track_clear_snapshot, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "trsnap2m.bpk");
    bpk_decode_slice(0x3800, 0x42800, track_accept_snapshot, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "cursor.bpk");
    bpk_decode(menu_cursor_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-big3b.bpk");
    bpk_decode(big_font_yellow, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "f-big3d.bpk");
    bpk_decode(big_font_gray, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "chatlin1.bpk");
    bpk_decode(chat_line_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "chattext.bpk");
    bpk_decode(chat_text_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "entertx2.bpk");
    bpk_decode(enter_name_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "shoptxt1.bpk");
    bpk_decode(shop_header_active, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "shoptxt2.bpk");
    bpk_decode(shop_header_inactive, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "fametxt.bpk");
    bpk_decode(hall_of_fame_header, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "recotxt.bpk");
    bpk_decode(records_header_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "recobar.bpk");
    bpk_decode(records_bar_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "lic-lin1.bpk");
    bpk_decode(license_line_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "facesel1.bpk");
    bpk_decode(face_selector_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "facearr1.bpk");
    bpk_decode(face_arrows_graphic, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "mseletx1.bpk");
    bpk_decode(track_select_header, archive_scratch);
    bpa_read("MENU.BPA", archive_scratch, "trarr1.bpk");
    bpk_decode(track_arrows_graphic, archive_scratch);
}

void load_default_menu_palette(void)
{
    unsigned char palette[768];
    int color, component, red, green, blue;
    bpa_read("MENU.BPA", palette, "menu.pal");
    for (color = 0; color < 256; ++color) {
        component = color;
        component *= 3;
        red = palette[component];
        green = palette[component + 1];
        blue = palette[component + 2];
        normalized_menu_palette[color][0] = fixed_divide((int)red << 16, 100 << 16);
        normalized_menu_palette[color][1] = fixed_divide((int)green << 16, 100 << 16);
        normalized_menu_palette[color][2] = fixed_divide((int)blue << 16, 100 << 16);
        backup_menu_palette[color][0] = fixed_divide((int)red << 16, 100 << 16);
        backup_menu_palette[color][1] = fixed_divide((int)green << 16, 100 << 16);
        backup_menu_palette[color][2] = fixed_divide((int)blue << 16, 100 << 16);
    }
}

void release_ui_buffers(void)
{
    free_memory(chat_text_graphic);
    free_memory(face_selector_graphic);
    free_memory(face_arrows_graphic);
    free_memory(enter_name_graphic);
    free_memory(shop_header_active);
    free_memory(shop_header_inactive);
    free_memory(hall_of_fame_header);
    free_memory(records_header_graphic);
    free_memory(records_bar_graphic);
    free_memory(license_line_graphic);
    free_memory(chat_line_graphic);
    free_memory(menu_cursor_graphic);
    free_memory(big_font_gray);
    free_memory(big_font_yellow);
    free_memory(track_select_header);
    free_memory(track_arrows_graphic);
    free_memory(track_snapshots[0]);
    free_memory(track_snapshots[1]);
    free_memory(track_snapshots[2]);
    free_memory(track_snapshots[3]);
    free_memory(track_snapshots[4]);
    free_memory(track_snapshots[5]);
    free_memory(track_snapshots[6]);
    free_memory(track_snapshots[7]);
    free_memory(track_snapshots[8]);
    free_memory(track_snapshots[9]);
    free_memory(track_snapshots[10]);
    free_memory(track_snapshots[11]);
    free_memory(track_snapshots[12]);
    free_memory(track_snapshots[13]);
    free_memory(track_snapshots[14]);
    free_memory(track_snapshots[15]);
    free_memory(track_snapshots[16]);
    free_memory(track_snapshots[17]);
    free_memory(track_snapshots[18]);
    free_memory(track_clear_snapshot);
    free_memory(track_accept_snapshot);
}

void _svb_vesa(int bank);
#pragma aux _svb_vesa = \
    "push edx" \
    "xor bx, bx" \
    "mov ax, 0x4f05" \
    "int 0x10" \
    "pop edx" \
    "inc bx" \
    "mov ax, 0x4f05" \
    "int 0x10" \
    parm [edx] modify exact [eax ebx edx];
void _svb_trident(int bank);
#pragma aux _svb_trident = \
    "push edx" \
    "mov al, 0xe" \
    "mov dx, 0x3c4" \
    "out dx, al" \
    "inc dx" \
    "pop eax" \
    "xor al, 2" \
    "out dx, al" \
    parm [edx] modify exact [eax edx];
void _svb_cirrus(int bank);
#pragma aux _svb_cirrus = \
    "shl dl, 4" \
    "push edx" \
    "mov dx, 0x3ce" \
    "mov al, 9" \
    "out dx, al" \
    "inc dx" \
    "pop eax" \
    "out dx, al" \
    "dec dx" \
    "mov al, 8" \
    "out dx, al" \
    parm [edx] modify exact [eax edx];

void select_video_bank(int bank)
{
    switch (video_bank_kind) {
    case 0: _svb_vesa(bank); break;
    case 1: _svb_trident(bank); break;
    case 2: _svb_cirrus(bank); break;
    }
}


#define VGA_BYTE (*(volatile unsigned char *)VGA_FRAMEBUFFER)

int probe_video_bank_alias(void)
{
    detect_video_bank_kind();
    set_video_bank(0);
    VGA_BYTE = 0;
    set_video_bank(1);
    VGA_BYTE = 0;
    set_video_bank(0);
    VGA_BYTE = 1;
    set_video_bank(1);
    if (VGA_BYTE == 1) {
        return 1;
    }
    set_video_bank(0);
    VGA_BYTE = 0;
    set_video_bank(1);
    VGA_BYTE = 0;
    return 0;
}

void present_title_buffer(void)
{
    set_video_bank(0);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer, VGA_BANK_DWORDS);
    set_video_bank(1);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + VGA_BANK_SIZE, VGA_BANK_DWORDS);
    set_video_bank(2);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 2 * VGA_BANK_SIZE, VGA_BANK_DWORDS);
    set_video_bank(3);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 3 * VGA_BANK_SIZE, VGA_BANK_DWORDS);
    set_video_bank(4);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 4 * VGA_BANK_SIZE, VGA_LAST_BANK_DWORDS);
}

void present_lower_banks(void)
{
    set_video_bank(3);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 3 * VGA_BANK_SIZE, VGA_BANK_DWORDS);
    set_video_bank(4);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 4 * VGA_BANK_SIZE, VGA_LAST_BANK_DWORDS);
}

void present_menu_buffer(void)
{
    set_video_bank(0);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer, VGA_BANK_DWORDS);
    set_video_bank(1);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + VGA_BANK_SIZE, VGA_BANK_DWORDS);
    set_video_bank(2);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 2 * VGA_BANK_SIZE, VGA_BANK_DWORDS);
    set_video_bank(3);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 3 * VGA_BANK_SIZE, VGA_BANK_DWORDS);
    set_video_bank(4);
    copy_dwords(VGA_FRAMEBUFFER, menu_screen_buffer + 4 * VGA_BANK_SIZE, VGA_LAST_BANK_DWORDS);
}

void draw_bitmap_text(const unsigned char *font, const char *widths,
                      const char *text, int offset)
{
    int width = (unsigned char)widths[0];
    int height = (unsigned char)widths[1];
    int index = 0;
    const unsigned char *source;
    int glyph_size;
    const char *current;
    unsigned char *destination;
    glyph_size = width * height;
    current = text;
    for (; index < strlen(text); ++current, ++index) {
        if ((unsigned char)*current == 250) {
            ++offset;
        } else {
            destination = menu_screen_buffer + offset;
            source = font + ((unsigned char)*current - 32) * glyph_size;
            copy_menu_frame_pixels(destination, source, width, height);
            offset += (unsigned char)widths[(unsigned char)*current - 30];
        }
    }
}
