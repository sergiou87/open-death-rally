#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "splitscreen.h"
#include "assets.h"
#include "blit.h"
#include "controls.h"
#include "drally.h"
#include "glyphs.h"
#include "network.h"
#include "palette.h"
#include "profile.h"
#include "race.h"
#include "raceblit.h"
#include "racerun.h"
#include "soundcfg.h"
#include "platform/platform.h"

#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
#define SPLIT_SCREEN_ALLOW_KEYBOARD 0
#else
#define SPLIT_SCREEN_ALLOW_KEYBOARD 1
#endif

int split_screen_active = 0;
int split_screen_player_count = 2;
int split_screen_input_devices[SPLIT_SCREEN_MAX_PLAYERS] = {
#if SPLIT_SCREEN_ALLOW_KEYBOARD
    SPLIT_INPUT_KEYBOARD,
#else
    0,
#endif
    SPLIT_INPUT_BOT_MED,
    SPLIT_INPUT_BOT_MED,
    SPLIT_INPUT_BOT_HARD
};
int split_screen_rendering_viewport = -1;
int split_screen_shop_turn_done = 0;
int split_screen_match_aborted = 0;

struct SplitCameraState {
    int lead_x;
    int lead_y;
    int target_lead_x;
    int target_lead_y;
    int prev_target_lead_x;
    int prev_target_lead_y;
    int lead_steps;
};

static struct SplitCameraState g_cameras[SPLIT_SCREEN_MAX_PLAYERS];
static int g_split_shop_action_state[SPLIT_SCREEN_MAX_PLAYERS][5];

struct SplitPlayerRaceStats {
    int finish_position;
    int cash_award;
    int bonus_award;
    int race_clock_ticks;
    int current_lap_ticks;
    int best_lap_ticks;
};

static struct SplitPlayerRaceStats g_split_race_stats[SPLIT_SCREEN_MAX_PLAYERS];

extern int current_racer;
extern int starting_money;
extern int selected_track_count;
extern int network_track_index;
extern unsigned char selected_tracks[];
extern int multiplayer_results_pending;
extern int multiplayer_menu_idle;
extern int game_menu_ready;
extern char track_names[18][15];
extern unsigned char race_network_order[4];
extern volatile int race_input_suspended;

void initialize_multiplayer_menu(void);
void choose_multiplayer_tracks(void);
void enter_shop(void);
void run_race_sequence(int player_count);

static int find_original_player_slot(int profile_or_racer)
{
    int i;
    for (i = 0; i < split_screen_player_count; ++i) {
        if (race_network_order[i] == (unsigned char)profile_or_racer)
            return i;
    }
    return profile_or_racer;
}

int split_screen_is_bot(int device_id)
{
    return device_id == SPLIT_INPUT_BOT_EASY ||
           device_id == SPLIT_INPUT_BOT_MED ||
           device_id == SPLIT_INPUT_BOT_HARD;
}

int split_screen_is_removed(int device_id)
{
    return device_id == SPLIT_INPUT_REMOVED;
}

int split_screen_is_valid_input(int device_id)
{
    if (split_screen_is_bot(device_id))
        return 1;
#if SPLIT_SCREEN_ALLOW_KEYBOARD
    if (device_id == SPLIT_INPUT_KEYBOARD)
        return 1;
#endif
    if (device_id >= 0 && device_id < PLATFORM_MAX_GAMEPADS)
        return platform_input_gamepad_is_connected(device_id);
    return 0;
}

int split_screen_bot_difficulty(int device_id)
{
    if (device_id == SPLIT_INPUT_BOT_EASY) return 0;
    if (device_id == SPLIT_INPUT_BOT_MED)  return 1;
    if (device_id == SPLIT_INPUT_BOT_HARD) return 2;
    return 3; /* human */
}

int split_screen_human_count(void)
{
    int i, count = 0;
    for (i = 0; i < split_screen_player_count; ++i) {
        int dev = split_screen_input_devices[i];
        if (!split_screen_is_bot(dev) && !split_screen_is_removed(dev))
            ++count;
    }
    return count;
}

int split_screen_viewport_count(void)
{
    int h = split_screen_human_count();
    return (h > 0) ? h : 1;
}

int split_screen_human_slot_for_viewport(int vp)
{
    int i, seen = 0;
    for (i = 0; i < split_screen_player_count; ++i) {
        int dev = split_screen_input_devices[i];
        if (!split_screen_is_bot(dev) && !split_screen_is_removed(dev)) {
            if (seen == vp)
                return i;
            ++seen;
        }
    }
    return 0;
}

int split_screen_racer_for_slot(int slot)
{
    if (slot >= 0 && slot < split_screen_player_count &&
        race_network_order[slot] < (unsigned char)split_screen_player_count)
        return race_network_order[slot];
    return slot;
}

int split_screen_racer_for_viewport(int vp)
{
    return split_screen_racer_for_slot(split_screen_human_slot_for_viewport(vp));
}

int split_screen_is_human(int racer)
{
    int orig, dev;
    if (!split_screen_active || racer < 0 || racer >= split_screen_player_count)
        return 0;
    orig = find_original_player_slot(racer);
    if (orig < 0 || orig >= split_screen_player_count)
        return 0;
    dev = split_screen_input_devices[orig];
    return !split_screen_is_bot(dev) && !split_screen_is_removed(dev);
}

int split_screen_is_racer_removed(int racer)
{
    int orig;
    if (!split_screen_active || racer < 0 || racer >= split_screen_player_count)
        return 0;
    orig = find_original_player_slot(racer);
    if (orig < 0 || orig >= split_screen_player_count)
        return 0;
    return split_screen_is_removed(split_screen_input_devices[orig]);
}

int split_screen_racer_difficulty(int racer)
{
    int orig;
    if (racer < 0 || racer >= split_screen_player_count)
        return 1;
    orig = find_original_player_slot(racer);
    if (orig < 0 || orig >= split_screen_player_count)
        return 1;
    return split_screen_bot_difficulty(split_screen_input_devices[orig]);
}

int split_screen_fb_width(void)
{
    return 640;
}

int split_screen_fb_height(void)
{
    return 400;
}

void split_screen_get_viewport_dims(int *w, int *h, int *hud_w)
{
    int vp_count = split_screen_viewport_count();
    if (vp_count <= 1) {
        *w = 256;
        *h = 200;
        *hud_w = 64;
    } else if (vp_count == 2) {
        *w = 320;
        *h = (split_screen_player_count > 2) ? 340 : 364;
        *hud_w = 0;
    } else {
        *w = 320;
        *h = 200;
        *hud_w = 0;
    }
}

void split_screen_enter_video_mode(void)
{
    if (!split_screen_active)
        return;
    platform_video_set_mode(split_screen_fb_width(), split_screen_fb_height());
}

void split_screen_enter_overlay_mode(void)
{
    if (!split_screen_active)
        return;
    platform_video_set_mode(320, 200);
}

void split_screen_leave_overlay_mode(void)
{
    if (!split_screen_active)
        return;
    platform_video_set_mode(split_screen_fb_width(), split_screen_fb_height());
}

void split_screen_auto_assign_inputs(void)
{
    int connected_pads[PLATFORM_MAX_GAMEPADS];
    int pad_count = 0;
    int next_pad = 0;
#if SPLIT_SCREEN_ALLOW_KEYBOARD
    int kb_used = 0;
#endif
    int i;

    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (platform_input_gamepad_is_connected(i))
            connected_pads[pad_count++] = i;
    }

    for (i = 0; i < SPLIT_SCREEN_MAX_PLAYERS; ++i) {
        if (next_pad < pad_count) {
            split_screen_input_devices[i] = connected_pads[next_pad++];
#if SPLIT_SCREEN_ALLOW_KEYBOARD
        } else if (!kb_used) {
            split_screen_input_devices[i] = SPLIT_INPUT_KEYBOARD;
            kb_used = 1;
#endif
        } else {
            split_screen_input_devices[i] = SPLIT_INPUT_BOT_MED;
        }
    }
}

const char *split_screen_input_label(int device_id)
{
    static char buf[32];

    if (device_id == SPLIT_INPUT_KEYBOARD)
        return "Keyboard";
    if (device_id == SPLIT_INPUT_BOT_EASY)
        return "Bot (Easy)";
    if (device_id == SPLIT_INPUT_BOT_MED)
        return "Bot (Medium)";
    if (device_id == SPLIT_INPUT_BOT_HARD)
        return "Bot (Hard)";
    if (device_id == SPLIT_INPUT_REMOVED)
        return "Removed";
    if (device_id >= 0 && device_id < PLATFORM_MAX_GAMEPADS) {
        snprintf(buf, sizeof(buf), "Gamepad %d", device_id + 1);
        return buf;
    }
    return "None";
}

int split_screen_cycle_input(int device_id, int delta)
{
    int order[9];
    int count = 0;
    int idx = -1;
    int i;

#if SPLIT_SCREEN_ALLOW_KEYBOARD
    order[count++] = SPLIT_INPUT_KEYBOARD;
#endif
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (platform_input_gamepad_is_connected(i))
            order[count++] = i;
    }
    order[count++] = SPLIT_INPUT_BOT_EASY;
    order[count++] = SPLIT_INPUT_BOT_MED;
    order[count++] = SPLIT_INPUT_BOT_HARD;

    for (i = 0; i < count; ++i) {
        if (order[i] == device_id) {
            idx = i;
            break;
        }
    }
    if (idx < 0)
        return (delta >= 0) ? order[0] : order[count - 1];
    idx = (idx + delta + count) % count;
    return order[idx];
}

static unsigned char read_keyboard_p1_controls(void)
{
    unsigned char controls = 0;

    if (keyboard_accelerate == KEY_UP && keyboard_state[KEY_KP_UP])
        controls |= 1;
    if (keyboard_brake == KEY_DOWN && keyboard_state[KEY_KP_DOWN])
        controls |= 2;
    if (keyboard_left == KEY_LEFT && keyboard_state[KEY_KP_LEFT])
        controls |= 4;
    if (keyboard_right == KEY_RIGHT && keyboard_state[KEY_KP_RIGHT])
        controls |= 8;
    if (keyboard_state[KEY_UP] || keyboard_state[KEY_KP_UP] ||
        keyboard_state[keyboard_accelerate])
        controls |= 1;
    if (keyboard_state[KEY_DOWN] || keyboard_state[KEY_KP_DOWN] ||
        keyboard_state[keyboard_brake])
        controls |= 2;
    if (keyboard_state[keyboard_left])
        controls |= 4;
    if (keyboard_state[keyboard_right])
        controls |= 8;
    if (keyboard_state[keyboard_turbo])
        controls |= 0x10;
    if (keyboard_state[keyboard_gun])
        controls |= 0x20;
    if (keyboard_state[keyboard_mine]) {
        controls |= 0x40;
        keyboard_state[keyboard_mine] = 0;
    }
    if ((controls & 2) && (controls & 0x40))
        controls &= 0xfd;
    if (keyboard_state[keyboard_horn])
        controls |= 0x42;
    return controls;
}

unsigned char split_screen_read_player_controls(int player_index)
{
    unsigned char controls = 0;
    int orig, dev;

    if (player_index < 0 || player_index >= SPLIT_SCREEN_MAX_PLAYERS)
        return 0;

    orig = find_original_player_slot(player_index);
    dev = split_screen_input_devices[orig];
    if (dev == SPLIT_INPUT_KEYBOARD) {
        controls = read_keyboard_p1_controls();
    } else if (dev >= 0 && dev < PLATFORM_MAX_GAMEPADS) {
        controls = (unsigned char)platform_input_read_gamepad_controls(dev);
    }

    if (controls & 0x10)
        controls |= 1;
    return controls;
}

void split_screen_reset_cameras(void)
{
    memset(g_cameras, 0, sizeof(g_cameras));
}

void split_screen_load_camera(int player_index)
{
    if (player_index < 0 || player_index >= SPLIT_SCREEN_MAX_PLAYERS)
        return;
    camera_lead_x = g_cameras[player_index].lead_x;
    camera_lead_y = g_cameras[player_index].lead_y;
    camera_target_lead_x = g_cameras[player_index].target_lead_x;
    camera_target_lead_y = g_cameras[player_index].target_lead_y;
    prev_camera_target_lead_x = g_cameras[player_index].prev_target_lead_x;
    prev_camera_target_lead_y = g_cameras[player_index].prev_target_lead_y;
    camera_lead_steps = g_cameras[player_index].lead_steps;
}

void split_screen_save_camera(int player_index)
{
    if (player_index < 0 || player_index >= SPLIT_SCREEN_MAX_PLAYERS)
        return;
    g_cameras[player_index].lead_x = camera_lead_x;
    g_cameras[player_index].lead_y = camera_lead_y;
    g_cameras[player_index].target_lead_x = camera_target_lead_x;
    g_cameras[player_index].target_lead_y = camera_target_lead_y;
    g_cameras[player_index].prev_target_lead_x = prev_camera_target_lead_x;
    g_cameras[player_index].prev_target_lead_y = prev_camera_target_lead_y;
    g_cameras[player_index].lead_steps = camera_lead_steps;
}

/* --- 640x400 Split-Screen Palette, Minimap & HUD Rendering --- */

#define MINIMAP_MAX_W 292
#define MINIMAP_MAX_H 96

struct SplitHudColors {
    unsigned char bg_dark;
    unsigned char bg_card;
    unsigned char divider;
    unsigned char border;
    unsigned char bar_bg;
    unsigned char white;
    unsigned char gold;
    unsigned char hp_green;
    unsigned char hp_yellow;
    unsigned char hp_red;
    unsigned char player[SPLIT_SCREEN_MAX_PLAYERS];
};

static struct SplitHudColors g_hud_cols;
static unsigned char g_minimap_buf[MINIMAP_MAX_W * MINIMAP_MAX_H];
static int g_minimap_w = 0;
static int g_minimap_h = 0;

static unsigned char find_nearest_race_pal(int r8, int g8, int b8)
{
    int best = 0;
    int best_dist = 0x7fffffff;
    int i;

    for (i = 0; i < 256; ++i) {
        int pr = ((int)track_palette[i * 3 + 0] << 2) | ((int)track_palette[i * 3 + 0] >> 4);
        int pg = ((int)track_palette[i * 3 + 1] << 2) | ((int)track_palette[i * 3 + 1] >> 4);
        int pb = ((int)track_palette[i * 3 + 2] << 2) | ((int)track_palette[i * 3 + 2] >> 4);
        int dr = pr - r8;
        int dg = pg - g8;
        int db = pb - b8;
        int dist = dr * dr + dg * dg + db * db;
        if (dist < best_dist) {
            best_dist = dist;
            best = i;
        }
    }
    return (unsigned char)best;
}

void split_screen_prepare_race(void)
{
    int r, y, x;

    memset(g_split_race_stats, 0, sizeof(g_split_race_stats));

    g_hud_cols.bg_dark   = find_nearest_race_pal(16, 18, 24);
    g_hud_cols.bg_card   = find_nearest_race_pal(26, 30, 38);
    g_hud_cols.divider   = find_nearest_race_pal(6, 8, 10);
    g_hud_cols.border    = find_nearest_race_pal(76, 84, 98);
    g_hud_cols.bar_bg    = find_nearest_race_pal(44, 48, 58);
    g_hud_cols.white     = find_nearest_race_pal(240, 240, 245);
    g_hud_cols.gold      = find_nearest_race_pal(245, 200, 65);
    g_hud_cols.hp_green  = find_nearest_race_pal(55, 210, 80);
    g_hud_cols.hp_yellow = find_nearest_race_pal(235, 195, 45);
    g_hud_cols.hp_red    = find_nearest_race_pal(225, 55, 55);

    for (r = 0; r < SPLIT_SCREEN_MAX_PLAYERS; ++r) {
        /* Car color ramp in race palette is [15 + r*10 .. 24 + r*10], bright end at 23 + r*10 */
        g_hud_cols.player[r] = (unsigned char)(23 + r * 10);
    }

    /* Pre-downsample track_image into aspect-preserving minimap buffer */
    g_minimap_w = 0;
    g_minimap_h = 0;
    if (track_image && mask_width > 0 && mask_height > 0) {
        float sx = (float)MINIMAP_MAX_W / (float)mask_width;
        float sy = (float)MINIMAP_MAX_H / (float)mask_height;
        float sc = (sx < sy) ? sx : sy;
        g_minimap_w = (int)((float)mask_width * sc + 0.5f);
        g_minimap_h = (int)((float)mask_height * sc + 0.5f);
        if (g_minimap_w < 1) g_minimap_w = 1;
        if (g_minimap_h < 1) g_minimap_h = 1;
        if (g_minimap_w > MINIMAP_MAX_W) g_minimap_w = MINIMAP_MAX_W;
        if (g_minimap_h > MINIMAP_MAX_H) g_minimap_h = MINIMAP_MAX_H;

        for (y = 0; y < g_minimap_h; ++y) {
            int src_y = (y * mask_height) / g_minimap_h;
            const unsigned char *src_row = track_image + src_y * mask_width;
            unsigned char *dst_row = g_minimap_buf + y * g_minimap_w;
            for (x = 0; x < g_minimap_w; ++x) {
                int src_x = (x * mask_width) / g_minimap_w;
                dst_row[x] = src_row[src_x];
            }
        }
    }
}

static void fb_fill_rect(int x, int y, int w, int h, unsigned char color)
{
    int r;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > 640) w = 640 - x;
    if (y + h > 400) h = 400 - y;
    if (w <= 0 || h <= 0) return;
    for (r = 0; r < h; ++r)
        memset(VGA_FRAMEBUFFER + (y + r) * 640 + x, color, (size_t)w);
}

static void fb_draw_border(int x, int y, int w, int h, unsigned char color)
{
    fb_fill_rect(x, y, w, 1, color);
    fb_fill_rect(x, y + h - 1, w, 1, color);
    fb_fill_rect(x, y, 1, h, color);
    fb_fill_rect(x + w - 1, y, 1, h, color);
}

static void fb_draw_small_text(int x, int y, const char *text, unsigned char tint, int use_tint)
{
    int cx = x;
    const unsigned char *p = (const unsigned char *)text;

    while (*p) {
        int ch = *p++;
        if (ch >= 32 && ch < 128) {
            const unsigned char *glyph = &small_font_graphics[36 * (ch - 32)];
            int dy, dx;
            for (dy = 0; dy < 6; ++dy) {
                int py = y + dy;
                if (py < 0 || py >= 400) continue;
                for (dx = 0; dx < 6; ++dx) {
                    int px = cx + dx;
                    unsigned char v = glyph[dy * 6 + dx];
                    if (v != 0 && px >= 0 && px < 640) {
                        if (use_tint) {
                            /* Preserve dark outline/shadow pixels; tint bright foreground pixels */
                            int br = track_palette[v * 3 + 0];
                            int bg = track_palette[v * 3 + 1];
                            int bb = track_palette[v * 3 + 2];
                            int mx = br > bg ? (br > bb ? br : bb) : (bg > bb ? bg : bb);
                            VGA_FRAMEBUFFER[py * 640 + px] = (mx > 22) ? tint : v;
                        } else {
                            VGA_FRAMEBUFFER[py * 640 + px] = v;
                        }
                    }
                }
            }
        }
        cx += 6;
    }
}

static void fb_draw_other_pos(int x, int y, int pos)
{
    const unsigned char *src;
    int dy, dx;

    if (pos < 1) pos = 1;
    if (pos > 4) pos = 4;
    src = other_number_graphics + ((pos - 1) * 7) * 576;
    for (dy = 0; dy < 24; ++dy) {
        int py = y + dy;
        if (py < 0 || py >= 400) continue;
        for (dx = 0; dx < 24; ++dx) {
            int px = x + dx;
            unsigned char v = src[dy * 24 + dx];
            if (v != 0 && px >= 0 && px < 640)
                VGA_FRAMEBUFFER[py * 640 + px] = v;
        }
    }
}

static void fb_draw_smallbar(int dst_x, int dst_y, int racer)
{
    int saved_racer = current_racer;
    int row, col;

    current_racer = racer;
    for (row = 0; row < 32; ++row)
        memset(race_frame_buffer + row * 512 + 96, 0, 64);
    draw_race_hud_status();
    current_racer = saved_racer;

    fb_fill_rect(dst_x, dst_y, 64, 32, g_hud_cols.divider);
    for (row = 0; row < 32; ++row) {
        int py = dst_y + row;
        const unsigned char *src = race_frame_buffer + row * 512 + 96;
        if (py < 0 || py >= 400) continue;
        for (col = 0; col < 64; ++col) {
            int px = dst_x + col;
            if (src[col] != 0 && px >= 0 && px < 640)
                VGA_FRAMEBUFFER[py * 640 + px] = src[col];
        }
    }
}

static unsigned char hp_color_for_pct(int pct)
{
    if (pct > 55) return g_hud_cols.hp_green;
    if (pct > 25) return g_hud_cols.hp_yellow;
    return g_hud_cols.hp_red;
}

static int racer_hp_pct(int racer)
{
    int pct = (race_cars[racer].damage * 100) / 0x19000;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    return pct;
}

static void draw_2p_top_hud(int dst_x, int orig, int racer)
{
    char buf[32];
    int pos = network_race_cars[racer].race_position;
    int lap = network_race_cars[racer].lap;
    float ratio;
    int bar_w = 110;
    int fill_w;
    unsigned char pcol = g_hud_cols.player[racer & 3];

    if (lap < 1) lap = 1;
    if (lap > race_lap_count) lap = race_lap_count;

    fb_fill_rect(dst_x, 0, 320, 36, g_hud_cols.bg_dark);
    fb_fill_rect(dst_x, 35, 320, 1, g_hud_cols.border);

    /* Left: native 64x32 SMALLBAR with player-color frame */
    fb_draw_smallbar(dst_x + 4, 2, racer);
    fb_draw_border(dst_x + 3, 1, 66, 34, pcol);

    /* Middle: Name, Lap, Speed bar */
    snprintf(buf, sizeof(buf), "P%d %.10s", orig + 1, race_cars[racer].name);
    fb_draw_small_text(dst_x + 76, 5, buf, pcol, 1);

    snprintf(buf, sizeof(buf), "LAP %d/%d", lap, race_lap_count);
    fb_draw_small_text(dst_x + 76, 15, buf, g_hud_cols.white, 0);

    fb_draw_small_text(dst_x + 76, 25, "SPD", g_hud_cols.white, 0);
    fb_fill_rect(dst_x + 100, 25, bar_w, 6, g_hud_cols.bar_bg);
    ratio = (race_cars[racer].max_speed > 0.01f)
        ? (network_race_cars[racer].speed / race_cars[racer].max_speed)
        : 0.0f;
    if (ratio < 0.0f) ratio = -ratio;
    if (ratio > 1.0f) ratio = 1.0f;
    fill_w = (int)(ratio * (float)bar_w + 0.5f);
    if (fill_w > 0) {
        int green_end = (bar_w * 60) / 100;
        int yellow_end = (bar_w * 85) / 100;
        int g_w = fill_w < green_end ? fill_w : green_end;
        fb_fill_rect(dst_x + 100, 25, g_w, 6, g_hud_cols.hp_green);
        if (fill_w > green_end) {
            int y_w = (fill_w < yellow_end ? fill_w : yellow_end) - green_end;
            fb_fill_rect(dst_x + 100 + green_end, 25, y_w, 6, g_hud_cols.hp_yellow);
        }
        if (fill_w > yellow_end) {
            int r_w = fill_w - yellow_end;
            fb_fill_rect(dst_x + 100 + yellow_end, 25, r_w, 6, g_hud_cols.hp_red);
        }
    }

    /* Right: native 24x24 metallic position numeral */
    fb_fill_rect(dst_x + 286, 5, 26, 26, g_hud_cols.bg_card);
    fb_draw_border(dst_x + 286, 5, 26, 26, g_hud_cols.border);
    fb_draw_other_pos(dst_x + 287, 6, pos);
}

static void draw_quadrant_corner_hud(int dst_x, int dst_y, int orig, int racer)
{
    char buf[32];
    int pos = network_race_cars[racer].race_position;
    int lap = network_race_cars[racer].lap;
    unsigned char pcol = g_hud_cols.player[racer & 3];
    int pill_x = dst_x + 214;
    int pill_y = dst_y + 2;

    if (lap < 1) lap = 1;
    if (lap > race_lap_count) lap = race_lap_count;

    /* Top-left: native 64x32 SMALLBAR with player-colored border */
    fb_draw_smallbar(dst_x + 3, dst_y + 3, racer);
    fb_draw_border(dst_x + 2, dst_y + 2, 66, 34, pcol);

    /* Top-right: compact Name + Lap + native metallic Position pill */
    fb_fill_rect(pill_x, pill_y, 104, 28, g_hud_cols.bg_dark);
    fb_draw_border(pill_x, pill_y, 104, 28, g_hud_cols.border);
    fb_fill_rect(pill_x + 1, pill_y + 1, 2, 26, pcol);

    snprintf(buf, sizeof(buf), "P%d %.9s", orig + 1, race_cars[racer].name);
    buf[12] = '\0';
    fb_draw_small_text(pill_x + 6, pill_y + 5, buf, pcol, 1);

    snprintf(buf, sizeof(buf), "LAP %d/%d", lap, race_lap_count);
    fb_draw_small_text(pill_x + 6, pill_y + 16, buf, g_hud_cols.white, 0);

    fb_draw_other_pos(pill_x + 78, pill_y + 2, pos);
}

static int g_split_warp_phase[SPLIT_SCREEN_MAX_PLAYERS];

static void blit_warped_viewport_2x(int orig)
{
    int phase;
    int step_y, step_x, position, base, y, x, angle, u, index, offset_y, dx, sx, sy;

    if (!warp_sin_table || orig < 0 || orig >= SPLIT_SCREEN_MAX_PLAYERS)
        return;

    phase = g_split_warp_phase[orig] + 3;
    if (phase >= 360)
        phase -= 360;
    g_split_warp_phase[orig] = phase;

    step_y = warp_sin_table[phase * 2] * 2 + 4000;
    step_x = warp_sin_table[phase + 125] * 2 + 4000;
    position = phase;
    base = position * 2;

    if (hud_panel_width > 0) {
        for (y = 0; y < 200; ++y) {
            const unsigned char *src = race_frame_buffer + y * 512 + 96;
            unsigned char *dst0 = VGA_FRAMEBUFFER + (y * 2) * 640;
            unsigned char *dst1 = dst0 + 640;
            for (x = 0; x < hud_panel_width; ++x) {
                unsigned char px = src[x];
                dst0[x * 2]     = px;
                dst0[x * 2 + 1] = px;
                dst1[x * 2]     = px;
                dst1[x * 2 + 1] = px;
            }
        }
    }

    for (y = 0; y < 200; y += 2) {
        position += step_y;
        if (position >= 0x5a000)
            position -= 0x5a000;
        ++base;
        angle = phase + 75;
        u = warp_sin_table[base] << 8;
        for (x = hud_panel_width; x < 320; x += 2) {
            unsigned char p00 = 0, p01 = 0, p10 = 0, p11 = 0;
            unsigned char *d0 = VGA_FRAMEBUFFER + (y * 2) * 640 + x * 2;
            unsigned char *d1 = d0 + 640;
            unsigned char *d2 = d1 + 640;
            unsigned char *d3 = d2 + 640;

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
            sy = y + offset_y;
            if (sx >= hud_panel_width && sx < 319 && sy >= 0 && sy < 199) {
                const unsigned char *src = race_frame_buffer + 0x60 + sy * 512 + sx;
                p00 = src[0];
                p01 = src[1];
                p10 = src[512];
                p11 = src[513];
            }
            d0[0] = p00; d0[1] = p00; d0[2] = p01; d0[3] = p01;
            d1[0] = p00; d1[1] = p00; d1[2] = p01; d1[3] = p01;
            d2[0] = p10; d2[1] = p10; d2[2] = p11; d2[3] = p11;
            d3[0] = p10; d3[1] = p10; d3[2] = p11; d3[3] = p11;
        }
    }
}

static void blit_warped_viewport_1x(int orig, int dst_x, int dst_y, int vp_h)
{
    int phase;
    int step_y, step_x, position, base, y, x, angle, u, index, offset_y, dx, sx, sy;

    if (!warp_sin_table || orig < 0 || orig >= SPLIT_SCREEN_MAX_PLAYERS)
        return;

    phase = g_split_warp_phase[orig] + 3;
    if (phase >= 360)
        phase -= 360;
    g_split_warp_phase[orig] = phase;

    step_y = warp_sin_table[phase * 2] * 2 + 4000;
    step_x = warp_sin_table[phase + 125] * 2 + 4000;
    position = phase;
    base = position * 2;

    for (y = 0; y < vp_h; y += 2) {
        position += step_y;
        if (position >= 0x5a000)
            position -= 0x5a000;
        ++base;
        angle = phase + 75;
        u = warp_sin_table[base] << 8;
        for (x = 0; x < 320; x += 2) {
            unsigned char *d0 = VGA_FRAMEBUFFER + (dst_y + y) * 640 + dst_x + x;
            unsigned char *d1 = d0 + 640;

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
            sy = y + offset_y;
            if (sx >= 0 && sx < 319 && sy >= 0 && sy < vp_h - 1) {
                const unsigned char *src = race_frame_buffer + 0x60 + sy * 512 + sx;
                d0[0] = src[0];
                d0[1] = src[1];
                d1[0] = src[512];
                d1[1] = src[513];
            } else {
                d0[0] = 0;
                d0[1] = 0;
                d1[0] = 0;
                d1[1] = 0;
            }
        }
    }
}

void split_screen_blit_viewport(int vp_index)
{
    int vp_count = split_screen_viewport_count();
    int orig = split_screen_human_slot_for_viewport(vp_index);
    int racer = split_screen_racer_for_slot(orig);
    int warped = (racer >= 0 && racer < 4 && network_race_cars[racer].drug_ticks > 0 && warp_sin_table != NULL);
    int row, col;

    if (vp_count <= 1) {
        if (warped) {
            blit_warped_viewport_2x(orig);
            return;
        }
        /* 1 human + bots: 2x nearest-neighbor blit of classic 320x200 into 640x400 */
        for (row = 0; row < 200; ++row) {
            const unsigned char *src = race_frame_buffer + row * 512 + 96;
            unsigned char *dst0 = VGA_FRAMEBUFFER + (row * 2) * 640;
            unsigned char *dst1 = dst0 + 640;
            for (col = 0; col < 320; ++col) {
                unsigned char px = src[col];
                dst0[col * 2]     = px;
                dst0[col * 2 + 1] = px;
                dst1[col * 2]     = px;
                dst1[col * 2 + 1] = px;
            }
        }
        return;
    }

    if (vp_count == 2) {
        int vp_h = (split_screen_player_count > 2) ? 340 : 364;
        int dst_x = vp_index * 320;
        int dst_y = 36;

        if (warped) {
            blit_warped_viewport_1x(orig, dst_x, dst_y, vp_h);
        } else {
            for (row = 0; row < vp_h; ++row) {
                memcpy(VGA_FRAMEBUFFER + (dst_y + row) * 640 + dst_x,
                       race_frame_buffer + row * 512 + 96, 320);
            }
        }
        draw_2p_top_hud(dst_x, orig, racer);
        return;
    }

    /* 3 or 4 human viewports: 2x2 grid (320x200 each) + Option A compact corner HUD */
    {
        int dst_x = (vp_index % 2) * 320;
        int dst_y = (vp_index / 2) * 200;

        if (warped) {
            blit_warped_viewport_1x(orig, dst_x, dst_y, 200);
        } else {
            for (row = 0; row < 200; ++row) {
                memcpy(VGA_FRAMEBUFFER + (dst_y + row) * 640 + dst_x,
                       race_frame_buffer + row * 512 + 96, 320);
            }
        }
        draw_quadrant_corner_hud(dst_x, dst_y, orig, racer);
    }
}

void split_screen_blit_sidebar(void)
{
    /* Legacy no-op: 1P mode blits full 320x200 (incl. sidebar) 2x in split_screen_blit_viewport. */
}

static void get_sorted_racers(int order[SPLIT_SCREEN_MAX_PLAYERS], int *out_count)
{
    int count = 0;
    int pos, p;

    for (pos = 1; pos <= split_screen_player_count; ++pos) {
        for (p = 0; p < split_screen_player_count; ++p) {
            if (network_race_cars[p].race_position == pos) {
                order[count++] = p;
                break;
            }
        }
    }
    /* Fallback: add any racers not yet in order */
    for (p = 0; p < split_screen_player_count; ++p) {
        int found = 0, i;
        for (i = 0; i < count; ++i) {
            if (order[i] == p) { found = 1; break; }
        }
        if (!found)
            order[count++] = p;
    }
    *out_count = count;
}

void split_screen_draw_extra_panels(void)
{
    int vp_count = split_screen_viewport_count();
    int order[SPLIT_SCREEN_MAX_PLAYERS];
    int count = 0;
    int i, row;

    if (vp_count <= 1)
        return;

    get_sorted_racers(order, &count);

    /* 2P + 1-2 Bots: shared 24px bottom standings strip (y = 376..399) */
    if (vp_count == 2 && split_screen_player_count > 2) {
        int strip_y = 376;
        int col_w = (count > 0) ? (640 / count) : 160;

        fb_fill_rect(0, strip_y, 640, 24, g_hud_cols.bg_dark);
        fb_fill_rect(0, strip_y, 640, 1, g_hud_cols.border);

        for (i = 0; i < count; ++i) {
            int r = order[i];
            int cx = i * col_w;
            int lap = network_race_cars[r].lap;
            int hp = racer_hp_pct(r);
            int is_bot = !split_screen_is_human(r);
            int bar_w = col_w - 64;
            char line[32];

            if (lap < 1) lap = 1;
            if (lap > race_lap_count) lap = race_lap_count;
            if (bar_w < 30) bar_w = 30;

            if (i > 0)
                fb_fill_rect(cx, strip_y + 2, 1, 20, g_hud_cols.border);

            fb_fill_rect(cx + 5, strip_y + 4, 3, 16, g_hud_cols.player[r & 3]);

            if (is_bot)
                snprintf(line, sizeof(line), "%d. %.8s [B]", i + 1, race_cars[r].name);
            else
                snprintf(line, sizeof(line), "%d. %.11s", i + 1, race_cars[r].name);
            fb_draw_small_text(cx + 12, strip_y + 4, line, g_hud_cols.white, 0);

            snprintf(line, sizeof(line), "L%d/%d", lap, race_lap_count);
            fb_draw_small_text(cx + 12, strip_y + 13, line, g_hud_cols.white, 0);

            fb_fill_rect(cx + 48, strip_y + 14, bar_w, 5, g_hud_cols.bar_bg);
            if (hp > 0)
                fb_fill_rect(cx + 48, strip_y + 14, (bar_w * hp) / 100, 5, hp_color_for_pct(hp));
        }
    }

    /* 3P (with or without 1 bot): 4th quadrant = Live Track Minimap + Standings */
    if (vp_count == 3) {
        int qx = 320;
        int qy = 200;
        int map_box_x = qx + 12;
        int map_box_y = qy + 20;
        int map_box_w = 296;
        int map_box_h = 100;
        int map_x = map_box_x + (map_box_w - g_minimap_w) / 2;
        int map_y = map_box_y + (map_box_h - g_minimap_h) / 2;
        int row_y, row_h;

        fb_fill_rect(qx, qy, 320, 200, g_hud_cols.bg_dark);
        fb_draw_small_text(qx + 12, qy + 8, "TRACK MAP & LIVE STANDINGS", g_hud_cols.gold, 1);

        fb_fill_rect(map_box_x, map_box_y, map_box_w, map_box_h, g_hud_cols.divider);
        fb_draw_border(map_box_x, map_box_y, map_box_w, map_box_h, g_hud_cols.border);

        if (g_minimap_w > 0 && g_minimap_h > 0) {
            for (row = 0; row < g_minimap_h; ++row) {
                memcpy(VGA_FRAMEBUFFER + (map_y + row) * 640 + map_x,
                       g_minimap_buf + row * g_minimap_w, (size_t)g_minimap_w);
            }
            /* Draw live colored car markers on minimap */
            for (i = 0; i < split_screen_player_count; ++i) {
                int dot_x, dot_y;
                if (split_screen_is_racer_removed(i))
                    continue;
                dot_x = map_x + (int)((network_race_cars[i].x * (float)g_minimap_w) / (float)mask_width);
                dot_y = map_y + (int)((network_race_cars[i].y * (float)g_minimap_h) / (float)mask_height);
                if (dot_x < map_x + 2) dot_x = map_x + 2;
                if (dot_x > map_x + g_minimap_w - 3) dot_x = map_x + g_minimap_w - 3;
                if (dot_y < map_y + 2) dot_y = map_y + 2;
                if (dot_y > map_y + g_minimap_h - 3) dot_y = map_y + g_minimap_h - 3;
                fb_fill_rect(dot_x - 2, dot_y - 2, 5, 5, g_hud_cols.divider);
                fb_fill_rect(dot_x - 1, dot_y - 1, 3, 3, g_hud_cols.player[i & 3]);
                VGA_FRAMEBUFFER[dot_y * 640 + dot_x] = g_hud_cols.white;
            }
        }

        /* Standings rows below minimap */
        row_y = qy + 125;
        row_h = (count <= 3) ? 21 : 18;
        for (i = 0; i < count; ++i) {
            int r = order[i];
            int lap = network_race_cars[r].lap;
            int hp = racer_hp_pct(r);
            int is_bot = !split_screen_is_human(r);
            int ty = row_y + (row_h - 6) / 2;
            char line[32];

            if (lap < 1) lap = 1;
            if (lap > race_lap_count) lap = race_lap_count;

            fb_fill_rect(qx + 12, row_y, 296, row_h - 2, g_hud_cols.bg_card);
            fb_fill_rect(qx + 12, row_y, 3, row_h - 2, g_hud_cols.player[r & 3]);

            snprintf(line, sizeof(line), "%d.", i + 1);
            fb_draw_small_text(qx + 19, ty, line, g_hud_cols.white, 0);

            if (is_bot) {
                snprintf(line, sizeof(line), "%.8s [BOT]", race_cars[r].name);
                fb_draw_small_text(qx + 34, ty, line, g_hud_cols.white, 0);
            } else {
                snprintf(line, sizeof(line), "%.12s", race_cars[r].name);
                fb_draw_small_text(qx + 34, ty, line, g_hud_cols.player[r & 3], 1);
            }

            snprintf(line, sizeof(line), "LAP %d/%d", lap, race_lap_count);
            fb_draw_small_text(qx + 168, ty, line, g_hud_cols.white, 0);

            fb_fill_rect(qx + 224, ty, 52, 6, g_hud_cols.bar_bg);
            if (hp > 0)
                fb_fill_rect(qx + 224, ty, (52 * hp) / 100, 6, hp_color_for_pct(hp));

            snprintf(line, sizeof(line), "%3d", hp);
            fb_draw_small_text(qx + 282, ty, line, g_hud_cols.white, 0);

            row_y += row_h;
        }
    }

    /* Crisp 2px dark divider lines between viewports */
    if (vp_count == 2) {
        int div_h = (split_screen_player_count > 2) ? 376 : 400;
        fb_fill_rect(319, 0, 2, div_h, g_hud_cols.divider);
    } else if (vp_count >= 3) {
        fb_fill_rect(319, 0, 2, 400, g_hud_cols.divider);
        fb_fill_rect(0, 199, 640, 2, g_hud_cols.divider);
    }
}

/* --- Split-Screen Setup Menu & Match Runner --- */

static const int g_default_colors[4] = { 128, 40, 200, 88 };
static const int g_default_portraits[4] = { 0, 1, 2, 3 };

struct LocalPlayerPrefs {
    char name[12];
    int portrait;
    int car_color;
};

static struct LocalPlayerPrefs g_local_prefs[SPLIT_SCREEN_MAX_PLAYERS];
static int g_local_prefs_loaded = 0;

static void load_local_player_prefs(void)
{
    FILE *fp;
    char magic[4];
    int i;

    for (i = 0; i < SPLIT_SCREEN_MAX_PLAYERS; ++i) {
        snprintf(g_local_prefs[i].name, sizeof(g_local_prefs[i].name), "Player %d", i + 1);
        g_local_prefs[i].portrait = g_default_portraits[i];
        g_local_prefs[i].car_color = g_default_colors[i];
    }

    fp = fopen("localp.cfg", "rb");
    if (fp) {
        if (fread(magic, 1, 4, fp) == 4 && memcmp(magic, "LPRF", 4) == 0 &&
            fread(g_local_prefs, sizeof(struct LocalPlayerPrefs),
                  SPLIT_SCREEN_MAX_PLAYERS, fp) == SPLIT_SCREEN_MAX_PLAYERS) {
            for (i = 0; i < SPLIT_SCREEN_MAX_PLAYERS; ++i) {
                g_local_prefs[i].name[11] = '\0';
                if (g_local_prefs[i].name[0] == '\0')
                    snprintf(g_local_prefs[i].name, sizeof(g_local_prefs[i].name),
                             "Player %d", i + 1);
                if (g_local_prefs[i].portrait < 0 || g_local_prefs[i].portrait > 19)
                    g_local_prefs[i].portrait = g_default_portraits[i];
                if (g_local_prefs[i].car_color < 0 || g_local_prefs[i].car_color > 253)
                    g_local_prefs[i].car_color = g_default_colors[i];
            }
        }
        fclose(fp);
    }
    g_local_prefs_loaded = 1;
}

static void save_local_player_prefs(void)
{
    FILE *fp = fopen("localp.cfg", "wb");
    if (!fp)
        return;
    fwrite("LPRF", 1, 4, fp);
    fwrite(g_local_prefs, sizeof(struct LocalPlayerPrefs), SPLIT_SCREEN_MAX_PLAYERS, fp);
    fclose(fp);
}

static void init_split_screen_profiles(void)
{
    int i;

    if (!g_local_prefs_loaded)
        load_local_player_prefs();

    for (i = 0; i < split_screen_player_count; ++i) {
        int dev = split_screen_input_devices[i];
        memset(&player_profiles[i], 0, sizeof(player_profiles[i]));
        if (split_screen_is_bot(dev)) {
            snprintf(player_profiles[i].name, sizeof(player_profiles[i].name),
                     "BOT %d", i + 1);
            player_profiles[i].car_color = g_default_colors[i];
            player_profiles[i].portrait = g_default_portraits[i];
        } else {
            strncpy(player_profiles[i].name, g_local_prefs[i].name, 11);
            player_profiles[i].name[11] = '\0';
            player_profiles[i].car_color = g_local_prefs[i].car_color;
            player_profiles[i].portrait = g_local_prefs[i].portrait;
        }
        player_profiles[i].money = starting_money;
        player_profiles[i].car_model = 0;
        player_profiles[i].car_value = car_specifications[0].purchase_price;
        player_profiles[i].rank = i + 1;
        player_profiles[i].points = 0;
        player_profiles[i].damage = 0;
    }
}

static void bot_auto_shop(int prof)
{
    struct PlayerProfile *p = &player_profiles[prof];
    int model = p->car_model;

    /* Repair damage first */
    if (p->damage > 0 && p->money > 0) {
        int unit = car_specifications[model].repair_cost > 0
            ? car_specifications[model].repair_cost : 5;
        int cost = p->damage * unit;
        if (cost > p->money) {
            int healed = p->money / unit;
            p->damage -= healed;
            p->money -= healed * unit;
        } else {
            p->money -= cost;
            p->damage = 0;
        }
    }

    /* Buy next car if affordable (keep some cash for upgrades) */
    if (model < 5 && p->money >= car_specifications[model + 1].purchase_price + 1000) {
        p->money -= car_specifications[model + 1].purchase_price;
        p->car_model = model + 1;
        p->car_value = car_specifications[model + 1].purchase_price;
        p->engine_level = 0;
        p->tire_level = 0;
        p->armor_level = 0;
        p->damage = 0;
        model = p->car_model;
    }

    /* Buy affordable upgrades */
    while (p->engine_level < car_specifications[model].engine_levels) {
        int cost = car_specifications[model].engine_prices[p->engine_level];
        if (cost <= 0 || p->money < cost) break;
        p->money -= cost;
        ++p->engine_level;
    }
    while (p->tire_level < car_specifications[model].tire_levels) {
        int cost = car_specifications[model].tire_prices[p->tire_level];
        if (cost <= 0 || p->money < cost) break;
        p->money -= cost;
        ++p->tire_level;
    }
    while (p->armor_level < car_specifications[model].armor_levels) {
        int cost = car_specifications[model].armor_prices[p->armor_level];
        if (cost <= 0 || p->money < cost) break;
        p->money -= cost;
        ++p->armor_level;
    }
}

static void compact_removed_players(void)
{
    int dst = 0;
    int src;
    int new_devices[SPLIT_SCREEN_MAX_PLAYERS];
    struct PlayerProfile new_profiles[SPLIT_SCREEN_MAX_PLAYERS];
    int new_bonuses[SPLIT_SCREEN_MAX_PLAYERS][5];

    for (src = 0; src < split_screen_player_count; ++src) {
        if (split_screen_is_removed(split_screen_input_devices[src]))
            continue;
        new_devices[dst] = split_screen_input_devices[src];
        new_profiles[dst] = player_profiles[race_network_order[src]];
        memcpy(new_bonuses[dst], g_split_shop_action_state[src], sizeof(new_bonuses[dst]));
        ++dst;
    }

    if (dst == split_screen_player_count)
        return;

    for (src = 0; src < dst; ++src) {
        split_screen_input_devices[src] = new_devices[src];
        player_profiles[src] = new_profiles[src];
        memcpy(g_split_shop_action_state[src], new_bonuses[src], sizeof(new_bonuses[src]));
        race_network_order[src] = (unsigned char)src;
    }
    split_screen_player_count = dst;
    signup_player_count = dst;
    if (split_screen_human_count() <= 0 || split_screen_player_count <= 0) {
        split_screen_active = 0;
        split_screen_match_aborted = 1;
    }
}

void split_screen_tick_clocks(int delta_ticks)
{
    int r;

    if (!split_screen_active || race_elapsed_ticks <= 190 || delta_ticks <= 0)
        return;
    for (r = 0; r < race_car_count; ++r) {
        if (network_race_cars[r].finished == 0) {
            int orig = find_original_player_slot(r);
            if (orig >= 0 && orig < SPLIT_SCREEN_MAX_PLAYERS) {
                g_split_race_stats[orig].race_clock_ticks += delta_ticks;
                g_split_race_stats[orig].current_lap_ticks += delta_ticks;
            }
        }
    }
}

int split_screen_on_lap_complete(int racer)
{
    int orig = find_original_player_slot(racer);
    int lap_ticks;

    if (orig < 0 || orig >= SPLIT_SCREEN_MAX_PLAYERS)
        return 0;
    lap_ticks = g_split_race_stats[orig].current_lap_ticks;
    if (lap_ticks > 0 &&
        (g_split_race_stats[orig].best_lap_ticks == 0 ||
         lap_ticks < g_split_race_stats[orig].best_lap_ticks)) {
        g_split_race_stats[orig].best_lap_ticks = lap_ticks;
    }
    g_split_race_stats[orig].current_lap_ticks = 0;
    return lap_ticks;
}

void split_screen_record_race_awards(int racer, int finish_position, int cash_award, int bonus_award)
{
    int orig = find_original_player_slot(racer);

    if (orig < 0 || orig >= SPLIT_SCREEN_MAX_PLAYERS)
        return;
    g_split_race_stats[orig].finish_position = finish_position;
    g_split_race_stats[orig].cash_award = cash_award;
    g_split_race_stats[orig].bonus_award = bonus_award;
}

void split_screen_load_player_stats(int orig_slot)
{
    const struct SplitPlayerRaceStats *st;

    if (orig_slot < 0 || orig_slot >= SPLIT_SCREEN_MAX_PLAYERS)
        return;
    st = &g_split_race_stats[orig_slot];
    current_profile = race_network_order[orig_slot];
    race_exit_requested = st->finish_position;
    race_cash_award = st->cash_award;
    race_bonus_award = st->bonus_award;
    race_lap_minutes = st->race_clock_ticks / 70 / 60;
    race_lap_seconds = st->race_clock_ticks / 70 % 60;
    race_lap_centiseconds = (int)((st->race_clock_ticks % 70) * 1.42);
    race_best_lap_minutes = st->best_lap_ticks / 70 / 60;
    race_best_lap_seconds = st->best_lap_ticks / 70 % 60;
    race_best_lap_centiseconds = (int)((st->best_lap_ticks % 70) * 1.42);
}

void split_screen_record_race_bonuses(int player_count)
{
    int p, i;

    for (p = 0; p < player_count; ++p) {
        int orig = find_original_player_slot(p);
        int dead_count = 0;
        if (orig < 0 || orig >= SPLIT_SCREEN_MAX_PLAYERS)
            continue;
        for (i = 0; i < player_count; ++i) {
            if (i != p && race_states[i].health == 100)
                ++dead_count;
        }
        if (dead_count == player_count - 1 && race_states[p].health < 100)
            g_split_shop_action_state[orig][2] = 1;
        if (race_states[p].health < 3 && discounted_repairs == 1)
            g_split_shop_action_state[orig][1] = 1;
        if (race_states[p].finish_position == 1)
            ++g_split_shop_action_state[orig][0];
        else
            g_split_shop_action_state[orig][0] = 0;
    }
}

static PlatformMenuOwner split_input_to_menu_owner(int dev)
{
    if (dev == SPLIT_INPUT_KEYBOARD)
        return PLATFORM_MENU_OWNER_KEYBOARD;
    if (dev >= 0 && dev < PLATFORM_MAX_GAMEPADS)
        return (PlatformMenuOwner)(PLATFORM_MENU_OWNER_GAMEPAD_0 + dev);
    return PLATFORM_MENU_OWNER_ANY;
}

static int find_disconnected_human_slot(void)
{
    int i;
    for (i = 0; i < split_screen_player_count; ++i) {
        int dev = split_screen_input_devices[i];
        if (dev >= 0 && dev < PLATFORM_MAX_GAMEPADS &&
            !platform_input_gamepad_is_connected(dev))
            return i;
    }
    return -1;
}

static void draw_menu_disconnect_modal(const unsigned char *saved_bg, int disc_p, int dev, int sel)
{
    char line[64];
    const char *opt0;
    const char *opt1;
    char opt0_buf[48];

    memcpy(menu_screen_buffer, saved_bg, 640 * 480);
    draw_menu_box(110, 168, 420, 144, 1);

    draw_bitmap_text(small_font_yellow, notice_font_widths,
                     "CONTROLLER DISCONNECTED",
                     184 * 640 + 320 - measure_help_text("CONTROLLER DISCONNECTED") / 2);

    snprintf(line, sizeof(line), "Player %d (Gamepad %d) disconnected!", disc_p + 1, dev + 1);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     line, 206 * 640 + 320 - measure_help_text(line) / 2);

    snprintf(line, sizeof(line), "Reconnect controller to resume...");
    draw_bitmap_text(small_font_white, notice_font_widths,
                     line, 224 * 640 + 320 - measure_help_text(line) / 2);

    snprintf(opt0_buf, sizeof(opt0_buf),
             sel == 0 ? "> Continue without Player %d <" : "Continue without Player %d",
             disc_p + 1);
    opt0 = opt0_buf;
    draw_bitmap_text(sel == 0 ? small_font_yellow : small_font_white,
                     notice_font_widths, opt0,
                     254 * 640 + 320 - measure_help_text(opt0) / 2);

    opt1 = (sel == 1) ? "> Abort Local Game <" : "Abort Local Game";
    draw_bitmap_text(sel == 1 ? small_font_yellow : small_font_white,
                     notice_font_widths, opt1,
                     276 * 640 + 320 - measure_help_text(opt1) / 2);

    present_menu_buffer();
}

/* Returns: 0 = no disconnect / reconnected, 1 = player removed, 2 = game aborted */
int split_screen_check_controller_disconnect_menu(int active_profile_or_slot)
{
    int disc_p;
    int dev;
    int sel = 0;
    unsigned char *saved_bg;
    unsigned char key;
    int active_orig = find_original_player_slot(active_profile_or_slot);
    PlatformMenuOwner prev_owner;

    if (!split_screen_active)
        return 0;

    disc_p = find_disconnected_human_slot();
    if (disc_p < 0)
        return 0;

    dev = split_screen_input_devices[disc_p];
    prev_owner = (active_orig >= 0 && active_orig < split_screen_player_count)
        ? split_input_to_menu_owner(split_screen_input_devices[active_orig])
        : PLATFORM_MENU_OWNER_ANY;

    saved_bg = (unsigned char *)malloc(640 * 480);
    if (!saved_bg)
        return 0;
    memcpy(saved_bg, menu_screen_buffer, 640 * 480);

    platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
    draw_menu_disconnect_modal(saved_bg, disc_p, dev, sel);
    read_key();

    for (;;) {
        update_menu_frame();
        if (platform_input_gamepad_is_connected(dev)) {
            memcpy(menu_screen_buffer, saved_bg, 640 * 480);
            present_menu_buffer();
            free(saved_bg);
            platform_input_set_menu_owner(prev_owner);
            return 0;
        }
        key = read_key();
        if (key == 0x48 || key == 0xc8 || key == 0x50 || key == 0xd0) {
            sel = 1 - sel;
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            draw_menu_disconnect_modal(saved_bg, disc_p, dev, sel);
        } else if (key == 0x1c || key == 0x9c || key == 0x39) {
            play_sound_effect(1, 27, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            memcpy(menu_screen_buffer, saved_bg, 640 * 480);
            present_menu_buffer();
            free(saved_bg);
            if (sel == 0) {
                split_screen_input_devices[disc_p] = SPLIT_INPUT_REMOVED;
                if (split_screen_human_count() <= 0) {
                    split_screen_match_aborted = 1;
                    split_screen_active = 0;
                    platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
                    return 2;
                }
                if (disc_p == active_orig) {
                    split_screen_shop_turn_done = 2;
                    platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
                } else {
                    platform_input_set_menu_owner(prev_owner);
                }
                return 1;
            } else {
                split_screen_match_aborted = 1;
                split_screen_active = 0;
                platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
                return 2;
            }
        }
    }
}

static void draw_race_disconnect_modal(const unsigned char *saved_fb, int fb_w, int fb_h,
                                       int disc_p, int dev, int sel)
{
    int box_w = 244;
    int box_h = 92;
    int ox = (fb_w - box_w) / 2;
    int oy = (fb_h - box_h) / 2;
    int r;
    char line[48];

    memcpy(VGA_FRAMEBUFFER, saved_fb, (size_t)fb_w * (size_t)fb_h);

    /* Render box into race_frame_buffer scratch area (+96 + 64) using draw_small_text */
    for (r = 0; r < box_h; ++r) {
        unsigned char *dst = race_frame_buffer + r * 512 + 96 + 64;
        memset(dst, 0, (size_t)box_w);
        if (r == 0 || r == box_h - 1) {
            memset(dst, 255, (size_t)box_w);
        } else {
            dst[0] = 255;
            dst[box_w - 1] = 255;
        }
    }

    draw_small_text(10 * 512 + 96 + 64 + 34, "CONTROLLER DISCONNECTED");
    snprintf(line, sizeof(line), "PLAYER %d (PAD %d) OFF", disc_p + 1, dev + 1);
    draw_small_text(24 * 512 + 96 + 64 + 44, line);
    draw_small_text(36 * 512 + 96 + 64 + 42, "RECONNECT TO RESUME");

    snprintf(line, sizeof(line), "%s CONTINUE WITHOUT P%d",
             sel == 0 ? ">" : " ", disc_p + 1);
    draw_small_text(56 * 512 + 96 + 64 + 28, line);

    snprintf(line, sizeof(line), "%s ABORT LOCAL GAME",
             sel == 1 ? ">" : " ");
    draw_small_text(70 * 512 + 96 + 64 + 28, line);

    for (r = 0; r < box_h; ++r) {
        memcpy(VGA_FRAMEBUFFER + (oy + r) * fb_w + ox,
               race_frame_buffer + r * 512 + 96 + 64, (size_t)box_w);
    }
    platform_video_present();
}

static const unsigned char g_split_engine_channels[SPLIT_SCREEN_MAX_PLAYERS] = { 1, 7, 8, 15 };

static void split_screen_engine_params(int vp, int vp_count, int *out_vol, int *out_pan)
{
    if (vp_count <= 1) {
        *out_vol = 0x10000;
        *out_pan = 0x8000;
    } else if (vp_count == 2) {
        *out_vol = 0xb800;
        *out_pan = (vp == 0) ? 0x4800 : 0xb800;
    } else {
        *out_vol = (vp_count == 3) ? 0x9800 : 0x8000;
        *out_pan = ((vp % 2) == 0) ? 0x4800 : 0xb800;
    }
}

void split_screen_start_engines(void)
{
    int vp;
    int vp_count = split_screen_viewport_count();

    for (vp = 0; vp < vp_count && vp < SPLIT_SCREEN_MAX_PLAYERS; ++vp) {
        int r = split_screen_racer_for_viewport(vp);
        int vol, pan;

        if (r < 0 || r >= race_car_count)
            continue;
        if (race_cars[r].damage <= 0 || network_race_cars[r].finished)
            continue;
        split_screen_engine_params(vp, vp_count, &vol, &pan);
        play_sound_effect(g_split_engine_channels[vp],
                          (unsigned char)(race_cars[r].model + 25),
                          0, vol, 0x28000, pan);
    }
}

int split_screen_update_engines(void)
{
    int vp;
    int vp_count = split_screen_viewport_count();
    int any_active = 0;

    for (vp = 0; vp < SPLIT_SCREEN_MAX_PLAYERS; ++vp) {
        unsigned char ch = g_split_engine_channels[vp];
        int r, vol, pan, pitch;
        float ratio, abs_ratio;

        if (vp >= vp_count) {
            stop_mixer_channel(ch);
            continue;
        }
        r = split_screen_racer_for_viewport(vp);
        if (r < 0 || r >= race_car_count ||
            race_cars[r].damage <= 0 || network_race_cars[r].finished) {
            stop_mixer_channel(ch);
            continue;
        }
        any_active = 1;
        split_screen_engine_params(vp, vp_count, &vol, &pan);
        ratio = (race_cars[r].max_speed > 0.01f)
            ? (network_race_cars[r].speed / race_cars[r].max_speed)
            : 0.0f;
        abs_ratio = (ratio < 0.0f) ? -ratio : ratio;
        pitch = (int)(abs_ratio * (network_race_cars[r].engine_pitch_scale * 5) +
                      (network_race_cars[r].engine_pitch_base + 0x28000));
        update_mixer_channel(ch, vol, pitch, pan);
    }
    return any_active;
}

/* Returns: 0 = no disconnect / reconnected, 1 = player removed, 2 = game aborted */
int split_screen_check_controller_disconnect_race(void)
{
    int disc_p;
    int dev;
    int fb_w, fb_h;
    int sel = 0;
    int ch;
    unsigned char *saved_fb;
    unsigned char key;

    if (!split_screen_active)
        return 0;

    disc_p = find_disconnected_human_slot();
    if (disc_p < 0)
        return 0;

    dev = split_screen_input_devices[disc_p];
    fb_w = split_screen_fb_width();
    fb_h = split_screen_fb_height();

    saved_fb = (unsigned char *)malloc((size_t)fb_w * (size_t)fb_h);
    if (!saved_fb)
        return 0;
    memcpy(saved_fb, VGA_FRAMEBUFFER, (size_t)fb_w * (size_t)fb_h);

    race_input_suspended = 1;
    for (ch = 0; ch < 15; ++ch)
        stop_mixer_channel((unsigned char)(ch + 1));

    platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
    draw_race_disconnect_modal(saved_fb, fb_w, fb_h, disc_p, dev, sel);
    read_key();

    for (;;) {
        platform_pump_events();
        if (platform_input_gamepad_is_connected(dev)) {
            memcpy(VGA_FRAMEBUFFER, saved_fb, (size_t)fb_w * (size_t)fb_h);
            platform_video_present();
            free(saved_fb);
            race_input_suspended = 0;
            split_screen_start_engines();
            return 0;
        }
        key = read_key();
        if (key == 0x48 || key == 0xc8 || key == 0x50 || key == 0xd0) {
            sel = 1 - sel;
            draw_race_disconnect_modal(saved_fb, fb_w, fb_h, disc_p, dev, sel);
        } else if (key == 0x1c || key == 0x9c || key == 0x39) {
            if (sel == 0) {
                int racer = split_screen_racer_for_slot(disc_p);
                int old_w = fb_w;
                int old_h = fb_h;
                split_screen_input_devices[disc_p] = SPLIT_INPUT_REMOVED;
                if (racer >= 0 && racer < 4) {
                    network_race_cars[racer].finished = 1;
                    race_cars[racer].damage = 100 * 1024;
                }
                if (split_screen_human_count() <= 0) {
                    split_screen_match_aborted = 1;
                    free(saved_fb);
                    race_input_suspended = 0;
                    return 2;
                }
                if (split_screen_fb_width() != old_w || split_screen_fb_height() != old_h) {
                    split_screen_enter_video_mode();
                    clear_vga();
                } else {
                    memcpy(VGA_FRAMEBUFFER, saved_fb, (size_t)fb_w * (size_t)fb_h);
                }
                platform_video_present();
                free(saved_fb);
                race_input_suspended = 0;
                split_screen_start_engines();
                return 1;
            } else {
                split_screen_match_aborted = 1;
                free(saved_fb);
                race_input_suspended = 0;
                return 2;
            }
        }
        {
            int tick = timer_get_ticks();
            while (timer_get_ticks() == tick)
                platform_pump_events();
        }
    }
}

/* Returns 1 to leave shop (confirmed abort or match ended), 0 to stay in shop. */
int split_screen_confirm_abort_shop(void)
{
    unsigned char *saved_bg;
    int accepted = 0;
    const char *title = "ABORT MULTIPLAYER GAME?";
    const char *sub = "Return to the main menu?";

    saved_bg = (unsigned char *)malloc(640 * 480);
    if (!saved_bg)
        return 1;
    memcpy(saved_bg, menu_screen_buffer, 640 * 480);

    draw_menu_box(160, 184, 320, 108, 1);
    draw_bitmap_text(small_font_yellow, notice_font_widths, title,
                     200 * 640 + 320 - measure_help_text(title) / 2);
    draw_bitmap_text(small_font_white, notice_font_widths, sub,
                     220 * 640 + 320 - measure_help_text(sub) / 2);

    confirm_menu_action(192, 250, 1, &accepted);

    if (accepted || split_screen_match_aborted || split_screen_shop_turn_done) {
        free(saved_bg);
        return 1;
    }

    memcpy(menu_screen_buffer, saved_bg, 640 * 480);
    present_menu_buffer();
    free(saved_bg);
    return 0;
}

/* Returns: 0 = proceed to shop, 1 = active player removed, 2 = match aborted */
static int show_player_turn_banner(int orig_player, int profile_idx)
{
    char title[48];
    char sub[64];
    const char *confirm_str;
    int dev = split_screen_input_devices[orig_player];
    unsigned char key;

    menu_screen_buffer = menu_primary_buffer;
    prepare_profile_menu_palette();
    apply_menu_palette();
    memcpy(menu_screen_buffer, menu_background, 640 * 480);
    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    draw_menu_box(130, 175, 380, 100, 1);

    snprintf(title, sizeof(title), "PLAYER %d (%s) - SHOP TURN",
             orig_player + 1, player_profiles[profile_idx].name);
    draw_bitmap_text(small_font_white, notice_font_widths, title,
                     196 * 640 + 320 - measure_help_text(title) / 2);

    snprintf(sub, sizeof(sub), "Cash: $%d",
             player_profiles[profile_idx].money);
    draw_bitmap_text(small_font_yellow, notice_font_widths, sub,
                     218 * 640 + 320 - measure_help_text(sub) / 2);

    if (dev == SPLIT_INPUT_KEYBOARD)
        confirm_str = "Enter";
    else
        confirm_str = input_inline_glyph(INPUT_ACTION_CONFIRM, "Enter");

    snprintf(sub, sizeof(sub), "Press %s to enter shop...", confirm_str);
    draw_bitmap_text(small_font_yellow, notice_font_widths, sub,
                     244 * 640 + 320 - measure_help_text(sub) / 2);
    present_menu_buffer();

    read_key();
    for (;;) {
        int disc;
        update_menu_frame();
        disc = split_screen_check_controller_disconnect_menu(profile_idx);
        if (disc == 2)
            return 2;
        if (split_screen_is_removed(split_screen_input_devices[orig_player]))
            return 1;
        key = read_key();
        if (key == 0x1c || key == 0x9c || key == 0x39)
            return 0;
    }
}

static void run_split_screen_match(void)
{
    int p, i;

    if (selected_track_count <= 0) {
        selected_track_count = 3;
        selected_tracks[0] = 0;
        selected_tracks[1] = 1;
        selected_tracks[2] = 2;
    }
    if (starting_money < 1000)
        starting_money = 5000;

    for (i = 0; i < selected_track_count && i < 256; ++i)
        multiplayer_race_tracks[i] = selected_tracks[i];

    for (i = 0; i < 4; ++i)
        race_network_order[i] = (unsigned char)i;

    signup_player_count = split_screen_player_count;
    network_track_index = 0;
    multiplayer_results_pending = 0;
    multiplayer_menu_idle = 0;
    multiplayer_enabled = 1;
    split_screen_active = 1;
    split_screen_match_aborted = 0;
    memset(g_split_shop_action_state, 0, sizeof(g_split_shop_action_state));
    memset(shop_action_state, 0, sizeof(shop_action_state));
    init_split_screen_profiles();

    while (split_screen_active && !split_screen_match_aborted &&
           !multiplayer_results_pending &&
           network_track_index < selected_track_count) {
        compact_removed_players();
        if (!split_screen_active || split_screen_match_aborted)
            break;

        /* Turn-based shop for each human player; bots auto-shop */
        for (p = 0; p < split_screen_player_count; ++p) {
            int dev = split_screen_input_devices[p];
            int prof = race_network_order[p];
            int banner_res;

            if (split_screen_is_removed(dev))
                continue;
            if (split_screen_is_bot(dev)) {
                bot_auto_shop(prof);
                continue;
            }

            current_profile = prof;
            platform_input_set_menu_owner(split_input_to_menu_owner(dev));
            banner_res = show_player_turn_banner(p, prof);
            if (banner_res == 2 || split_screen_match_aborted) {
                split_screen_active = 0;
                break;
            }
            if (banner_res == 1 || split_screen_is_removed(split_screen_input_devices[p]))
                continue;

            if (network_track_index == 0) {
                int accepted;
                menu_screen_buffer = menu_primary_buffer;
                memcpy(menu_screen_buffer, menu_background, 640 * 480);
                split_screen_shop_turn_done = 0;
                accepted = configure_new_game(0);
                if (split_screen_match_aborted) {
                    split_screen_active = 0;
                    break;
                }
                if (split_screen_shop_turn_done == 2 ||
                    split_screen_is_removed(split_screen_input_devices[p])) {
                    continue;
                }
                if (!accepted) {
                    split_screen_active = 0;
                    break;
                }
                strncpy(g_local_prefs[p].name, player_profiles[prof].name, 11);
                g_local_prefs[p].name[11] = '\0';
                g_local_prefs[p].portrait = player_profiles[prof].portrait;
                g_local_prefs[p].car_color = player_profiles[prof].car_color;
                save_local_player_prefs();
            }

            prepare_race_availability();
            memcpy(shop_action_state, g_split_shop_action_state[p], sizeof(shop_action_state));
            split_screen_shop_turn_done = 0;
            enter_shop();
            memcpy(g_split_shop_action_state[p], shop_action_state, sizeof(shop_action_state));
            menu_screen_buffer = menu_primary_buffer;
            wipe_menu_background();
            if (split_screen_match_aborted) {
                split_screen_active = 0;
                break;
            }
            if (split_screen_shop_turn_done == 2 ||
                split_screen_is_removed(split_screen_input_devices[p])) {
                continue;
            }
            if (!split_screen_shop_turn_done) {
                split_screen_active = 0;
                break;
            }
        }
        platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
        compact_removed_players();
        if (!split_screen_active || split_screen_match_aborted)
            break;

        current_profile = split_screen_racer_for_viewport(0);
        run_race_sequence(split_screen_player_count);
        if (!multiplayer_results_pending)
            compact_removed_players();
    }

    platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
    if (multiplayer_results_pending && !split_screen_match_aborted) {
        menu_screen_buffer = menu_primary_buffer;
        prepare_profile_menu_palette();
        apply_menu_palette();
        memcpy(menu_screen_buffer, menu_background, 640 * 480);
        current_profile = signup_player_count - 1;
        draw_multiplayer_results();
        present_menu_buffer();
        read_key();
        read_extended_key();
        while (!read_continue_input())
            update_menu_frame();
        read_key();
        read_extended_key();
    }
    split_screen_active = 0;
    split_screen_match_aborted = 0;
    split_screen_shop_turn_done = 0;
    split_screen_rendering_viewport = -1;
    multiplayer_results_pending = 0;
    memset(shop_action_state, 0, sizeof(shop_action_state));
    initialize_multiplayer_menu();
    current_profile = 19;
    menu_screen_buffer = menu_primary_buffer;
    prepare_profile_menu_palette();
    apply_menu_palette();
    read_key();
}

static void refresh_local_menu_nav_hint(int *prev_method, int *prev_pad, int force)
{
    int cur = (int)platform_input_get_last_method();
    int cur_pad = (int)platform_input_get_gamepad_type();
    if (force || cur != *prev_method || cur_pad != *prev_pad) {
        *prev_method = cur;
        *prev_pad = cur_pad;
        draw_lower_menu_items();
        present_lower_banks();
    }
}

static void draw_split_screen_setup(int sel)
{
    static const int row_y[9] = { 132, 156, 180, 204, 228, 256, 280, 304, 336 };
    const char *title = "LOCAL GAME SETUP";
    const char *start_label = ">>> START LOCAL GAME <<<";
    char line[64];
    int i;

    memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
    draw_menu_box(110, 96, 420, 272, 1);
    draw_bitmap_text(small_font_yellow, notice_font_widths,
                     title, 108 * 640 + 320 - measure_help_text(title) / 2);

    /* Row 0: Players */
    snprintf(line, sizeof(line), "Players:        < %d >", split_screen_player_count);
    draw_bitmap_text(sel == 0 ? small_font_yellow : small_font_white,
                     notice_font_widths, line, row_y[0] * 640 + 135);

    /* Rows 1..4: P1..P4 input devices */
    for (i = 0; i < 4; ++i) {
        int active_row = (i < split_screen_player_count);
        snprintf(line, sizeof(line), "Player %d Input: %s", i + 1,
                 active_row ? split_screen_input_label(split_screen_input_devices[i]) : "---");
        draw_bitmap_text((sel == i + 1 && active_row) ? small_font_yellow : small_font_white,
                         notice_font_widths, line, row_y[i + 1] * 640 + 135);
    }

    /* Row 5: Starting money */
    snprintf(line, sizeof(line), "Starting Money: < $%d >", starting_money);
    draw_bitmap_text(sel == 5 ? small_font_yellow : small_font_white,
                     notice_font_widths, line, row_y[5] * 640 + 135);

    /* Row 6: Weapons */
    snprintf(line, sizeof(line), "Weapons:        < %s >",
             discounted_repairs ? "ON" : "OFF");
    draw_bitmap_text(sel == 6 ? small_font_yellow : small_font_white,
                     notice_font_widths, line, row_y[6] * 640 + 135);

    /* Row 7: Tracks */
    snprintf(line, sizeof(line), "Select Tracks   (%d selected)",
             selected_track_count > 0 ? selected_track_count : 3);
    draw_bitmap_text(sel == 7 ? small_font_yellow : small_font_white,
                     notice_font_widths, line, row_y[7] * 640 + 135);

    /* Row 8: Start Race */
    draw_bitmap_text(sel == 8 ? small_font_yellow : small_font_white,
                     notice_font_widths, start_label,
                     row_y[8] * 640 + 320 - measure_help_text(start_label) / 2);

    present_menu_buffer();
}

static int current_gamepad_mask(void)
{
    int mask = 0;
    int i;
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (platform_input_gamepad_is_connected(i))
            mask |= (1 << i);
    }
    return mask;
}

static void show_split_notice(const char *line1, const char *line2)
{
    unsigned char key;
    const char *hint = "Press any key to continue...";

    draw_menu_box(110, 185, 420, 96, 1);
    if (line1)
        draw_bitmap_text(small_font_yellow, notice_font_widths, line1,
                         204 * 640 + 320 - measure_help_text(line1) / 2);
    if (line2)
        draw_bitmap_text(small_font_white, notice_font_widths, line2,
                         226 * 640 + 320 - measure_help_text(line2) / 2);
    draw_bitmap_text(small_font_yellow, notice_font_widths, hint,
                     254 * 640 + 320 - measure_help_text(hint) / 2);
    present_menu_buffer();

    read_key();
    for (;;) {
        update_menu_frame();
        key = read_key();
        if (key != 0)
            break;
    }
}

static int is_input_used_by_other(int dev, int exclude_slot)
{
    int i;
    for (i = 0; i < split_screen_player_count; ++i) {
        if (i != exclude_slot && split_screen_input_devices[i] == dev)
            return 1;
    }
    return 0;
}

static int find_unused_human_input(int exclude_slot)
{
    int pad;
    for (pad = 0; pad < PLATFORM_MAX_GAMEPADS; ++pad) {
        if (platform_input_gamepad_is_connected(pad) &&
            !is_input_used_by_other(pad, exclude_slot))
            return pad;
    }
#if SPLIT_SCREEN_ALLOW_KEYBOARD
    if (!is_input_used_by_other(SPLIT_INPUT_KEYBOARD, exclude_slot))
        return SPLIT_INPUT_KEYBOARD;
#endif
    return SPLIT_INPUT_BOT_MED;
}

static int sanitize_setup_inputs(void)
{
    int changed = 0;
    int i;
    for (i = 0; i < SPLIT_SCREEN_MAX_PLAYERS; ++i) {
        int dev = split_screen_input_devices[i];
        if (!split_screen_is_valid_input(dev)) {
            split_screen_input_devices[i] = find_unused_human_input(i);
            changed = 1;
        }
    }
    return changed;
}

static int validate_split_screen_setup(void)
{
    int i, j;
    char msg[64];

    if (sanitize_setup_inputs()) {
        show_split_notice("A disconnected controller was replaced.",
                          "Review player inputs and try again.");
        return 0;
    }

    if (split_screen_human_count() <= 0) {
        show_split_notice("At least one human player is required!",
#if SPLIT_SCREEN_ALLOW_KEYBOARD
                          "Assign Keyboard or a Gamepad to a player.");
#else
                          "Assign a Gamepad to at least one player.");
#endif
        return 0;
    }

    for (i = 0; i < split_screen_player_count; ++i) {
        int dev_i = split_screen_input_devices[i];
        if (split_screen_is_bot(dev_i))
            continue;
        for (j = i + 1; j < split_screen_player_count; ++j) {
            if (split_screen_input_devices[j] == dev_i) {
                snprintf(msg, sizeof(msg), "Players %d and %d share the same input!", i + 1, j + 1);
                show_split_notice(msg, "Choose unique inputs or a Bot slot.");
                return 0;
            }
        }
    }

    return 1;
}

void run_split_screen_menu(void)
{
    int sel = 0;
    int prev_input_method = (int)platform_input_get_last_method();
    int prev_gamepad_type = (int)platform_input_get_gamepad_type();
    int prev_pad_mask = current_gamepad_mask();
    unsigned char key;

    if (split_screen_player_count < 2 || split_screen_player_count > SPLIT_SCREEN_MAX_PLAYERS)
        split_screen_player_count = 2;
    if (selected_track_count <= 0) {
        selected_track_count = 3;
        selected_tracks[0] = 0;
        selected_tracks[1] = 1;
        selected_tracks[2] = 2;
    }
    if (starting_money < 1000)
        starting_money = 5000;
    split_screen_auto_assign_inputs();

    draw_split_screen_setup(sel);
    refresh_local_menu_nav_hint(&prev_input_method, &prev_gamepad_type, 1);
    read_key();

    for (;;) {
        int pad_mask;
        update_menu_frame();
        key = read_key();
        refresh_local_menu_nav_hint(&prev_input_method, &prev_gamepad_type, 0);

        pad_mask = current_gamepad_mask();
        if (pad_mask != prev_pad_mask) {
            prev_pad_mask = pad_mask;
            sanitize_setup_inputs();
            draw_split_screen_setup(sel);
        }

        if (key == 1) { /* Esc / B */
            play_sound_effect(1, 27, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            break;
        }
        if (key == 0x48 || key == 0xc8) { /* Up */
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            do {
                sel = (sel + 8) % 9;
            } while (sel >= 1 && sel <= 4 && (sel - 1) >= split_screen_player_count);
            draw_split_screen_setup(sel);
        } else if (key == 0x50 || key == 0xd0) { /* Down */
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            do {
                sel = (sel + 1) % 9;
            } while (sel >= 1 && sel <= 4 && (sel - 1) >= split_screen_player_count);
            draw_split_screen_setup(sel);
        } else if (key == 0x4b || key == 0xcb || key == 0x4d || key == 0xcd) { /* Left / Right */
            int delta = (key == 0x4d || key == 0xcd) ? 1 : -1;
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            if (sel == 0) {
                split_screen_player_count += delta;
                if (split_screen_player_count < 2) split_screen_player_count = 4;
                if (split_screen_player_count > 4) split_screen_player_count = 2;
                split_screen_auto_assign_inputs();
            } else if (sel >= 1 && sel <= 4) {
                int p = sel - 1;
                split_screen_input_devices[p] =
                    split_screen_cycle_input(split_screen_input_devices[p], delta);
            } else if (sel == 5) {
                starting_money += delta * 1000;
                if (starting_money < 1000) starting_money = 1000;
                if (starting_money > 50000) starting_money = 50000;
            } else if (sel == 6) {
                discounted_repairs = !discounted_repairs;
            }
            draw_split_screen_setup(sel);
        } else if (key == 0x1c || key == 0x9c || key == 0x39) { /* Enter / Space / A */
            play_sound_effect(1, 27, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            if (sel == 7) {
                choose_multiplayer_tracks();
                menu_screen_buffer = menu_primary_buffer;
                wipe_menu_background();
                draw_split_screen_setup(sel);
            } else if (sel == 8) {
                if (validate_split_screen_setup()) {
                    run_split_screen_match();
                    break;
                }
                draw_split_screen_setup(sel);
            } else if (sel == 0) {
                split_screen_player_count++;
                if (split_screen_player_count > 4) split_screen_player_count = 2;
                split_screen_auto_assign_inputs();
                draw_split_screen_setup(sel);
            } else if (sel >= 1 && sel <= 4) {
                int p = sel - 1;
                split_screen_input_devices[p] =
                    split_screen_cycle_input(split_screen_input_devices[p], 1);
                draw_split_screen_setup(sel);
            } else if (sel == 6) {
                discounted_repairs = !discounted_repairs;
                draw_split_screen_setup(sel);
            }
        }
    }
}
