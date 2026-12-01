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

int split_screen_active = 0;
int split_screen_player_count = 2;
int split_screen_input_devices[SPLIT_SCREEN_MAX_PLAYERS] = {
    SPLIT_INPUT_KB_ARROWS,
    SPLIT_INPUT_KB_WASD,
    0,
    1
};
int split_screen_rendering_viewport = -1;
int split_screen_shop_turn_done = 0;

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

void initialize_multiplayer_menu(void);
void choose_multiplayer_tracks(void);
void enter_shop(void);
void run_race_sequence(int player_count);

int split_screen_is_human(int racer)
{
    return split_screen_active && racer >= 0 && racer < split_screen_player_count;
}

int split_screen_racer_for_slot(int slot)
{
    if (slot >= 0 && slot < split_screen_player_count &&
        race_network_order[slot] < (unsigned char)split_screen_player_count)
        return race_network_order[slot];
    return slot;
}

int split_screen_fb_width(void)
{
    return 576; /* 64px shared left sidebar + 2 * 256px viewports */
}

int split_screen_fb_height(void)
{
    return (split_screen_player_count > 2) ? 400 : 200;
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
    int pads = platform_input_gamepad_count();
    int i;

    if (pads >= split_screen_player_count) {
        for (i = 0; i < SPLIT_SCREEN_MAX_PLAYERS; ++i)
            split_screen_input_devices[i] = i;
    } else if (pads == 0) {
        split_screen_input_devices[0] = SPLIT_INPUT_KB_ARROWS;
        split_screen_input_devices[1] = SPLIT_INPUT_KB_WASD;
        split_screen_input_devices[2] = 0;
        split_screen_input_devices[3] = 1;
    } else {
        /* Assign connected gamepads first, then keyboard presets for remaining players */
        int next_pad = 0;
        int kb_used = 0;
        for (i = 0; i < SPLIT_SCREEN_MAX_PLAYERS; ++i) {
            if (next_pad < pads) {
                split_screen_input_devices[i] = next_pad++;
            } else if (kb_used == 0) {
                split_screen_input_devices[i] = SPLIT_INPUT_KB_ARROWS;
                kb_used = 1;
            } else if (kb_used == 1) {
                split_screen_input_devices[i] = SPLIT_INPUT_KB_WASD;
                kb_used = 2;
            } else {
                split_screen_input_devices[i] = next_pad++;
            }
        }
    }
}

const char *split_screen_input_label(int device_id)
{
    static char buf[32];

    if (device_id == SPLIT_INPUT_KB_ARROWS)
        return "Keyboard (Arrows)";
    if (device_id == SPLIT_INPUT_KB_WASD)
        return "Keyboard (WASD)";
    if (device_id >= 0 && device_id < PLATFORM_MAX_GAMEPADS) {
        snprintf(buf, sizeof(buf), "Gamepad %d%s", device_id + 1,
                 platform_input_gamepad_is_connected(device_id) ? "" : " (off)");
        return buf;
    }
    return "None";
}

int split_screen_cycle_input(int device_id, int delta)
{
    /* Order: KB Arrows (-1), KB WASD (-2), Gamepad 0, 1, 2, 3 */
    static const int order[6] = {
        SPLIT_INPUT_KB_ARROWS,
        SPLIT_INPUT_KB_WASD,
        0, 1, 2, 3
    };
    int idx = 0, i;

    for (i = 0; i < 6; ++i) {
        if (order[i] == device_id) {
            idx = i;
            break;
        }
    }
    idx = (idx + delta + 6) % 6;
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

static int find_original_player_slot(int profile_or_racer)
{
    int i;
    for (i = 0; i < split_screen_player_count; ++i) {
        if (race_network_order[i] == (unsigned char)profile_or_racer)
            return i;
    }
    return profile_or_racer;
}

unsigned char split_screen_read_player_controls(int player_index)
{
    unsigned char controls = 0;
    int orig, dev;

    if (player_index < 0 || player_index >= SPLIT_SCREEN_MAX_PLAYERS)
        return 0;

    orig = find_original_player_slot(player_index);
    dev = split_screen_input_devices[orig];
    if (dev == SPLIT_INPUT_KB_ARROWS) {
        controls = read_keyboard_p1_controls();
    } else if (dev == SPLIT_INPUT_KB_WASD) {
        controls = (unsigned char)platform_input_read_keyboard_p2_controls();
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

static void draw_small_text_to_fb(unsigned char *fb, int stride, int x, int y, const char *text)
{
    /* Reuse draw_small_text into a scratch row inside race_frame_buffer?
     * Even simpler: draw directly onto race_frame_buffer before blitting,
     * or copy pixels from small_font_graphics if needed. */
    (void)fb;
    (void)stride;
    (void)x;
    (void)y;
    (void)text;
}

void split_screen_blit_viewport(int player_index)
{
    int fb_w = split_screen_fb_width();
    int dst_x = 64 + (player_index % 2) * 256;
    int dst_y = (player_index / 2) * 200;
    int row;
    char badge[16];

    /* Draw subtle player tag in top-right of each 256x200 viewport */
    snprintf(badge, sizeof(badge), "P%d", player_index + 1);
    draw_small_text(4 * 512 + 96 + 64 + 236, badge);

    /* In 2-player mode (height 200), draw compact turbo/ammo/mine/damage bar
     * in P2's top-left corner so P2 sees their turbo & ammo too. */
    if (split_screen_player_count == 2 && player_index == 1) {
        int saved_hud = hud_panel_width;
        int col;
        /* Clear the 64x32 scratch area at +96 first so P1's sidebar doesn't bleed in */
        for (row = 0; row < 32; ++row)
            memset(race_frame_buffer + row * 512 + 96, 0, 64);
        draw_race_hud_status();
        for (row = 0; row < 32; ++row) {
            unsigned char *src = race_frame_buffer + row * 512 + 96;
            unsigned char *dst = race_frame_buffer + row * 512 + 96 + 64;
            for (col = 0; col < 64; ++col) {
                if (src[col] != 0)
                    dst[col] = src[col];
            }
        }
        hud_panel_width = saved_hud;
    }

    for (row = 0; row < 200; ++row) {
        memcpy(VGA_FRAMEBUFFER + (dst_y + row) * fb_w + dst_x,
               race_frame_buffer + row * 512 + 96 + 64, 256);
    }
}

void split_screen_blit_sidebar(void)
{
    int fb_w = split_screen_fb_width();
    int row;

    for (row = 0; row < 200; ++row) {
        memcpy(VGA_FRAMEBUFFER + row * fb_w,
               race_frame_buffer + row * 512 + 96, 64);
    }
}

void split_screen_draw_extra_panels(void)
{
    int fb_w = split_screen_fb_width();
    int fb_h = split_screen_fb_height();
    int row, p;

    /* For 3-4 players (576x400), render P2..P4 compact turbo/ammo/mine/health
     * gauges in the bottom-left 64x200 sidebar area. */
    if (fb_h >= 400) {
        /* Clear bottom-left 64x200 sidebar */
        for (row = 200; row < 400; ++row)
            memset(VGA_FRAMEBUFFER + row * fb_w, 0, 64);

        for (p = 1; p < split_screen_player_count; ++p) {
            int saved_racer = current_racer;
            int racer = split_screen_racer_for_slot(p);
            int panel_y = 204 + (p - 1) * 64;
            char label[16];

            /* Clear 64x56 scratch strip at race_frame_buffer + 96 */
            for (row = 0; row < 48; ++row)
                memset(race_frame_buffer + row * 512 + 96, 0, 64);

            snprintf(label, sizeof(label), "P%d %s", p + 1, race_cars[racer].name);
            label[9] = '\0';
            draw_small_text(2 * 512 + 98, label);

            for (row = 0; row < 12; ++row)
                memcpy(VGA_FRAMEBUFFER + (panel_y + row) * fb_w,
                       race_frame_buffer + row * 512 + 96, 64);

            /* Render game's authentic 64x32 mini-HUD for player p */
            current_racer = racer;
            for (row = 0; row < 32; ++row)
                memset(race_frame_buffer + row * 512 + 96, 0, 64);
            draw_race_hud_status();
            current_racer = saved_racer;

            for (row = 0; row < 32; ++row)
                memcpy(VGA_FRAMEBUFFER + (panel_y + 12 + row) * fb_w,
                       race_frame_buffer + row * 512 + 96, 64);
        }

        /* For 3 players, fill the empty 4th quadrant (x=320, y=200, 256x200)
         * with a dark standings panel. */
        if (split_screen_player_count == 3) {
            int pos;
            for (row = 0; row < 200; ++row)
                memset(race_frame_buffer + row * 512 + 96 + 64, 0, 256);

            draw_small_text(24 * 512 + 96 + 64 + 78, "SPLIT SCREEN");
            draw_small_text(44 * 512 + 96 + 64 + 86, "STANDINGS");
            for (pos = 1; pos <= 3; ++pos) {
                for (p = 0; p < 3; ++p) {
                    if (network_race_cars[p].race_position == pos) {
                        char line[32];
                        snprintf(line, sizeof(line), "%d. P%d %s  LAP %d/%d",
                                 pos, p + 1, race_cars[p].name,
                                 network_race_cars[p].lap, race_lap_count);
                        draw_small_text((68 + (pos - 1) * 18) * 512 + 96 + 64 + 32, line);
                        break;
                    }
                }
            }
            for (row = 0; row < 200; ++row) {
                memcpy(VGA_FRAMEBUFFER + (200 + row) * fb_w + 320,
                       race_frame_buffer + row * 512 + 96 + 64, 256);
            }
        }
    }

    /* Draw crisp 1px dark divider lines between sidebar and viewports */
    for (row = 0; row < fb_h; ++row) {
        VGA_FRAMEBUFFER[row * fb_w + 64] = 0;
        VGA_FRAMEBUFFER[row * fb_w + 320] = 0;
    }
    if (fb_h >= 400) {
        memset(VGA_FRAMEBUFFER + 200 * fb_w + 64, 0, 512);
    }

    (void)draw_small_text_to_fb;
}

/* --- Split-Screen Setup Menu & Match Runner --- */

static const unsigned char g_default_colors[4] = { 1, 5, 9, 13 };
static const int g_default_portraits[4] = { 0, 1, 2, 3 };

static void init_split_screen_profiles(void)
{
    int i;

    for (i = 0; i < split_screen_player_count; ++i) {
        memset(&player_profiles[i], 0, sizeof(player_profiles[i]));
        if (i == 0 && player_profiles[19].name[0]) {
            strncpy(player_profiles[i].name, player_profiles[19].name, 11);
            player_profiles[i].name[11] = '\0';
            player_profiles[i].car_color = player_profiles[19].car_color;
            player_profiles[i].portrait = player_profiles[19].portrait;
        } else {
            snprintf(player_profiles[i].name, sizeof(player_profiles[i].name),
                     "PLAYER %d", i + 1);
            player_profiles[i].car_color = g_default_colors[i];
            player_profiles[i].portrait = g_default_portraits[i];
        }
        player_profiles[i].money = starting_money;
        player_profiles[i].car_model = 0;
        player_profiles[i].rank = i + 1;
        player_profiles[i].points = 0;
        player_profiles[i].damage = 0;
    }
}

static PlatformMenuOwner split_input_to_menu_owner(int dev)
{
    if (dev == SPLIT_INPUT_KB_ARROWS)
        return PLATFORM_MENU_OWNER_KB_ARROWS;
    if (dev == SPLIT_INPUT_KB_WASD)
        return PLATFORM_MENU_OWNER_KB_WASD;
    if (dev >= 0 && dev < PLATFORM_MAX_GAMEPADS)
        return (PlatformMenuOwner)(PLATFORM_MENU_OWNER_GAMEPAD_0 + dev);
    return PLATFORM_MENU_OWNER_ANY;
}

static void show_player_turn_banner(int orig_player, int profile_idx)
{
    char title[48];
    char sub[64];
    const char *confirm_str;
    int dev = split_screen_input_devices[orig_player];
    unsigned char key;

    menu_screen_buffer = menu_primary_buffer;
    prepare_profile_menu_palette();
    apply_menu_palette();
    if (strstr(menu_text[20], "to change selection") != NULL)
        format_menu_nav_hint(menu_text[20], 150);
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

    if (dev == SPLIT_INPUT_KB_WASD)
        confirm_str = "SPACE";
    else if (dev == SPLIT_INPUT_KB_ARROWS)
        confirm_str = "Enter";
    else
        confirm_str = input_inline_glyph(INPUT_ACTION_CONFIRM, "Enter");

    snprintf(sub, sizeof(sub), "Press %s to enter shop...", confirm_str);
    draw_bitmap_text(small_font_yellow, notice_font_widths, sub,
                     244 * 640 + 320 - measure_help_text(sub) / 2);
    present_menu_buffer();

    read_key();
    for (;;) {
        update_menu_frame();
        key = read_key();
        if (key == 0x1c || key == 0x9c || key == 0x39)
            break;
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
    init_split_screen_profiles();

    while (split_screen_active && !multiplayer_results_pending &&
           network_track_index < selected_track_count) {
        /* Turn-based shop for each human player (in P1..PN order) */
        for (p = 0; p < split_screen_player_count; ++p) {
            int prof = race_network_order[p];
            current_profile = prof;
            platform_input_set_menu_owner(
                split_input_to_menu_owner(split_screen_input_devices[p]));
            show_player_turn_banner(p, prof);
            split_screen_shop_turn_done = 0;
            enter_shop();
            menu_screen_buffer = menu_primary_buffer;
            wipe_menu_background();
            if (!split_screen_shop_turn_done) {
                split_screen_active = 0;
                break;
            }
        }
        platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
        if (!split_screen_active)
            break;

        current_profile = 0;
        run_race_sequence(split_screen_player_count);
    }

    platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
    split_screen_active = 0;
    multiplayer_enabled = 0;
    multiplayer_results_pending = 0;
    initialize_multiplayer_menu();
}

static void refresh_local_menu_nav_hint(int *prev_method, int force)
{
    int cur = (int)platform_input_get_last_method();
    if ((force || cur != *prev_method) &&
        strstr(menu_text[20], "to change selection") != NULL) {
        char updated[150];
        *prev_method = cur;
        format_menu_nav_hint(updated, sizeof(updated));
        if (strcmp(menu_text[20], updated) != 0) {
            strcpy(menu_text[20], updated);
            draw_lower_menu_items();
            present_lower_banks();
        }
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

void run_split_screen_menu(void)
{
    int sel = 0;
    int prev_input_method = (int)platform_input_get_last_method();
    unsigned char key;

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
    refresh_local_menu_nav_hint(&prev_input_method, 1);
    read_key();

    for (;;) {
        update_menu_frame();
        key = read_key();
        refresh_local_menu_nav_hint(&prev_input_method, 0);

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
                run_split_screen_match();
                break;
            } else if (sel == 0) {
                split_screen_player_count = (split_screen_player_count % 3) + 2;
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
