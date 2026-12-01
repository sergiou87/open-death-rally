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
    SPLIT_INPUT_KEYBOARD,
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
    if (device_id == SPLIT_INPUT_KEYBOARD || split_screen_is_bot(device_id))
        return 1;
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
    return (split_screen_viewport_count() <= 1) ? 320 : 576;
}

int split_screen_fb_height(void)
{
    return (split_screen_viewport_count() > 2) ? 400 : 200;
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
    int kb_used = 0;
    int i;

    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (platform_input_gamepad_is_connected(i))
            connected_pads[pad_count++] = i;
    }

    for (i = 0; i < SPLIT_SCREEN_MAX_PLAYERS; ++i) {
        if (next_pad < pad_count) {
            split_screen_input_devices[i] = connected_pads[next_pad++];
        } else if (!kb_used) {
            split_screen_input_devices[i] = SPLIT_INPUT_KEYBOARD;
            kb_used = 1;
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

    order[count++] = SPLIT_INPUT_KEYBOARD;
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

void split_screen_blit_viewport(int vp_index)
{
    int vp_count = split_screen_viewport_count();
    int orig = split_screen_human_slot_for_viewport(vp_index);
    int fb_w = split_screen_fb_width();
    int dst_x = 64 + (vp_index % 2) * 256;
    int dst_y = (vp_index / 2) * 200;
    int row;
    char badge[16];

    if (vp_count > 1) {
        /* Draw subtle player tag in top-right of each 256x200 viewport */
        snprintf(badge, sizeof(badge), "P%d", orig + 1);
        draw_small_text(4 * 512 + 96 + 64 + 236, badge);
    }

    /* In 2-viewport mode (height 200), draw compact turbo/ammo/mine/damage bar
     * in the second viewport's top-left corner so that player sees their HUD too. */
    if (vp_count == 2 && vp_index == 1) {
        int saved_hud = hud_panel_width;
        int col;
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
    int vp_count = split_screen_viewport_count();
    int fb_w = split_screen_fb_width();
    int fb_h = split_screen_fb_height();
    int row, vp, p;

    /* For 3-4 human viewports (576x400), render compact turbo/ammo/mine/health
     * gauges in the bottom-left 64x200 sidebar area. */
    if (fb_h >= 400) {
        for (row = 200; row < 400; ++row)
            memset(VGA_FRAMEBUFFER + row * fb_w, 0, 64);

        for (vp = 1; vp < vp_count; ++vp) {
            int saved_racer = current_racer;
            int orig = split_screen_human_slot_for_viewport(vp);
            int racer = split_screen_racer_for_slot(orig);
            int panel_y = 204 + (vp - 1) * 64;
            char label[16];

            for (row = 0; row < 48; ++row)
                memset(race_frame_buffer + row * 512 + 96, 0, 64);

            snprintf(label, sizeof(label), "P%d %s", orig + 1, race_cars[racer].name);
            label[9] = '\0';
            draw_small_text(2 * 512 + 98, label);

            for (row = 0; row < 12; ++row)
                memcpy(VGA_FRAMEBUFFER + (panel_y + row) * fb_w,
                       race_frame_buffer + row * 512 + 96, 64);

            current_racer = racer;
            for (row = 0; row < 32; ++row)
                memset(race_frame_buffer + row * 512 + 96, 0, 64);
            draw_race_hud_status();
            current_racer = saved_racer;

            for (row = 0; row < 32; ++row)
                memcpy(VGA_FRAMEBUFFER + (panel_y + 12 + row) * fb_w,
                       race_frame_buffer + row * 512 + 96, 64);
        }

        /* For 3 human viewports, fill the empty 4th quadrant (x=320, y=200, 256x200)
         * with a live standings panel for all racers. */
        if (vp_count == 3) {
            int pos;
            for (row = 0; row < 200; ++row)
                memset(race_frame_buffer + row * 512 + 96 + 64, 0, 256);

            draw_small_text(24 * 512 + 96 + 64 + 78, "LOCAL GAME");
            draw_small_text(44 * 512 + 96 + 64 + 86, "STANDINGS");
            for (pos = 1; pos <= split_screen_player_count; ++pos) {
                for (p = 0; p < split_screen_player_count; ++p) {
                    if (network_race_cars[p].race_position == pos) {
                        char line[32];
                        snprintf(line, sizeof(line), "%d. %s  LAP %d/%d",
                                 pos, race_cars[p].name,
                                 network_race_cars[p].lap, race_lap_count);
                        draw_small_text((68 + (pos - 1) * 18) * 512 + 96 + 64 + 28, line);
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
        if (fb_w > 320)
            VGA_FRAMEBUFFER[row * fb_w + 320] = 0;
    }
    if (fb_h >= 400) {
        memset(VGA_FRAMEBUFFER + 200 * fb_w + 64, 0, 512);
    }

    (void)draw_small_text_to_fb;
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

    for (src = 0; src < split_screen_player_count; ++src) {
        if (split_screen_is_removed(split_screen_input_devices[src]))
            continue;
        new_devices[dst] = split_screen_input_devices[src];
        new_profiles[dst] = player_profiles[race_network_order[src]];
        ++dst;
    }

    if (dst == split_screen_player_count)
        return;

    for (src = 0; src < dst; ++src) {
        split_screen_input_devices[src] = new_devices[src];
        player_profiles[src] = new_profiles[src];
        race_network_order[src] = (unsigned char)src;
    }
    split_screen_player_count = dst;
    signup_player_count = dst;
    if (split_screen_human_count() <= 0 || split_screen_player_count <= 0) {
        split_screen_active = 0;
        split_screen_match_aborted = 1;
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
    for (ch = 0; ch < 14; ++ch)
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
            play_sound_effect(1, (unsigned char)(race_cars[current_racer].model + 25),
                              0, 0x10000, 0x28000, 0x8000);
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
                play_sound_effect(1, (unsigned char)(race_cars[split_screen_racer_for_viewport(0)].model + 25),
                                  0, 0x10000, 0x28000, 0x8000);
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

            split_screen_shop_turn_done = 0;
            enter_shop();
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
        compact_removed_players();
    }

    platform_input_set_menu_owner(PLATFORM_MENU_OWNER_ANY);
    split_screen_active = 0;
    split_screen_match_aborted = 0;
    multiplayer_enabled = 0;
    multiplayer_results_pending = 0;
    menu_screen_buffer = menu_primary_buffer;
    prepare_profile_menu_palette();
    apply_menu_palette();
    initialize_multiplayer_menu();
    read_key();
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
    if (!is_input_used_by_other(SPLIT_INPUT_KEYBOARD, exclude_slot))
        return SPLIT_INPUT_KEYBOARD;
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
                          "Assign Keyboard or a Gamepad to a player.");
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
    int prev_pad_mask = current_gamepad_mask();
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
        int pad_mask;
        update_menu_frame();
        key = read_key();
        refresh_local_menu_nav_hint(&prev_input_method, 0);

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
