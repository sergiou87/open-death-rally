#include <math.h>
#include <string.h>

#include "assets.h"
#include "drally.h"
#include "fixed.h"
#include "network.h"
#include "palette.h"
#include "profile.h"
#include "soundcfg.h"

extern int race_skip_count;
extern int race_menu_refresh_pending;
extern int menu_music_resume_pending;
extern int racing_menu_exit;
extern int starting_money;
extern int race_cheat_override;
extern unsigned char key_f2_pressed;

/* Zero-byte Watcom temp-sort / SEGS markers matching original TU temp layout */
int shop_temp_gen_d(void);
#pragma aux shop_temp_gen_d = "" value [eax] modify exact [];
void shop_temp_use_d(int x);
#pragma aux shop_temp_use_d = "" parm [eax] modify exact [];
short shop_temp_gen_w(void);
#pragma aux shop_temp_gen_w = "" value [ax] modify exact [];
void shop_temp_use_w(short x);
#pragma aux shop_temp_use_w = "" parm [ax] modify exact [];
signed char shop_temp_gen_b(void);
#pragma aux shop_temp_gen_b = "" value [al] modify exact [];
void shop_temp_use_b(signed char x);
#pragma aux shop_temp_use_b = "" parm [al] modify exact [];
#define SHOP_TEMP_D() { int _z = shop_temp_gen_d(); shop_temp_use_d(_z); }
#define SHOP_TEMP_W() { short _z = shop_temp_gen_w(); shop_temp_use_w(_z); }
#define SHOP_TEMP_B() { signed char _z = shop_temp_gen_b(); shop_temp_use_b(_z); }
void draw_shop_screen(void);
void draw_shop_left(void);
void draw_shop_right(void);
void draw_shop_tire_panel(void);
void draw_shop_armor_panel(void);
void draw_shop_repair_panel(void);
void draw_shop_continue_help(void);
void focus_shop_left(void);
void focus_shop_right(void);
void move_shop_selection_left(void);
void move_shop_selection_right(void);
void handle_shop_action(void);
void run_singleplayer_signup(void);
void reset_game_menu(void);
void wipe_menu_background(void);
void show_menu_chat(void);
void draw_lapped_notice(void);
void show_winning_streak_bonus(void);
void show_clean_race_bonus(void);
void show_elimination_bonus(void);
int show_steroid_mission_result(void);
int show_hit_mission_result(void);
void show_shop_help(void);
void draw_bankruptcy_notice(void);
void show_no_race_bonus(void);
int show_loan_collection(void);
void wait_for_confirmation(void);
void draw_confirmation_marker(int x, int y);
void show_centered_notice(const char *text);

void enter_shop(void)
{
    int refund;
    int bankrupt_flag;
    int exit_early;
    int done;
    int color;
    int notice_kind;
    int skip_bonus_blocked;
    int game_over;
    int level;
    int repair;
    int queue_done;
    unsigned char cheat[10];
    int result;
    unsigned char key[2];

    game_over = 0;
    bankrupt_flag = 0;
    exit_early = 0;

    refund = (int)ceil(player_profiles[current_profile].car_value * 0.25);
    if (discounted_repairs)
        repair = ((car_specifications[player_profiles[current_profile].car_model].repair_cost / 10)
                  * player_profiles[current_profile].damage) / 2;
    else
        repair = (car_specifications[player_profiles[current_profile].car_model].repair_cost / 10)
                 * player_profiles[current_profile].damage;
    refund -= repair;
    if (refund < 0)
        refund = 0;
    SHOP_TEMP_B() SHOP_TEMP_D() SHOP_TEMP_D()

    if (!racing_menu_exit && (!menu_selection[0] || multiplayer_enabled)) {
        memcpy(menu_transition_buffer, menu_screen_buffer, 640 * 480);
        menu_screen_buffer = menu_transition_buffer;
        memcpy(menu_screen_buffer + 96 * 640, menu_background + 96 * 640, 267 * 640);
        draw_shop_screen();
    SHOP_TEMP_D() SHOP_TEMP_W() SHOP_TEMP_B()
        build_menu_color_ramp(copper_palette[player_profiles[current_profile].car_color * 3],
                              copper_palette[player_profiles[current_profile].car_color * 3 + 1],
                              copper_palette[player_profiles[current_profile].car_color * 3 + 2]);
        menu_screen_buffer = menu_primary_buffer;
        wipe_menu_background();
        present_menu_buffer();
    }

    shop_selected_panel = 5;
    done = 0;
    race_menu_refresh_pending = 0;

    while (!done) {
        if (racing_menu_exit || game_over)
            break;
        if (menu_selection[0] && !multiplayer_enabled) {
            prepare_profile_menu_palette();
            run_singleplayer_signup();
        }
        if (race_menu_refresh_pending == 1) {
            skip_bonus_blocked = 0;
            race_menu_refresh_pending = 0;
            memcpy(menu_screen_buffer, menu_background, 640 * 480);
            draw_shop_screen();
            notice_kind = 0;
            if (menu_selection[0]) {
                show_shop_help();
                notice_kind = 1;
            } else if (result_current_disqualified == 1) {
                draw_lapped_notice();
                notice_kind = 9;
                skip_bonus_blocked = 1;
            } else if (shop_action_state[0] == 3) {
                show_winning_streak_bonus();
                notice_kind = 2;
            } else if (shop_action_state[1] == 1) {
                show_clean_race_bonus();
                notice_kind = 3;
            } else if (shop_action_state[2] == 1) {
                show_elimination_bonus();
                notice_kind = 4;
            } else if (shop_action_state[3] != 0) {
                if (show_steroid_mission_result())
                    bankrupt_flag = 1;
                notice_kind = 5;
            } else if (shop_action_state[4] != 0) {
                if (show_hit_mission_result())
                    bankrupt_flag = 1;
                notice_kind = 6;
            } else if (player_profiles[current_profile].loan_races_left == 4) {
                if (show_loan_collection())
                    bankrupt_flag = 1;
                notice_kind = 7;
            } else if (player_profiles[current_profile].money + refund < 1000 &&
                       get_repair_cost() > player_profiles[current_profile].money &&
                       player_profiles[current_profile].damage > 95) {
                draw_bankruptcy_notice();
                notice_kind = 8;
                skip_bonus_blocked = 1;
            }
            shop_selected_panel = 5;
            restore_menu_panel(0, 371, 639, 109);
            if (multiplayer_enabled) {
                draw_bitmap_text(small_font_yellow, notice_font_widths,
                                 "press   to enter chat mode", 365 * 640 + 35);
                draw_bitmap_text(small_font_white, notice_font_widths, "F1", 365 * 640 + 89);
            }
            draw_lower_menu_items();
    SHOP_TEMP_B() SHOP_TEMP_W() SHOP_TEMP_B() SHOP_TEMP_W()
            present_title_buffer();
            if (menu_music_resume_pending)
                set_music_position(saved_menu_music_position);
    SHOP_TEMP_D()
            prepare_profile_menu_palette();
            for (level = 0; level < 50; ++level) {
                wait_for_tick();
                if (menu_music_resume_pending)
                    set_master_gain(level * 2 * 655);
                if (level % 2 && !menu_selection[0] &&
                    shop_action_state[0] != 3 && shop_action_state[1] != 1 &&
                    shop_action_state[2] != 1 && !shop_action_state[3] &&
                    !shop_action_state[4] && result_current_disqualified != 1 &&
                    player_profiles[current_profile].loan_races_left != 4 &&
                    player_profiles[current_profile].money + refund >= 1000 &&
                    get_repair_cost() <= player_profiles[current_profile].money &&
                    player_profiles[current_profile].damage <= 95) {
                    draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic,
                                    market_continue_frame_sizes);
                    present_menu_rectangle(269 * 640 + 432,
                                           menu_screen_buffer + 269 * 640 + 432, 96, 64);
    SHOP_TEMP_D() SHOP_TEMP_D() SHOP_TEMP_D() SHOP_TEMP_D()
                    if (++shop_continue_frame > 22)
                        shop_continue_frame = 0;
                }
                if (level % 2 && (menu_selection[0] ||
                    shop_action_state[0] == 3 || shop_action_state[1] == 1 ||
                    shop_action_state[2] == 1 || shop_action_state[3] != 0 ||
                    shop_action_state[4] != 0 || result_current_disqualified == 1 ||
                    player_profiles[current_profile].loan_races_left == 4 ||
                    (player_profiles[current_profile].money + refund < 1000 &&
                     get_repair_cost() > player_profiles[current_profile].money &&
                     player_profiles[current_profile].damage > 95)))
                    draw_confirmation_marker(164, 321);
                for (color = 0; color < 96; ++color)
                    set_palette_bgr(
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], ((level * 2) << 16)) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], ((level * 2) << 16)) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], ((level * 2) << 16)) + 32768) >> 16),
                        (unsigned char)color);
                for (color = 128; color < 256; ++color)
                    set_palette_bgr(
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], ((level * 2) << 16)) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], ((level * 2) << 16)) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], ((level * 2) << 16)) + 32768) >> 16),
                        (unsigned char)color);
            }
    SHOP_TEMP_B()
            if (menu_selection[0] ||
                shop_action_state[0] == 3 || shop_action_state[1] == 1 ||
                shop_action_state[2] == 1 || shop_action_state[3] != 0 ||
                shop_action_state[4] != 0 || result_current_disqualified == 1 ||
                (!multiplayer_enabled && player_profiles[current_profile].rank <= 7) ||
                race_skip_count == 4 ||
                player_profiles[current_profile].loan_races_left == 4 ||
                (player_profiles[current_profile].money + refund < 1000 &&
                 get_repair_cost() > player_profiles[current_profile].money &&
                 player_profiles[current_profile].damage > 95)) {
                if (notice_kind) {
                    wait_for_confirmation();
    SHOP_TEMP_D()
                    draw_shop_profile();
                    present_menu_buffer();
                }
                if (bankrupt_flag == 1) {
                    draw_bankruptcy_notice();
                    present_menu_buffer();
                    wait_for_confirmation();
                    skip_bonus_blocked = 1;
                    if (multiplayer_enabled) {
                        player_profiles[current_profile].money = 495;
                        player_profiles[current_profile].money += (int)(starting_money * 0.2);
                        draw_shop_profile();
                    } else {
                        game_over = 1;
                    }
                }
                if (notice_kind == 1)
                    menu_selection[0] = 0;
                if (notice_kind == 2)
                    shop_action_state[0] = 0;
                if (notice_kind == 3)
                    shop_action_state[1] = 0;
                if (notice_kind == 4)
                    shop_action_state[2] = 0;
                if (notice_kind == 5)
                    shop_action_state[3] = 0;
                if (notice_kind == 6)
                    shop_action_state[4] = 0;
                if (notice_kind == 7) {
                    player_profiles[current_profile].loan_races_left = player_profiles[current_profile].loan_tier = -1;
                }
                if (notice_kind == 9)
                    result_current_disqualified = 0;
                if (notice_kind == 8) {
                    if (multiplayer_enabled) {
                        player_profiles[current_profile].money = 495;
                        player_profiles[current_profile].money += (int)(starting_money * 0.2);
                        draw_shop_profile();
                    } else {
                        game_over = 1;
                    }
                }
                queue_done = 0;
                while (!queue_done && !game_over) {
                    queue_done = 1;
                    if (result_current_disqualified == 1) {
                        draw_lapped_notice();
                        present_menu_buffer();
                        wait_for_confirmation();
                        result_current_disqualified = 0;
                        queue_done = 0;
                        draw_shop_profile();
                        present_menu_buffer();
                        skip_bonus_blocked = 1;
                    } else if (shop_action_state[0] == 3) {
                        show_winning_streak_bonus();
                        present_menu_buffer();
                        wait_for_confirmation();
                        shop_action_state[0] = 0;
                        queue_done = 0;
                        draw_shop_profile();
                        present_menu_buffer();
                    } else if (shop_action_state[1] == 1) {
                        show_clean_race_bonus();
    SHOP_TEMP_W()
                        present_menu_buffer();
                        wait_for_confirmation();
                        shop_action_state[1] = 0;
                        queue_done = 0;
                        draw_shop_profile();
                        present_menu_buffer();
                    } else if (shop_action_state[2] == 1) {
                        show_elimination_bonus();
                        present_menu_buffer();
                        wait_for_confirmation();
                        shop_action_state[2] = 0;
                        queue_done = 0;
                        draw_shop_profile();
                        present_menu_buffer();
                    } else if (shop_action_state[3] != 0) {
                        if (show_steroid_mission_result())
                            bankrupt_flag = 1;
                        present_menu_buffer();
                        wait_for_confirmation();
                        shop_action_state[3] = 0;
                        if (bankrupt_flag == 1) {
                            draw_bankruptcy_notice();
                            present_menu_buffer();
                            wait_for_confirmation();
                            skip_bonus_blocked = 1;
                            bankrupt_flag = 0;
                            if (multiplayer_enabled) {
                                player_profiles[current_profile].money = 495;
                                player_profiles[current_profile].money += (int)(starting_money * 0.2);
                                draw_shop_profile();
                            } else {
                                game_over = 1;
                            }
                        }
                        draw_shop_profile();
                        present_menu_buffer();
                        queue_done = 0;
                    } else if (shop_action_state[4] != 0) {
                        if (show_hit_mission_result())
                            bankrupt_flag = 1;
                        present_menu_buffer();
                        wait_for_confirmation();
                        shop_action_state[4] = 0;
                        if (bankrupt_flag == 1) {
                            draw_bankruptcy_notice();
                            present_menu_buffer();
                            wait_for_confirmation();
                            skip_bonus_blocked = 1;
                            bankrupt_flag = 0;
                            if (multiplayer_enabled) {
                                player_profiles[current_profile].money = 495;
                                player_profiles[current_profile].money += (int)(starting_money * 0.2);
                                draw_shop_profile();
                            } else {
                                game_over = 1;
                            }
                        }
                        draw_shop_profile();
                        present_menu_buffer();
                        queue_done = 0;
                    } else if (player_profiles[current_profile].loan_races_left == 4) {
                        if (show_loan_collection())
                            bankrupt_flag = 1;
                        present_menu_buffer();
                        wait_for_confirmation();
                        player_profiles[current_profile].loan_races_left = -1;
                        player_profiles[current_profile].loan_tier = -1;
                        if (bankrupt_flag == 1) {
                            draw_bankruptcy_notice();
                            present_menu_buffer();
                            wait_for_confirmation();
                            skip_bonus_blocked = 1;
                            bankrupt_flag = 0;
                            if (multiplayer_enabled) {
                                player_profiles[current_profile].money = 495;
                                player_profiles[current_profile].money += (int)(starting_money * 0.2);
                                draw_shop_profile();
                            } else {
                                game_over = 1;
                            }
                        }
                        draw_shop_profile();
                        present_menu_buffer();
                        queue_done = 0;
                    } else if (player_profiles[current_profile].money + refund < 1000 &&
                               get_repair_cost() > player_profiles[current_profile].money &&
                               player_profiles[current_profile].damage > 95 &&
                               !game_over) {
                        draw_bankruptcy_notice();
                        present_menu_buffer();
                        wait_for_confirmation();
                        skip_bonus_blocked = 1;
                        if (multiplayer_enabled) {
                            player_profiles[current_profile].money = 495;
                            player_profiles[current_profile].money += (int)(starting_money * 0.2);
                            draw_shop_profile();
                        } else {
                            game_over = 1;
                        }
                        draw_shop_profile();
                        present_menu_buffer();
                    }
                }
    SHOP_TEMP_W() SHOP_TEMP_B() SHOP_TEMP_B()
                if (race_skip_count == 4) {
                    if (!multiplayer_enabled && !skip_bonus_blocked)
                        show_no_race_bonus();
                    race_skip_count = 0;
                }
                if (!exit_early) {
                    memcpy(menu_screen_buffer + 96 * 640, menu_background + 96 * 640, 267 * 640);
                    draw_shop_screen();
                    restore_menu_panel(0, 371, 639, 109);
                    if (multiplayer_enabled) {
                        draw_bitmap_text(small_font_yellow, notice_font_widths,
                                         "press   to enter chat mode", 365 * 640 + 35);
                        draw_bitmap_text(small_font_white, notice_font_widths, "F1", 365 * 640 + 89);
                    }
                    draw_lower_menu_items();
                    draw_menu_border(426, 243, 108, 114);
    SHOP_TEMP_D() SHOP_TEMP_B()
                    present_title_buffer();
                }
            }
            menu_music_resume_pending = 0;
        }
        if (exit_early == 1)
            break;
        update_menu_frame();
        update_menu_frame();
        if (shop_warning_frames > 0)
            --shop_warning_frames;
        switch (shop_selected_panel) {
        case 0:
            draw_menu_frame(16, 141, shop_car_frame,
                            (shop_item_graphics + 14)[shop_selected_car],
                            shop_car_frame_sizes[shop_selected_car]);
            present_menu_rectangle(141 * 640 + 16, menu_screen_buffer + 141 * 640 + 16, 96, 64);
            if (++shop_car_frame > 63)
                shop_car_frame = 0;
    SHOP_TEMP_W() SHOP_TEMP_B() SHOP_TEMP_W() SHOP_TEMP_W() SHOP_TEMP_D() SHOP_TEMP_B()
            if (shop_warning_frames == 1) {
                draw_shop_left();
                present_menu_buffer();
            }
            break;
        case 1:
            if (player_profiles[current_profile].engine_level <
                    car_specifications[player_profiles[current_profile].car_model].engine_levels) {
                draw_menu_frame(16, 269, shop_engine_frame,
                                (shop_item_graphics + 10)[player_profiles[current_profile].engine_level],
                                shop_engine_frame_sizes[player_profiles[current_profile].engine_level]);
                present_menu_rectangle(269 * 640 + 16, menu_screen_buffer + 269 * 640 + 16, 96, 64);
                if (++shop_engine_frame > 23)
                    shop_engine_frame = 0;
            }
            if (shop_warning_frames == 1) {
                draw_shop_right();
                present_menu_buffer();
            }
            break;
        case 2:
            if (player_profiles[current_profile].tire_level <
                    car_specifications[player_profiles[current_profile].car_model].tire_levels) {
                draw_menu_frame(120, 269, shop_tire_frame,
                                (shop_item_graphics + 6)[player_profiles[current_profile].tire_level],
                                shop_tire_frame_sizes[player_profiles[current_profile].tire_level]);
                present_menu_rectangle(269 * 640 + 120, menu_screen_buffer + 269 * 640 + 120, 96, 64);
                if (++shop_tire_frame > 11)
                    shop_tire_frame = 0;
            }
    SHOP_TEMP_D()
            if (shop_warning_frames == 1) {
                draw_shop_tire_panel();
                present_menu_buffer();
            }
            break;
        case 3:
            if (player_profiles[current_profile].armor_level <
                    car_specifications[player_profiles[current_profile].car_model].armor_levels) {
                draw_menu_frame(224, 269, shop_armor_frame,
                                (shop_item_graphics + 20)[player_profiles[current_profile].armor_level],
                                shop_armor_frame_sizes[player_profiles[current_profile].armor_level]);
                present_menu_rectangle(269 * 640 + 224, menu_screen_buffer + 269 * 640 + 224, 96, 64);
                if (!shop_armor_anim_dir) {
                    if (++shop_armor_frame > 14)
                        shop_armor_anim_dir = 1;
                } else {
                    if (--shop_armor_frame < 1)
                        shop_armor_anim_dir = 0;
                }
            }
    SHOP_TEMP_B() SHOP_TEMP_W()
            if (shop_warning_frames == 1) {
                draw_shop_armor_panel();
                present_menu_buffer();
            }
            break;
        case 4:
            draw_menu_frame(328, 269, shop_repair_frame, repair_anim_graphic,
                            shop_repair_frame_sizes);
            present_menu_rectangle(269 * 640 + 328, menu_screen_buffer + 269 * 640 + 328, 96, 64);
            if (++shop_repair_frame > 23)
                shop_repair_frame = 0;
            break;
        case 5:
            draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic,
                            market_continue_frame_sizes);
            present_menu_rectangle(269 * 640 + 432, menu_screen_buffer + 269 * 640 + 432, 96, 64);
            if (++shop_continue_frame > 22)
                shop_continue_frame = 0;
            break;
        }
        key[0] = read_key();
        if (key[0]) {
            for (color = 0; color < 9; ++color)
                cheat[color] = cheat[color + 1];
            cheat[9] = key[0];
            if (!multiplayer_enabled &&
                cheat[6] == 0x20 && cheat[7] == 0x13 &&
                cheat[8] == 0x1e && cheat[9] == 0x11) {
                player_profiles[current_profile].money += 1000;
                draw_shop_profile();
                present_menu_buffer();
            }
            if (!multiplayer_enabled &&
                cheat[5] == 0x20 && cheat[6] == 0x13 &&
                cheat[7] == 0x18 && cheat[8] == 0x18 && cheat[9] == 0x26) {
                play_sound_effect(2, 23, 0, 0xf500, message_sound_pitch - 0x7000, MIXER_PAN_CENTER);
                player_profiles[current_profile].money = 500000;
                draw_shop_profile();
                present_menu_buffer();
            }
            if (!multiplayer_enabled &&
                cheat[5] == 0x20 && cheat[6] == 0x13 &&
                cheat[7] == 0x17 && cheat[8] == 0x2f && cheat[9] == 0x12) {
                player_profiles[current_profile].points += 10;
                sort_player_profiles(0, 19);
                rank_player_profiles(20);
                draw_shop_profile();
                present_menu_buffer();
            }
            if (!multiplayer_enabled &&
                cheat[6] == 0x20 && cheat[7] == 0x13 &&
                cheat[8] == 0x18 && cheat[9] == 0x19) {
                player_profiles[current_profile].points -= 10;
                sort_player_profiles(0, 19);
                rank_player_profiles(20);
                draw_shop_profile();
                present_menu_buffer();
            }
        }
        switch (key[0]) {
        case 0x3b:
            if (multiplayer_enabled)
                show_menu_chat();
            break;
        case 0x48:
        case 0xc8:
            focus_shop_left();
    SHOP_TEMP_W() SHOP_TEMP_B() SHOP_TEMP_D() SHOP_TEMP_B()
            break;
        case 0x50:
        case 0xd0:
            focus_shop_right();
            break;
        case 0x4b:
        case 0xcb:
            move_shop_selection_left();
            break;
        case 0x4d:
        case 0xcd:
            move_shop_selection_right();
            break;
        case 0x1c:
        case 0x9c:
            handle_shop_action();
            break;
        case 1:
            done = -1;
            break;
        }
        if (race_cheat_override)
            key_f2_pressed = 1;
        result = handle_quicksave_keys();
        if (result > 0) {
            memcpy(menu_screen_buffer + 96 * 640, menu_background + 96 * 640, 267 * 640);
            draw_shop_screen();
            prepare_profile_menu_palette();
            for (color = 32; color < 256; ++color)
                set_palette_bgr(
                    (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 2], 100 << 16) + 32768) >> 16),
                    (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 1], 100 << 16) + 32768) >> 16),
                    (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 0], 100 << 16) + 32768) >> 16),
                    (unsigned char)color);
            restore_menu_border(426, 243, 108, 114);
    SHOP_TEMP_D() SHOP_TEMP_D()
            restore_menu_border(0, 115, 128, 114);
            restore_menu_border(10, 243, 108, 114);
            restore_menu_border(114, 243, 108, 114);
            restore_menu_border(218, 243, 108, 114);
            restore_menu_border(322, 243, 108, 114);
            if (shop_selected_panel == 0) {
                draw_menu_border(0, 115, 128, 114);
                draw_shop_left();
            }
            if (shop_selected_panel == 1) {
                draw_menu_border(10, 243, 108, 114);
                draw_shop_right();
            }
            if (shop_selected_panel == 2) {
                draw_menu_border(114, 243, 108, 114);
                draw_shop_tire_panel();
            }
            if (shop_selected_panel == 3) {
                draw_menu_border(218, 243, 108, 114);
                draw_shop_armor_panel();
            }
            if (shop_selected_panel == 4) {
                draw_menu_border(322, 243, 108, 114);
                draw_shop_repair_panel();
            }
            if (shop_selected_panel == 5) {
                draw_menu_border(426, 243, 108, 114);
                draw_shop_continue_help();
            }
            restore_menu_panel(0, 371, 639, 109);
            if (multiplayer_enabled) {
                draw_bitmap_text(small_font_yellow, notice_font_widths,
                                 "press   to enter chat mode", 365 * 640 + 35);
                draw_bitmap_text(small_font_white, notice_font_widths, "F1", 365 * 640 + 89);
            }
            draw_lower_menu_items();
            present_title_buffer();
            memcpy(menu_saved_screen, menu_screen_buffer, 640 * 480);
    SHOP_TEMP_B() SHOP_TEMP_D() SHOP_TEMP_B() SHOP_TEMP_W()
            if (result == 1)
                show_centered_notice("Game Saved.");
            if (result == 2)
                show_centered_notice("Game Loaded.");
            if (result == 3)
                show_centered_notice("Game not found.");
            memcpy(menu_screen_buffer, menu_saved_screen, 640 * 480);
            present_title_buffer();
        }
        if (multiplayer_enabled && network_menu_ready)
            done = -1;
    }

    if (game_over == 1)
        reset_game_menu();
    SHOP_TEMP_D()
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
