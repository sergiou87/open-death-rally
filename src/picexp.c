#include <stdio.h>
#include <stdlib.h>
#include "pcx.h"
#include "racerun.h"
#include <string.h>
#include "drally.h"
#include "race.h"
#include "network.h"
#include "particle.h"
#include "blit.h"
#include "raceblit.h"
#include "soundcfg.h"
#include "palette.h"
#include "controls.h"
#include "assets.h"
#include "splitscreen.h"
#include "glyphs.h"
#include "platform/platform.h"

extern int race_hud_minimized;
extern int race_music_enabled;
extern int race_sfx_enabled;
extern int race_shadows_enabled;
extern int track_decorations_enabled;
extern int music_volume;
extern int menu_sound_volume;
extern int race_cheat_override;
void set_music_gain(int gain);
void set_effects_gain(int gain);
void save_configuration(void);

extern unsigned char *particle_background;
static RaceOverlayRedrawFn g_overlay_redraw_fn = NULL;
static unsigned char *g_split_overlay_bg = NULL;

void set_race_overlay_redraw(RaceOverlayRedrawFn fn)
{
    g_overlay_redraw_fn = fn;
}

static void refresh_overlay_particles_from_buffer(void)
{
    int i;
    for (i = 0; i < 969; ++i) {
        if (sprite_particles[i].phase != 100) {
            int sx = (i / 19) * 4;
            int sy = (i % 19) * 4;
            copy_particle_rows(&sprite_particles[i].pixels[0][0],
                               message_overlay_buffer + sy * 204 + sx, 4, 204);
        }
    }
}

static void step_picture_particles_fast(int done)
{
    if (!done) {
        int sub;
        for (sub = 0; sub < 5; ++sub) {
            update_picture_particles();
            if (particle_settled_count >= 968)
                break;
        }
        copy_dwords(particle_frame_buffer + 0x5000, particle_background + 0x5000, 0x2a80);
        update_picture_particles();
    } else {
        update_picture_particles();
    }
}

static void capture_overlay_background(unsigned char *dst_320x200)
{
    if (split_screen_active) {
        int fb_w = split_screen_fb_width();
        int fb_h = split_screen_fb_height();
        size_t fb_bytes = (size_t)fb_w * (size_t)fb_h;
        if (g_split_overlay_bg) {
            free_memory(g_split_overlay_bg);
            g_split_overlay_bg = NULL;
        }
        g_split_overlay_bg = allocate_memory((int)fb_bytes);
        memcpy(g_split_overlay_bg, VGA_FRAMEBUFFER, fb_bytes);
        memset(dst_320x200, 0, 64000);
    } else {
        int source, offset;
        for (source = 0, offset = 0; offset < 64000; offset += 320, source += 512)
            memcpy(dst_320x200 + offset, race_frame_buffer + 96 + source, 320);
    }
}

static void release_overlay_background(void)
{
    if (g_split_overlay_bg) {
        free_memory(g_split_overlay_bg);
        g_split_overlay_bg = NULL;
    }
}

static void blit_overlay_to_vga(const unsigned char *src_320x200, int y_start, int y_count)
{
    if (split_screen_active && g_split_overlay_bg) {
        int fb_w = split_screen_fb_width();
        int fb_h = split_screen_fb_height();
        int scale_x = fb_w / 320;
        int scale_y = fb_h / 200;
        int dst_y0 = y_start * scale_y;
        int dst_rows = y_count * scale_y;
        int i, r;

        memcpy(VGA_FRAMEBUFFER + dst_y0 * fb_w,
               g_split_overlay_bg + dst_y0 * fb_w,
               (size_t)dst_rows * (size_t)fb_w);

        if (src_320x200 == particle_background)
            return;

        /* Composite active 4x4 banner particles at 2x (8x8) over the crisp 640x400 scene. */
        if (scale_x == 2 && scale_y == 2) {
            for (i = 0; i < 969; ++i) {
                int x, y;
                if (sprite_particles[i].phase == 100)
                    continue;
                x = (sprite_particles[i].x + 32768) >> 16;
                y = (sprite_particles[i].y + 32768) >> 16;
                if (x < 0 || x > 316 || y < 0 || y > 196)
                    continue;
                for (r = 0; r < 4; ++r) {
                    int py = y + r;
                    unsigned char *dst0, *dst1;
                    const unsigned char *s;
                    if (py < y_start || py >= y_start + y_count)
                        continue;
                    dst0 = VGA_FRAMEBUFFER + (py * 2) * fb_w + x * 2;
                    dst1 = dst0 + fb_w;
                    s = sprite_particles[i].pixels[r];
                    dst0[0] = dst0[1] = dst1[0] = dst1[1] = s[0];
                    dst0[2] = dst0[3] = dst1[2] = dst1[3] = s[1];
                    dst0[4] = dst0[5] = dst1[4] = dst1[5] = s[2];
                    dst0[6] = dst0[7] = dst1[6] = dst1[7] = s[3];
                }
            }
        } else {
            int row;
            for (row = y_start; row < y_start + y_count; ++row)
                memcpy(VGA_FRAMEBUFFER + row * fb_w, src_320x200 + row * 320, 320);
        }
    } else {
        copy_dwords(VGA_FRAMEBUFFER + y_start * 320,
                    src_320x200 + y_start * 320,
                    (y_count * 320) >> 2);
    }
}

void show_picture_explosion(int auto_exit)
{
    int done;
    int count;
    int i;
    int pressed;
    int saved_f1;
    int heights[204];
    PlatformInputMethod last_method;
    PlatformGamepadType last_pad;
    saved_f1 = 0;
    particle_source_x = 0;
    particle_source_y = 0;
    particle_launch_index = 0;
    particle_spawn_progress = 0;
    particle_frame_buffer = allocate_memory(64000);
    particle_background = allocate_memory(64000);
    memset(particle_frame_buffer, 0, 64000);
    capture_overlay_background(particle_background);
    for (i = 0; i < 969; ++i) {
        sprite_particles[i].x = 0;
        sprite_particles[i].y = 0;
        sprite_particles[i].y_velocity = 0;
        sprite_particles[i].x_velocity = 0;
        sprite_particles[i].phase = 100;
    }
    for (i = 0; i < 100; ++i)
        particle_launch_x[i] = rand() % 316;
    copy_dwords(particle_frame_buffer, particle_background, 16000);
    blit_overlay_to_vga(particle_frame_buffer, 0, 200);
    stop_mixer_channel(5);
    play_sound_effect(5, 17, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    platform_input_clear_buttons();
    pressed = 0;
    done = 0;
    particle_settled_count = 0;
    last_method = platform_input_get_last_method();
    last_pad = platform_input_get_gamepad_type();
    do {
        if (particle_settled_count >= 968 && !done) {
            stop_mixer_channel(5);
            done = 1;
        }
        poll_joystick_keys();
        if (g_overlay_redraw_fn) {
            PlatformInputMethod cur_method = platform_input_get_last_method();
            PlatformGamepadType cur_pad = platform_input_get_gamepad_type();
            if (cur_method != last_method || cur_pad != last_pad) {
                last_method = cur_method;
                last_pad = cur_pad;
                g_overlay_redraw_fn();
                refresh_overlay_particles_from_buffer();
            }
        }
        if (keyboard_state[KEY_ENTER] || keyboard_state[KEY_KP_ENTER])
            pressed = 1;
        if (race_quit_state == -1 && (keyboard_state[KEY_Y] || keyboard_state[KEY_N]))
            pressed = 1;
        if (race_quit_state == -2 && keyboard_state[KEY_ESC]) {
            pressed = 1;
            race_quit_state = -1;
        }
        if (platform_input_consume_button(PLATFORM_BTN_A) ||
            platform_input_consume_button(PLATFORM_BTN_START)) {
            pressed = 1;
            if (race_quit_state == -1)
                race_quit_state = 1;
        }
        if (platform_input_consume_button(PLATFORM_BTN_B)) {
            if (race_quit_state == -1)
                pressed = 1;
            else if (race_quit_state == -2) {
                pressed = 1;
                race_quit_state = -1;
            }
        }
        if (keyboard_state[KEY_F1] || platform_input_consume_button(PLATFORM_BTN_BACK)) {
            pressed = 1;
            saved_f1 = 1;
        }
        if (race_quit_state == -1 && keyboard_state[KEY_Y] == 1)
            race_quit_state = 1;
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        blit_overlay_to_vga(particle_frame_buffer, 64, 136);
        platform_video_present();
        copy_dwords(particle_frame_buffer + 0x5000, particle_background + 0x5000, 0x2a80);
        particle_step_count = race_frame_ticks;
        if (particle_step_count < 1)
            particle_step_count = 1;
        step_picture_particles_fast(done);
        if (particle_settled_count >= 968 && auto_exit)
            pressed = 1;
    } while (!pressed);
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    stop_mixer_channel(5);
    for (i = 0; i < 102; ++i)
        heights[i] = -(i / 25);
    for (i = 102; i < 204; ++i)
        heights[i] = heights[204 - i];
    {

        particle_source_y = 0;
        count = 0;
        particle_gravity = 0x3333;
        particle_source_x = 0;
    }
    for (i = 0; i < 969; ++i) {
        if (sprite_particles[i].phase != 100)
            ++count;
        sprite_particles[i].y_velocity = (heights[particle_source_x] + rand() % 3) << 16;
        sprite_particles[i].x_velocity = (rand() % 4 - 2) << 16;
        copy_particle_rows(&sprite_particles[i].pixels[0][0],
                           message_overlay_buffer + particle_source_y * 204 + particle_source_x, 4, 204);
        particle_source_y += 4;
        if (particle_source_y == 76) {
            particle_source_y = 0;
            particle_source_x += 4;
        }
    }
    play_sound_effect(5, 21, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    particle_step_count = 2;
    for (;;) {
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        blit_overlay_to_vga(particle_frame_buffer, 0, 200);
        platform_video_present();
        copy_dwords(particle_frame_buffer, particle_background, 16000);
        if (update_sprite_particles() >= count)
            break;
        particle_step_count = (race_frame_ticks < 1 ? 1 : race_frame_ticks) * 2;
    }
    stop_mixer_channel(5);
    blit_overlay_to_vga(particle_background, 0, 200);
    release_overlay_background();
    free_memory(particle_frame_buffer);
    free_memory(particle_background);
    race_frame_ticks = 0;
    pending_race_ticks = race_frame_ticks;
    race_total_ticks = 0;
    race_total_ticks = next_network_send_tick;
    last_overlay_tick = race_total_ticks;
    g_overlay_redraw_fn = NULL;
    if (saved_f1)
        keyboard_state[KEY_F1] = 1;
}

static unsigned char find_race_pal_color(int tr, int tg, int tb)
{
    int i, best = 0, best_dist = 0x7fffffff;
    for (i = 1; i < 256; ++i) {
        int dr = (int)track_palette[i * 3 + 0] - tr;
        int dg = (int)track_palette[i * 3 + 1] - tg;
        int db = (int)track_palette[i * 3 + 2] - tb;
        int d = dr * dr + dg * dg + db * db;
        if (d < best_dist) {
            best_dist = d;
            best = i;
        }
    }
    return (unsigned char)best;
}

static void draw_pause_centered_row(int row, const char *text)
{
    int w = measure_race_text(text);
    int px = (192 - w) / 2;
    if (px < 0)
        px = 0;
    draw_overlay_text_px(px, row, text);
}

static void highlight_overlay_row(int row)
{
    unsigned char col = find_race_pal_color(24, 6, 4);
    int y0 = 5 + row * 8;
    int r;
    for (r = 0; r < 8; ++r) {
        if (y0 + r >= 0 && y0 + r < 76)
            memset(message_overlay_buffer + (y0 + r) * 204 + 6, col, 192);
    }
}

static void draw_pause_setting_row(int row, int selected, const char *label, const char *val)
{
    char line[40];
    int lbl_len = (int)strlen(label);
    int val_len = (int)strlen(val);
    int spaces = 30 - lbl_len - val_len;
    int pos = 0;

    if (selected)
        highlight_overlay_row(row);
    line[pos++] = selected ? '>' : ' ';
    line[pos++] = ' ';
    memcpy(line + pos, label, (size_t)lbl_len);
    pos += lbl_len;
    if (spaces < 1)
        spaces = 1;
    while (spaces-- > 0 && pos < (int)sizeof(line) - val_len - 1)
        line[pos++] = ' ';
    memcpy(line + pos, val, (size_t)val_len);
    pos += val_len;
    line[pos] = '\0';
    draw_overlay_text_px(0, row, line);
}

enum {
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
    PAUSE_DISP_WINDOW_MODE = 0,
    PAUSE_DISP_RESOLUTION,
    PAUSE_DISP_SCALING,
#else
    PAUSE_DISP_SCALING = 0,
#endif
    PAUSE_DISP_SHOW_FPS,
    PAUSE_DISP_SHADOWS,
    PAUSE_DISP_TRACK_DETAILS,
    PAUSE_DISP_STATUS_BAR,
    PAUSE_DISP_COUNT
};

static void draw_pause_menu_buffer(int page, int sel)
{
    copy_overlay_buffer();
    if (page == 0) {
        const char *items[4];
        int i;
        items[0] = race_cheat_override ? "RESUME DEMO" : "RESUME RACE";
        items[1] = "SETTINGS";
        items[2] = "INFO SCREEN";
        items[3] = race_cheat_override ? "ABORT DEMO" : "ABORT RACE";

        draw_overlay_text(0, 0, "     G A M E   P A U S E D !    ");
        for (i = 0; i < 4; ++i) {
            char line[36];
            int row = 2 + i;
            if (sel == i)
                highlight_overlay_row(row);
            snprintf(line, sizeof(line), "       %c %s",
                     (sel == i) ? '>' : ' ', items[i]);
            draw_overlay_text_px(0, row, line);
        }
    } else if (page == 1) {
        draw_overlay_text(0, 0, "         S E T T I N G S        ");
        draw_pause_setting_row(2, sel == 0, "DISPLAY",       ">");
        draw_pause_setting_row(3, sel == 1, "MUSIC",         race_music_enabled ? "ON" : "OFF");
        draw_pause_setting_row(4, sel == 2, "SOUND FX",      race_sfx_enabled ? "ON" : "OFF");
    } else {
        const char *raw_sm = platform_video_scaling_mode_name(platform_video_get_scaling_mode());
        char sm_str[20];
        int k;
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        int row = 1;
#else
        int row = 2;
#endif
        for (k = 0; k < (int)sizeof(sm_str) - 1 && raw_sm[k]; ++k) {
            char c = raw_sm[k];
            sm_str[k] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
        }
        sm_str[k] = '\0';

        draw_overlay_text(0, 0, "          D I S P L A Y         ");
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        {
            PlatformWindowMode wmode = platform_video_get_window_mode();
            const char *raw_wm = platform_video_window_mode_name(wmode);
            char wm_str[20];
            char res_str[20];
            int win_w = 0, win_h = 0;
            for (k = 0; k < (int)sizeof(wm_str) - 1 && raw_wm[k]; ++k) {
                char c = raw_wm[k];
                wm_str[k] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
            }
            wm_str[k] = '\0';
            platform_video_get_resolution(&win_w, &win_h);
            if (wmode == PLATFORM_WINDOW_FULLSCREEN) {
                snprintf(res_str, sizeof(res_str), "%dX%d", win_w, win_h);
            } else if (wmode == PLATFORM_WINDOW_BORDERLESS) {
                snprintf(res_str, sizeof(res_str), "NATIVE");
            } else {
                snprintf(res_str, sizeof(res_str), "WINDOW");
            }
            draw_pause_setting_row(row++, sel == PAUSE_DISP_WINDOW_MODE, "WINDOW MODE", wm_str);
            draw_pause_setting_row(row++, sel == PAUSE_DISP_RESOLUTION, "RESOLUTION", res_str);
        }
#endif
        draw_pause_setting_row(row++, sel == PAUSE_DISP_SCALING,       "SCALING",       sm_str);
        draw_pause_setting_row(row++, sel == PAUSE_DISP_SHOW_FPS,      "SHOW FPS",      platform_video_get_show_fps() ? "ON" : "OFF");
        draw_pause_setting_row(row++, sel == PAUSE_DISP_SHADOWS,       "SHADOWS",       race_shadows_enabled ? "ON" : "OFF");
        draw_pause_setting_row(row++, sel == PAUSE_DISP_TRACK_DETAILS, "TRACK DETAILS", track_decorations_enabled ? "ON" : "OFF");
        draw_pause_setting_row(row++, sel == PAUSE_DISP_STATUS_BAR,    "STATUS BAR",    race_hud_minimized ? "ON" : "OFF");
    }

    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        draw_pause_centered_row(8, GLYPH_TOK_CONFIRM " ACCEPT     " GLYPH_TOK_BACK " BACK");
    } else {
        draw_pause_centered_row(8, "ENTER:ACCEPT   ESC:BACK");
    }
}

static void toggle_pause_setting(int sel)
{
    switch (sel) {
    case 1:
        race_music_enabled = !race_music_enabled;
        if (race_music_enabled && music_volume == 0)
            music_volume = 0x8000;
        set_music_gain(race_music_enabled ? music_volume : 0);
        break;
    case 2:
        race_sfx_enabled = !race_sfx_enabled;
        if (race_sfx_enabled && menu_sound_volume == 0)
            menu_sound_volume = 0x8000;
        set_effects_gain(race_sfx_enabled ? menu_sound_volume : 0);
        break;
    default:
        break;
    }
}

static void toggle_pause_display_setting(int sel, int dir)
{
    switch (sel) {
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
    case PAUSE_DISP_WINDOW_MODE: {
        int cur = (int)platform_video_get_window_mode();
        int next = (cur + dir + PLATFORM_WINDOW_MODE_COUNT) % PLATFORM_WINDOW_MODE_COUNT;
        platform_video_set_window_mode((PlatformWindowMode)next);
        save_configuration();
        break;
    }
    case PAUSE_DISP_RESOLUTION: {
        int count = platform_video_get_resolution_count();
        if (platform_video_get_window_mode() == PLATFORM_WINDOW_FULLSCREEN && count > 0) {
            int cur = platform_video_get_resolution_index();
            int next = (cur + dir + count) % count;
            platform_video_set_resolution_index(next);
            save_configuration();
        }
        break;
    }
#endif
    case PAUSE_DISP_SCALING: {
        int cur = (int)platform_video_get_scaling_mode();
        int next = (cur + dir + PLATFORM_SCALING_COUNT) % PLATFORM_SCALING_COUNT;
        platform_video_set_scaling_mode((PlatformScalingMode)next);
        save_configuration();
        break;
    }
    case PAUSE_DISP_SHOW_FPS:
        platform_video_set_show_fps(!platform_video_get_show_fps());
        save_configuration();
        break;
    case PAUSE_DISP_SHADOWS:
        race_shadows_enabled = !race_shadows_enabled;
        save_configuration();
        break;
    case PAUSE_DISP_TRACK_DETAILS:
        track_decorations_enabled = !track_decorations_enabled;
        save_configuration();
        break;
    case PAUSE_DISP_STATUS_BAR:
        race_hud_minimized = !race_hud_minimized;
        save_configuration();
        break;
    default:
        break;
    }
}

void show_race_pause_menu(void)
{
    int done, count, i, finished, saved_f1;
    int page = 0, sel = 0;
    int heights[204];
    int prev_up = 0, prev_down = 0, prev_left = 0, prev_right = 0;
    int prev_enter = 0, prev_esc = 0, prev_f1 = 0;
    PlatformInputMethod last_method;
    PlatformGamepadType last_pad;

    saved_f1 = 0;
    draw_pause_menu_buffer(page, sel);

    particle_source_x = 0;
    particle_source_y = 0;
    particle_launch_index = 0;
    particle_spawn_progress = 0;
    particle_frame_buffer = allocate_memory(64000);
    particle_background = allocate_memory(64000);
    memset(particle_frame_buffer, 0, 64000);
    capture_overlay_background(particle_background);
    for (i = 0; i < 969; ++i) {
        sprite_particles[i].x = 0;
        sprite_particles[i].y = 0;
        sprite_particles[i].y_velocity = 0;
        sprite_particles[i].x_velocity = 0;
        sprite_particles[i].phase = 100;
    }
    for (i = 0; i < 100; ++i)
        particle_launch_x[i] = rand() % 316;
    copy_dwords(particle_frame_buffer, particle_background, 16000);
    blit_overlay_to_vga(particle_frame_buffer, 0, 200);
    stop_mixer_channel(5);
    play_sound_effect(5, 17, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    platform_input_clear_buttons();
    finished = 0;
    done = 0;
    particle_settled_count = 0;
    last_method = platform_input_get_last_method();
    last_pad = platform_input_get_gamepad_type();
    if (joystick_enabled > 0) {
        read_joystick();
        prev_up    = (joystick_center_y - 50 > joystick_raw_y);
        prev_down  = (joystick_center_y + 50 < joystick_raw_y);
        prev_left  = (joystick_center_x - 50 > joystick_raw_x);
        prev_right = (joystick_center_x + 50 < joystick_raw_x);
    }

    do {
        int cur_up, cur_down, cur_left, cur_right, cur_enter, cur_esc, cur_f1;
        int move_up, move_down, move_left, move_right, accept, back, start_btn;
        int stick_up = 0, stick_down = 0, stick_left = 0, stick_right = 0;
        int dirty = 0;
        PlatformInputMethod cur_method;
        PlatformGamepadType cur_pad;

        if (particle_settled_count >= 968 && !done) {
            stop_mixer_channel(5);
            done = 1;
        }
        poll_joystick_keys();
        if (joystick_enabled > 0) {
            read_joystick();
            stick_up    = (joystick_center_y - 50 > joystick_raw_y);
            stick_down  = (joystick_center_y + 50 < joystick_raw_y);
            stick_left  = (joystick_center_x - 50 > joystick_raw_x);
            stick_right = (joystick_center_x + 50 < joystick_raw_x);
        }

        cur_up    = (keyboard_state[KEY_UP] != 0)    || stick_up;
        cur_down  = (keyboard_state[KEY_DOWN] != 0)  || stick_down;
        cur_left  = (keyboard_state[KEY_LEFT] != 0)  || stick_left;
        cur_right = (keyboard_state[KEY_RIGHT] != 0) || stick_right;
        cur_enter = (keyboard_state[KEY_ENTER] != 0) || (keyboard_state[KEY_KP_ENTER] != 0) || (keyboard_state[KEY_SPACE] != 0);
        cur_esc   = (keyboard_state[KEY_ESC] != 0);
        cur_f1    = (keyboard_state[KEY_F1] != 0);

        {
            int btn_up    = platform_input_consume_button(PLATFORM_BTN_DPAD_UP);
            int btn_down  = platform_input_consume_button(PLATFORM_BTN_DPAD_DOWN);
            int btn_left  = platform_input_consume_button(PLATFORM_BTN_DPAD_LEFT);
            int btn_right = platform_input_consume_button(PLATFORM_BTN_DPAD_RIGHT);
            int btn_a     = platform_input_consume_button(PLATFORM_BTN_A);
            int btn_b     = platform_input_consume_button(PLATFORM_BTN_B);
            int btn_start = platform_input_consume_button(PLATFORM_BTN_START);
            int btn_back  = platform_input_consume_button(PLATFORM_BTN_BACK);

            move_up    = (cur_up && !prev_up)       || btn_up;
            move_down  = (cur_down && !prev_down)   || btn_down;
            move_left  = (cur_left && !prev_left)   || btn_left;
            move_right = (cur_right && !prev_right) || btn_right;
            accept     = (cur_enter && !prev_enter) || btn_a;
            back       = (cur_esc && !prev_esc)     || btn_b;
            start_btn  = btn_start;

            prev_up = cur_up; prev_down = cur_down;
            prev_left = cur_left; prev_right = cur_right;
            prev_enter = cur_enter; prev_esc = cur_esc;

            if ((cur_f1 && !prev_f1) || btn_back) {
                finished = 1;
                saved_f1 = 1;
            }
            prev_f1 = cur_f1;
        }

        if (!finished) {
            int count_items = (page == 0) ? 4 : (page == 1 ? 3 : PAUSE_DISP_COUNT);
            if (move_up) {
                sel = (sel + count_items - 1) % count_items;
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
                if (page == 2 && sel == PAUSE_DISP_RESOLUTION &&
                    platform_video_get_window_mode() != PLATFORM_WINDOW_FULLSCREEN)
                    sel = (sel + count_items - 1) % count_items;
#endif
                dirty = 1;
            } else if (move_down) {
                sel = (sel + 1) % count_items;
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
                if (page == 2 && sel == PAUSE_DISP_RESOLUTION &&
                    platform_video_get_window_mode() != PLATFORM_WINDOW_FULLSCREEN)
                    sel = (sel + 1) % count_items;
#endif
                dirty = 1;
            } else if (page == 1 && (move_left || move_right)) {
                if (sel == 0 && move_right) {
                    page = 2;
                    sel = 0;
                    dirty = 1;
                } else if (sel > 0) {
                    toggle_pause_setting(sel);
                    dirty = 1;
                }
            } else if (page == 2 && (move_left || move_right)) {
                toggle_pause_display_setting(sel, move_right ? 1 : -1);
                dirty = 1;
            } else if (accept) {
                if (page == 0) {
                    if (sel == 0) {
                        finished = 1;
                    } else if (sel == 1) {
                        page = 1;
                        sel = 0;
                        dirty = 1;
                    } else if (sel == 2) {
                        finished = 1;
                        saved_f1 = 1;
                    } else if (sel == 3) {
                        finished = 1;
                        race_quit_state = -1;
                    }
                } else if (page == 1) {
                    if (sel == 0) {
                        page = 2;
                        sel = 0;
                        dirty = 1;
                    } else {
                        toggle_pause_setting(sel);
                        dirty = 1;
                    }
                } else {
                    toggle_pause_display_setting(sel, 1);
                    dirty = 1;
                }
            } else if (back) {
                if (page == 2) {
                    page = 1;
                    sel = 0;
                    dirty = 1;
                } else if (page == 1) {
                    page = 0;
                    sel = 1;
                    dirty = 1;
                } else {
                    finished = 1;
                }
            } else if (start_btn) {
                finished = 1;
            }
        }

        cur_method = platform_input_get_last_method();
        cur_pad = platform_input_get_gamepad_type();
        if (cur_method != last_method || cur_pad != last_pad) {
            last_method = cur_method;
            last_pad = cur_pad;
            dirty = 1;
        }

        if (dirty) {
            draw_pause_menu_buffer(page, sel);
            refresh_overlay_particles_from_buffer();
        }

        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        blit_overlay_to_vga(particle_frame_buffer, 64, 136);
        platform_video_present();
        copy_dwords(particle_frame_buffer + 0x5000, particle_background + 0x5000, 0x2a80);
        particle_step_count = race_frame_ticks;
        if (particle_step_count < 1)
            particle_step_count = 1;
        step_picture_particles_fast(done);
    } while (!finished);

    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    platform_input_clear_buttons();
    stop_mixer_channel(5);
    for (i = 0; i < 102; ++i)
        heights[i] = -(i / 25);
    for (i = 102; i < 204; ++i)
        heights[i] = heights[204 - i];
    particle_source_y = 0;
    count = 0;
    particle_gravity = 0x3333;
    particle_source_x = 0;
    for (i = 0; i < 969; ++i) {
        if (sprite_particles[i].phase != 100)
            ++count;
        sprite_particles[i].y_velocity = (heights[particle_source_x] + rand() % 3) << 16;
        sprite_particles[i].x_velocity = (rand() % 4 - 2) << 16;
        copy_particle_rows(&sprite_particles[i].pixels[0][0],
                           message_overlay_buffer + particle_source_y * 204 + particle_source_x, 4, 204);
        particle_source_y += 4;
        if (particle_source_y == 76) {
            particle_source_y = 0;
            particle_source_x += 4;
        }
    }
    play_sound_effect(5, 21, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    particle_step_count = 2;
    for (;;) {
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        blit_overlay_to_vga(particle_frame_buffer, 0, 200);
        platform_video_present();
        copy_dwords(particle_frame_buffer, particle_background, 16000);
        if (update_sprite_particles() >= count)
            break;
        particle_step_count = (race_frame_ticks < 1 ? 1 : race_frame_ticks) * 2;
    }
    stop_mixer_channel(5);
    blit_overlay_to_vga(particle_background, 0, 200);
    release_overlay_background();
    free_memory(particle_frame_buffer);
    free_memory(particle_background);
    race_frame_ticks = 0;
    pending_race_ticks = race_frame_ticks;
    race_total_ticks = 0;
    race_total_ticks = next_network_send_tick;
    last_overlay_tick = race_total_ticks;
    if (saved_f1)
        keyboard_state[KEY_F1] = 1;
}
int consume_network_marker(unsigned char value)
{
    int peer, block, index, matches;
    if (multiplayer_enabled && !split_screen_active && incoming_rings[0] != NULL) {
        poll_network_input();
        for (peer = 0; peer < race_car_count; ++peer) {
            for (block = 0; block < 10; ++block) {
                matches = 0;
                for (index = 0; index < 10; ++index) {
                    if (incoming_rings[peer]->data[
                            (incoming_rings[peer]->write_index - (block * 10 + index)) & 4095] == value)
                        ++matches;
                }
                if (matches == 9) {
                    for (index = 0; index < 10; ++index)
                        incoming_rings[peer]->data[
                            (incoming_rings[peer]->write_index - (block * 10 + index)) & 4095] = 0;
                    return 1;
                }
            }
        }
    }
    return 0;
}
void repeat_network_byte(unsigned char value)
{
    int index;
    if (multiplayer_enabled && !split_screen_active && outgoing_ring != NULL) {
        for (index = 0; index < 10; ++index) {
            outgoing_ring->data[outgoing_ring->write_index & 4095] = value;
            ++outgoing_ring->write_index;
        }
        flush_network_output();
    }
}
extern volatile int race_network_output_active;
#define race_network_sync_active race_network_output_active
void run_picture_explosion(int mode)
{
    int done;
    int count;
    int j;
    int i;
    int pressed;
    int heights[204];
    PlatformInputMethod last_method;
    PlatformGamepadType last_pad;
    race_network_sync_active = 0;
    particle_source_x = 0;
    particle_source_y = 0;
    particle_launch_index = 0;
    particle_spawn_progress = 0;
    particle_frame_buffer = allocate_memory(64000);
    particle_background = allocate_memory(64000);
    memset(particle_frame_buffer, 0, 64000);
    capture_overlay_background(particle_background);
    for (i = 0; i < 969; ++i) {
        sprite_particles[i].x = 0;
        sprite_particles[i].y = 0;
        sprite_particles[i].y_velocity = 0;
        sprite_particles[i].x_velocity = 0;
        sprite_particles[i].phase = 100;
    }
    { int m316 = 316; for (i = 0; i < 100; ++i) particle_launch_x[i] = rand() % m316; }
    copy_dwords(particle_frame_buffer, particle_background, 16000);
    blit_overlay_to_vga(particle_frame_buffer, 0, 200);
    stop_mixer_channel(5);
    play_sound_effect(5, 17, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    for (j = 0; j < 256; ++j)
        keyboard_state[j] = 0;
    platform_input_clear_buttons();
    pressed = 0;
    particle_settled_count = 0;
    done = 0;
    last_method = platform_input_get_last_method();
    last_pad = platform_input_get_gamepad_type();
    do {
        if (g_overlay_redraw_fn) {
            PlatformInputMethod cur_method = platform_input_get_last_method();
            PlatformGamepadType cur_pad = platform_input_get_gamepad_type();
            if (cur_method != last_method || cur_pad != last_pad) {
                last_method = cur_method;
                last_pad = cur_pad;
                g_overlay_redraw_fn();
                refresh_overlay_particles_from_buffer();
            }
        }
        if (particle_settled_count >= 968) {
            if (!done) {
                stop_mixer_channel(5);
                done = 1;
            }
            if (mode == 0)
                poll_joystick_keys();
            if (mode == 0) {
                for (i = 0; i < 256; ++i)
                    pressed += keyboard_state[i];
                if (platform_input_consume_button(PLATFORM_BTN_A) ||
                    platform_input_consume_button(PLATFORM_BTN_START)) {
                    pressed = 1;
                    if (race_quit_state == -1)
                        race_quit_state = 1;
                }
                if (platform_input_consume_button(PLATFORM_BTN_B)) {
                    if (race_quit_state == -1)
                        pressed = 1;
                }
            }
            if (mode == 1 && consume_network_marker(99))
                pressed = mode;
            if (mode == 1 && consume_network_marker(98)) {
                pressed = mode;
                race_quit_state = mode;
            }
            if (mode == 0 && race_quit_state == -1 && keyboard_state[KEY_Y] == 1)
                race_quit_state = 1;
        }
        j = (race_quit_state != 1) + 98;
        if (mode == 0 && pressed)
            repeat_network_byte(j);
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        blit_overlay_to_vga(particle_frame_buffer, 64, 136);
        platform_video_present();
        copy_dwords(particle_frame_buffer + 0x5000, particle_background + 0x5000, 0x2a80);
        particle_step_count = race_frame_ticks;
        if (particle_step_count < 1)
            particle_step_count = 1;
        step_picture_particles_fast(done);
    } while (!pressed);
    for (i = 0; i < 256; ++i)
        keyboard_state[i] = 0;
    stop_mixer_channel(5);
    { int d25 = 25; for (i = 0; i < 102; ++i) heights[i] = -(i / d25); }
    for (i = 102; i < 204; ++i)
        heights[i] = heights[204 - i];
    {
        int z = 0;
        int g = 0x3333;
        particle_source_y = z;
        count = z;
        particle_gravity = g;
        particle_source_x = z;
    }
    for (i = 0; i < 969; ++i) {
        if (sprite_particles[i].phase != 100)
            ++count;
        { int sx = particle_source_x; sprite_particles[i].y_velocity = (heights[sx] + rand() % 3) << 16; }
        sprite_particles[i].x_velocity = (rand() % 4 - 2) << 16;
        copy_particle_rows(&sprite_particles[i].pixels[0][0],
                           message_overlay_buffer + particle_source_y * 204 + particle_source_x, 4, 204);
        particle_source_y += 4;
        if (particle_source_y == 76) {
            particle_source_y = 0;
            particle_source_x += 4;
        }
    }
    play_sound_effect(5, 21, 0, MIXER_FULL_VOLUME, 0x28000, MIXER_PAN_CENTER);
    particle_step_count = 2;
    for (;;) {
        race_frame_ticks = 0;
        pending_race_ticks = race_frame_ticks;
        wait_for_tick();
        blit_overlay_to_vga(particle_frame_buffer, 0, 200);
        platform_video_present();
        copy_dwords(particle_frame_buffer, particle_background, 16000);
        if (update_sprite_particles() >= count)
            break;
        particle_step_count = (race_frame_ticks < 1 ? 1 : race_frame_ticks) * 2;
    }
    stop_mixer_channel(5);
    blit_overlay_to_vga(particle_background, 0, 200);
    release_overlay_background();
    free_memory(particle_frame_buffer);
    free_memory(particle_background);
    race_frame_ticks = 0;
    pending_race_ticks = race_frame_ticks;
    race_total_ticks = 0;
    race_total_ticks = next_network_send_tick;
    last_overlay_tick = race_total_ticks;
    g_overlay_redraw_fn = NULL;
    race_frame_ticks = 0;
    clear_race_network_buffers();
    race_network_sync_active = 1;
}
