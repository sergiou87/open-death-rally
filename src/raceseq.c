#include <stdlib.h>
#include <string.h>

#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "network.h"
#include "palette.h"
#include "profile.h"
#include "race.h"
#include "soundcfg.h"

void program_pit(int rate, int vsync);
#pragma aux program_pit parm [eax] [ebx];
void adjust_pit_period(void);
void set_vesa_640x480(void);
#pragma aux set_vesa_640x480 = "mov ax,4F02h" "mov bx,101h" "int 10h" modify [eax ebx];

#ifdef __WATCOMC__
void copy_menu_frame_pixels_sd(const unsigned char *source, unsigned char *destination,
                                unsigned width, unsigned height);
#pragma aux copy_menu_frame_pixels_sd = \
    "row:" \
    "mov edi,edx" \
    "column:" \
    "mov al,[esi]" \
    "or al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec edi" \
    "jnz column" \
    "add ebx,640" \
    "sub ebx,edx" \
    "dec ecx" \
    "jnz row" \
    parm [esi] [ebx] [edx] [ecx] modify [eax ebx ecx esi edi];
#else
static void copy_menu_frame_pixels_sd(const unsigned char *source, unsigned char *destination,
                                      unsigned width, unsigned height)
{
    copy_menu_frame_pixels(destination, source, width, height);
}
#endif

#ifdef __WATCOMC__
void copy_menu_frame_words_sd(const unsigned char *source, unsigned char *destination,
                               unsigned width, unsigned height);
#pragma aux copy_menu_frame_words_sd = DWORD_RECTANGLE_CODE("add ebx,640") \
    parm [esi] [ebx] [edx] [ecx] modify [eax ebx ecx edx esi];
#else
static void copy_menu_frame_words_sd(const unsigned char *source, unsigned char *destination,
                                     unsigned width, unsigned height)
{
    copy_menu_frame_words(destination, source, width, height);
}
#endif

struct TrackRecord {
    int minutes;
    int seconds;
    int centiseconds;
    char holder[12];
};

extern char track_shape_names[19][9];
extern char track_names[18][15];
extern struct TrackRecord track_records[6][18];
extern int race_skip_count;
extern int race_menu_refresh_pending;
extern int multiplayer_menu_audio_active;
extern int starting_money;
extern int multiplayer_menu_idle;
extern int multiplayer_results_pending;
extern int hit_target_profile;
extern int steroid_mission_result;
extern int hit_mission_result;
extern int music_volume;
extern int selected_track_count;
extern int current_mp_track_index;
extern int race_exit_requested;
extern int race_cash_award;
extern int race_bonus_award;
extern char track_prefix[];
extern unsigned char *driver_portraits[];
extern int race_total_centiseconds;
extern int race_total_minutes;
extern int race_total_seconds;
extern int network_profile_index;
extern unsigned char race_network_order[4];
extern char menu_text[22][150];
extern unsigned char menu_item_states[22];
extern unsigned char selected_tracks[];
extern int race_record_seconds;
extern int race_record_minutes;
extern int race_record_centiseconds;
extern int game_menu_ready;
extern int network_io_mode;

int measure_record_text(const char *text);
void allocate_render_buffer(void);
void load_menu_graphics(void);
void release_menu_buffers(void);
void release_ui_buffers(void);
void initialize_multiplayer_menu(void);
void play_ending_sequence(void);
void release_game_buffers(void);
void prepare_race_availability(void);
void release_race_buffers(void);
void draw_panel_strip(void);
void blink_waiting_prompt(void);
void show_multiplayer_results_screen(void);
void queue_random_quote(void);
void *allocate_memory(int size);
void free_memory(void *ptr);
void bpa_read(const char *archive, void *dst, const char *entry);
void run_race(int player_index, int car_count);
void broadcast_network_tick(void);

#define RS_CANCEL        (*(volatile int *)&menu_cancel_requested)

int _pa(int x);
#pragma aux _pa = "" parm nomemory [eax] value [eax] modify nomemory exact [];
int _pd(int x);
#pragma aux _pd = "" parm nomemory [edx] value [edx] modify nomemory exact [];
int _ps(int x);
#pragma aux _ps = "" parm nomemory [esi] value [esi] modify nomemory exact [];
unsigned char *_pap(unsigned char *x);
#pragma aux _pap = "" parm nomemory [eax] value [eax] modify nomemory exact [];
int _pi(int x);
#pragma aux _pi = "" parm nomemory [edi] value [edi] modify nomemory exact [];
int _g0(void);
#pragma aux _g0 = "" value [eax] modify exact [];
void _g1(int x);
#pragma aux _g1 = "" parm [eax] modify exact [];
#define RS_SEGS_1()   do { _g1(_g0()); } while (0)
#define RS_SEGS_2()   do { RS_SEGS_1(); RS_SEGS_1(); } while (0)
#define RS_SEGS_4()   do { RS_SEGS_2(); RS_SEGS_2(); } while (0)
#define RS_SEGS_8()   do { RS_SEGS_4(); RS_SEGS_4(); } while (0)
#define RS_SEGS_16()  do { RS_SEGS_8(); RS_SEGS_8(); } while (0)
#define RS_SEGS_32()  do { RS_SEGS_16(); RS_SEGS_16(); } while (0)
#define RS_SEGS_36()  do { RS_SEGS_32(); RS_SEGS_4(); } while (0)
#define RS_SEGS_70()  do { RS_SEGS_32(); RS_SEGS_32(); RS_SEGS_4(); RS_SEGS_2(); } while (0)
#define RS_SEGS_162() do { RS_SEGS_32(); RS_SEGS_32(); RS_SEGS_32(); RS_SEGS_32(); RS_SEGS_32(); RS_SEGS_2(); } while (0)
void run_race_sequence(int player_count)
{
    char track_codes[19][4] = {
        "TR1", "TR2", "TR3", "TR4", "TR5", "TR6", "TR7", "TR8", "TR9",
        "TR1", "TR2", "TR3", "TR4", "TR5", "TR6", "TR7", "TR8", "TR9", "TR0"
    };
    int rank_pos[4] = { 113331, 138403, 175411, 200483 };
    int name_pos[4] = { 128664, 153736, 190744, 215816 };
    int pic_pos[4]  = { 82613, 107685, 144693, 169765 };
    unsigned char *destinations[4];
    char text[40];
    char num[20];
    int sync_tick, max_points, dead_count, i;
    unsigned char lineup[4];

    { double _a = 0.0; (void)_a; }
    multiplayer_menu_idle = 0;
    memcpy(menu_transition_buffer, menu_screen_buffer, 640 * 480);
    menu_screen_buffer = menu_transition_buffer;
    memcpy(menu_screen_buffer, menu_background, 640 * 480);
    copy_menu_frame_pixels_sd(prep_footer_graphic, menu_screen_buffer + 426 * 640, 640, 54);
    copy_menu_frame_pixels_sd(prep_window_graphic, menu_screen_buffer + 100 * 640 + 13, 225, 274);

    if (player_count < 4) {
        for (i = 0; i < 91; ++i) {
            int x;
            for (x = i % 2; x < 100; x += 2)
                (menu_screen_buffer + i * 640)[0x28d03 + x] = 196;
        }
    }
    if (player_count < 3) {
        for (i = 0; i < 91; ++i) {
            int x;
            for (x = i % 2; x < 100; x += 2)
                (menu_screen_buffer + i * 640)[0x22b13 + x] = 196;
        }
    }

    if (multiplayer_enabled) {
        lineup[0] = 0;
        lineup[1] = 1;
        lineup[2] = 2;
        lineup[3] = 3;
        saved_game_buffer = allocate_memory(4);
        saved_game_buffer[0] = (unsigned char)current_profile;
        write_network_message(saved_game_buffer, 1, 19);
        free_memory(saved_game_buffer);
        strcpy(text, track_shape_names[selected_tracks[_pa(current_mp_track_index)]]);
        strcat(text, ".bpk");
        bpa_read("MENU.BPA", archive_scratch, text);
        bpk_decode(race_panel_buffer, archive_scratch);
        copy_menu_frame_pixels_sd(race_panel_buffer, menu_screen_buffer + 0xfb08, 360, 274);
        strcpy(track_prefix, track_codes[_pa(selected_tracks[_pa(current_mp_track_index)])]);
        race_lap_count = 5;
        if (selected_tracks[current_mp_track_index] > 8)
            race_states[0].reverse_track = 1;
        else
            race_states[0].reverse_track = 0;
    } else {
        race_states[0].reverse_track = race_track_choices[result_race_class] > 8;
        switch (result_race_class) {
        case 0:
            strcpy(text, track_shape_names[race_track_choices[0]]);
            strcat(text, ".bpk");
            bpa_read("MENU.BPA", archive_scratch, text);
            bpk_decode(race_panel_buffer, archive_scratch);
            copy_menu_frame_pixels_sd(race_panel_buffer, menu_screen_buffer + 0xfb08, 360, 274);
            strcpy(track_prefix, track_codes[_pa(race_track_choices[0])]);
            race_lap_count = 4;
            break;
        case 1:
            strcpy(text, track_shape_names[race_track_choices[1]]);
            strcat(text, ".bpk");
            bpa_read("MENU.BPA", archive_scratch, text);
            bpk_decode(race_panel_buffer, archive_scratch);
            copy_menu_frame_pixels_sd(race_panel_buffer, menu_screen_buffer + 0xfb08, 360, 274);
            strcpy(track_prefix, track_codes[_pa(race_track_choices[1])]);
            race_lap_count = 5;
            break;
        case 2:
            strcpy(text, track_shape_names[race_track_choices[2]]);
            strcat(text, ".bpk");
            bpa_read("MENU.BPA", archive_scratch, text);
            bpk_decode(race_panel_buffer, archive_scratch);
            copy_menu_frame_pixels_sd(race_panel_buffer, menu_screen_buffer + 0xfb08, 360, 274);
            strcpy(track_prefix, track_codes[_pa(race_track_choices[2])]);
            race_lap_count = 6;
            break;
        case 3:
            strcpy(text, "TSHAPE19.BPK");
            bpa_read("MENU.BPA", archive_scratch, text);
            bpk_decode(race_panel_buffer, archive_scratch);
            copy_menu_frame_pixels_sd(race_panel_buffer, menu_screen_buffer + 0xfb08, 360, 274);
            strcpy(track_prefix, "TR0");
            race_lap_count = 9;
            race_states[0].reverse_track = 0;
            break;
        }
        lineup[0] = race_lineups[result_race_class][0];
        lineup[1] = race_lineups[result_race_class][1];
        lineup[2] = race_lineups[result_race_class][2];
        lineup[3] = race_lineups[result_race_class][3];
        if (result_race_class == 3) {
            lineup[1] = (unsigned char)current_profile;
            lineup[0] = (unsigned char)current_profile;
        }
    }

    strcpy(text, "NUMBER OF LAPS: ");
    itoa(race_lap_count, num, 10);
    strcat(text, num);
    draw_bitmap_text(medium_font_graphic, record_font_widths, text, 0x3800d);

    strcpy(text, "PRIZE MONEY: ");
    if (multiplayer_enabled) {
        strcat(text, "$");
        itoa((int)(starting_money * 0.3), num, 10);
        strcat(text, num);
    } else {
        if (result_race_class == 0)
            strcat(text, "$750");
        if (result_race_class == 1)
            strcat(text, "$3000");
        if (result_race_class == 2)
            strcat(text, "$12000");
        if (result_race_class == 3)
            strcat(text, "GLORY");
    }
    draw_bitmap_text(medium_font_graphic, record_font_widths, text, 0x3816b - measure_record_text(text));

    if (result_race_class == 3) {
        strcpy(text, "adversary");
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text, name_pos[0]);
        copy_menu_frame_words_sd(mystery_portrait, menu_screen_buffer + pic_pos[0], 64, 64);
        itoa(player_profiles[lineup[0]].rank, text, 10);
        strcat(text, ".");
        draw_bitmap_text(medium_font_graphic, record_font_widths, text, rank_pos[1] - measure_record_text(text));
        strcpy(text, player_profiles[lineup[0]].name);
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text, name_pos[1]);
        copy_menu_frame_words_sd(driver_portraits[player_profiles[lineup[0]].portrait],
                                 menu_screen_buffer + pic_pos[1], 64, 64);
    } else {
        for (i = 0; i < player_count; ++i) {
            itoa(player_profiles[lineup[i]].rank, text, 10);
            strcat(text, ".");
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, rank_pos[i] - measure_record_text(text));
            strcpy(text, player_profiles[lineup[i]].name);
            strupr(text);
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, name_pos[i]);
            copy_menu_frame_words_sd(driver_portraits[player_profiles[lineup[i]].portrait],
                                     menu_screen_buffer + pic_pos[i], 64, 64);
        }
    }

    menu_screen_buffer = menu_primary_buffer;
    reveal_tall_menu_background(-1);
    if (multiplayer_enabled)
        set_music_position(0x1e00);
    else
        set_music_position(0x2800);
    set_master_gain(0x10000);
    present_menu_buffer();

    if (multiplayer_enabled) {
        if (RS_CANCEL)
            multiplayer_menu_audio_active = 1;
        if (!RS_CANCEL) {
            destinations[0] = (unsigned char *)&player_profiles[race_network_order[0]];
            destinations[1] = (unsigned char *)&player_profiles[race_network_order[1]];
            destinations[2] = (unsigned char *)&player_profiles[race_network_order[2]];
            destinations[3] = (unsigned char *)&player_profiles[race_network_order[3]];
            i = 0;
            sync_tick = 0;
            saved_game_buffer = allocate_memory(4);
            saved_game_buffer[0] = (unsigned char)current_profile;
            reset_network_buffers();
            while (i != 255 && !RS_CANCEL) {
                blink_waiting_prompt();
                update_menu_frame();
                update_menu_frame();
                if (sync_tick % 10 == 1)
                    i = poll_network_sync_ex(1, signup_player_count,
                                             &player_profiles[current_profile],
                                             sizeof(struct PlayerProfile));
                if (sync_tick % 900 == 899)
                    write_network_message(saved_game_buffer, 1, 19);
                ++sync_tick;
            }
            configure_network_players(sizeof(struct PlayerProfile), destinations);
            if (i == 255)
                draw_panel_strip();
            present_menu_buffer();
            free_memory(saved_game_buffer);
        }
    }

    if (RS_CANCEL)
        multiplayer_menu_audio_active = 1;
    if (RS_CANCEL)
        return;

    race_best_lap_centiseconds = 0;
    race_best_lap_seconds = 0;
    race_best_lap_minutes = 0;
    race_total_centiseconds = 0;
    race_total_seconds = 0;
    race_total_minutes = 0;
    race_lap_centiseconds = 0;
    race_lap_seconds = 0;
    race_lap_minutes = 0;
    result_current_disqualified = 0;

    max_points = 0;
    for (i = 0; i < 20; ++i) {
        if (player_profiles[i].points > max_points && i != current_profile)
            max_points = player_profiles[i].points;
    }

    if (!multiplayer_enabled && steroid_mission_result > 0)
        race_states[0].weapons_enabled = 1;
    else
        race_states[0].weapons_enabled = 0;

    for (i = 0; i < player_count; ++i) {
        strcpy(race_states[i].name, player_profiles[_ps(lineup[i])].name);
        strupr(race_states[i].name);
        race_states[i].health = player_profiles[lineup[i]].damage;
        race_states[i].engine = player_profiles[lineup[i]].engine_level;
        race_states[i].tires = player_profiles[lineup[i]].tire_level;
        race_states[i].armor = player_profiles[lineup[i]].armor_level;
        race_states[i].model = player_profiles[lineup[i]].car_model;
        if (lineup[i] == current_profile)
            race_states[i].difficulty = 3;
        else
            race_states[i].difficulty = game_difficulty;
        race_states[i].board_variant = discounted_repairs;
        race_states[i].drunk = player_profiles[lineup[i]].market_items[2];
        race_states[i].special_sprite = player_profiles[lineup[i]].market_items[1];
        race_states[i].side_bomb_count = player_profiles[lineup[i]].market_items[0];
        if (lineup[i] != current_profile && !multiplayer_enabled) {
            race_states[i].side_bomb_count = 0;
            race_states[i].special_sprite = 0;
            race_states[i].drunk = 0;
            if (rand() % 5 == 0 && discounted_repairs)
                race_states[i].drunk = 1;
            if (rand() % 5 == 0 && discounted_repairs)
                race_states[i].special_sprite = 1;
            if (rand() % 5 == 0 && discounted_repairs)
                race_states[i].side_bomb_count = 8;
        }
        { int _lu = lineup[i]; int _cp = _pi(current_profile); if (_lu == _cp || multiplayer_enabled) {
            unsigned char *rgb = _pap(copper_palette) + player_profiles[lineup[i]].car_color * 3;
            race_states[i].color_r = rgb[0];
            race_states[i].color_g = rgb[1];
            race_states[i].color_b = rgb[2];
        } else {
            unsigned char *rgb = _pap(car_color_palette) + player_profiles[_lu].car_color * 3;
            race_states[i].color_r = rgb[0];
            race_states[i].color_g = rgb[1];
            race_states[i].color_b = rgb[2];
        }
        }
        if (multiplayer_enabled && i > signup_player_count - 1) {
            race_states[i].color_r = car_color_palette[30];
            race_states[i].color_g = car_color_palette[31];
            race_states[i].color_b = car_color_palette[32];
        }
    }

    if (multiplayer_enabled) {
        for (i = player_count; i < 4; ++i) {
            race_states[i].color_r = car_color_palette[30];
            race_states[i].color_g = car_color_palette[31];
            race_states[i].color_b = car_color_palette[32];
        }
    }

    max_points = 0;
    for (i = 0; i < player_count; ++i) {
        if (player_profiles[i].points > max_points && i != current_profile)
            max_points = player_profiles[i].points;
    }
    if (player_profiles[current_profile].points > max_points && !multiplayer_enabled) {
        strcpy(race_states[0].name, "ADVERSARY");
        race_states[0].difficulty = game_difficulty;
        race_states[0].health = 0;
        race_states[0].model = 6;
        race_states[0].drunk = 0;
        race_states[0].special_sprite = 1;
        if (discounted_repairs)
            race_states[0].side_bomb_count = 8;
        else
            race_states[0].side_bomb_count = 0;
        race_states[0].board_variant = discounted_repairs;
        race_states[2].color_r = car_color_palette[30];
        race_states[2].color_g = car_color_palette[31];
        race_states[2].color_b = car_color_palette[32];
        race_states[3].color_r = race_states[2].color_r;
        race_states[3].color_g = race_states[2].color_g;
        race_states[3].color_b = race_states[2].color_b;
    }

    race_record_minutes =
        track_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].minutes;
    race_record_seconds =
        track_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].seconds;
    race_record_centiseconds =
        track_records[player_profiles[current_profile].car_model][race_track_choices[result_race_class]].centiseconds;

    race_states[0].money_pickup_value = 0;
    if (!multiplayer_enabled && player_profiles[current_profile].points <= max_points) {
        if (_ps(result_race_class) == 0)
            race_states[0].money_pickup_value = 50;
        if (player_profiles[current_profile].rank > 0 && player_profiles[current_profile].rank < 6) {
            if (result_race_class == 1) race_states[0].money_pickup_value = 260;
            if (result_race_class == 2) race_states[0].money_pickup_value = 500;
        }
        if (player_profiles[current_profile].rank > 5 && player_profiles[current_profile].rank < 11) {
            if (result_race_class == 1) race_states[0].money_pickup_value = 200;
            if (result_race_class == 2) race_states[0].money_pickup_value = 300;
        }
        if (player_profiles[current_profile].rank > 10 && player_profiles[current_profile].rank < 16) {
            if (result_race_class == 1) race_states[0].money_pickup_value = 120;
            if (result_race_class == 2) race_states[0].money_pickup_value = 150;
        }
        if (player_profiles[current_profile].rank > 15 && player_profiles[current_profile].rank < 21) {
            if (result_race_class == 1) race_states[0].money_pickup_value = 60;
            if (result_race_class == 2) race_states[0].money_pickup_value = 80;
        }
    }
    if (multiplayer_enabled)
        race_states[0].money_pickup_value = (int)(starting_money * 0.02);
    if (!multiplayer_enabled && player_profiles[current_profile].points > max_points)
        race_states[0].money_pickup_value = 400;

    release_menu_buffers();
    release_ui_buffers();
    release_game_buffers();
    release_race_buffers();
    if (multiplayer_enabled)
        network_profile_index = current_profile;
    if (multiplayer_enabled && network_io_mode == 2)
        disable_network_timer();

    run_race(network_profile_index, player_count);

    if (multiplayer_enabled && network_io_mode == 2)
        enable_network_timer(broadcast_network_tick);

    race_skip_count = race_states[network_profile_index].finish_position;
    race_exit_requested = race_skip_count;

    max_points = 0;
    for (i = 0; i < 20; ++i) {
        if (player_profiles[i].points > max_points && i != current_profile)
            max_points = player_profiles[i].points;
    }

    if (player_profiles[current_profile].points <= max_points || multiplayer_enabled) {
        dead_count = 0;
        for (i = 0; i < player_count; ++i) {
            if (i != network_profile_index && race_states[i].health == 100)
                ++dead_count;
        }
        if (dead_count == player_count - 1 && race_states[network_profile_index].health < 100)
            shop_action_state[2] = 1;
        if (multiplayer_enabled) {
            if (race_states[network_profile_index].health < 3 && discounted_repairs == 1)
                shop_action_state[1] = 1;
        } else {
            if (race_exit_requested != 4 &&
                race_states[network_profile_index].health < 3 &&
                discounted_repairs == 1)
                shop_action_state[1] = 1;
        }
        if (race_exit_requested == 1)
            ++shop_action_state[0];
        else
            shop_action_state[0] = 0;
        if (!multiplayer_enabled && steroid_mission_result > 0) {
            if (race_states[0].weapons_enabled != 1 ||
                race_exit_requested != 1 ||
                race_states[network_profile_index].health >= 100)
                steroid_mission_result = -steroid_mission_result;
        }
        if (!multiplayer_enabled && hit_mission_result > 0) {
            for (i = 0; i < 4; ++i) {
                if (race_lineups[result_race_class][i] == hit_target_profile)
                    dead_count = i;
            }
            if (race_states[dead_count].health != 100)
                hit_mission_result = -hit_mission_result;
        }
    }

    if (player_profiles[current_profile].loan_tier != -1)
        ++player_profiles[current_profile].loan_races_left;

    game_menu_ready = 0;
    for (i = 0; i < 20; ++i) {
        player_profiles[i].market_items[0] = 0;
        player_profiles[i].market_items[1] = 0;
        player_profiles[i].market_items[2] = 0;
        player_profiles[i].market_items[3] = 0;
    }
    prepare_race_availability();
    race_bonus_award = 0;
    race_cash_award = 0;
    for (i = 0; i < 4; ++i)
        player_profiles[lineup[i]].last_income = 0;

    max_points = 0;
    for (i = 0; i < 20; ++i) {
        if (player_profiles[i].points > max_points && i != current_profile)
            max_points = player_profiles[i].points;
    }

    RS_SEGS_36();
    if (!multiplayer_enabled &&
        player_profiles[current_profile].points <= max_points &&
        !result_current_disqualified) {
        for (i = 0; i < 4; ++i) {
            if (race_exit_requested != 4 && result_race_class == 0)
                player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 50;
            if (race_exit_requested != 4 && result_race_class == 0 && i == network_profile_index)
                race_bonus_award = race_states[i].money_pickups * 50;
            if (player_profiles[current_profile].rank > 0 && player_profiles[current_profile].rank < 6) {
                if (race_exit_requested != 4 && result_race_class == 1)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 260;
                if (race_exit_requested != 4 && result_race_class == 2)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 500;
                if (race_exit_requested != 4 && result_race_class == 1 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 260;
                if (race_exit_requested != 4 && result_race_class == 2 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 500;
            }
            if (player_profiles[current_profile].rank > 5 && player_profiles[current_profile].rank < 11) {
                if (race_exit_requested != 4 && result_race_class == 1)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 200;
                if (race_exit_requested != 4 && result_race_class == 2)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 300;
                if (race_exit_requested != 4 && result_race_class == 1 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 200;
                if (race_exit_requested != 4 && result_race_class == 2 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 300;
            }
            if (player_profiles[current_profile].rank > 10 && player_profiles[current_profile].rank < 16) {
                if (race_exit_requested != 4 && result_race_class == 1)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 120;
                if (race_exit_requested != 4 && result_race_class == 2)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 150;
                if (race_exit_requested != 4 && result_race_class == 1 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 120;
                if (race_exit_requested != 4 && result_race_class == 2 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 150;
            }
            if (player_profiles[current_profile].rank > 15 && player_profiles[current_profile].rank < 21) {
                if (race_exit_requested != 4 && result_race_class == 1)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 60;
                if (race_exit_requested != 4 && result_race_class == 2)
                    player_profiles[lineup[i]].last_income = race_states[i].money_pickups * 80;
                if (race_exit_requested != 4 && result_race_class == 1 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 60;
                if (race_exit_requested != 4 && result_race_class == 2 && i == network_profile_index)
                    race_bonus_award = race_states[i].money_pickups * 80;
            }
            switch (result_race_class) {
            case 0:
                if (race_states[i].finish_position == 1 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 750;
                    if (i == network_profile_index) race_cash_award = 750;
                }
                if (race_states[i].finish_position == 2 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 375;
                    if (i == network_profile_index) race_cash_award = 375;
                }
                if (race_states[i].finish_position == 3 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 187;
                    if (i == network_profile_index) race_cash_award = 187;
                }
                break;
            case 1:
                if (race_states[i].finish_position == 1 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 3000;
                    if (i == network_profile_index) race_cash_award = 3000;
                }
                if (race_states[i].finish_position == 2 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 1500;
                    if (i == network_profile_index) race_cash_award = 1500;
                }
                if (race_states[i].finish_position == 3 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 375;
                    if (i == network_profile_index) race_cash_award = 375;
                }
                break;
            case 2:
                if (race_states[i].finish_position == 1 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 12000;
                    if (i == network_profile_index) race_cash_award = 12000;
                }
                if (race_states[i].finish_position == 2 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 6000;
                    if (i == network_profile_index) race_cash_award = 6000;
                }
                if (race_states[i].finish_position == 3 && race_states[i].health != 100) {
                    player_profiles[lineup[i]].last_income += 1500;
                    if (i == network_profile_index) race_cash_award = 1500;
                }
                break;
            }
            player_profiles[lineup[i]].money += player_profiles[lineup[i]].last_income;
            player_profiles[lineup[i]].total_income += player_profiles[lineup[i]].last_income;
            if (race_states[i].finish_position == 1)
                ++player_profiles[lineup[i]].wins;
        }
    }

    if (!multiplayer_enabled && player_profiles[current_profile].points > max_points) {
        race_bonus_award = race_states[network_profile_index].money_pickups * 400;
        player_profiles[lineup[_pd(network_profile_index)]].last_income = race_bonus_award;
    }

    if (multiplayer_enabled) {
        ++current_mp_track_index;
        if (current_mp_track_index >= selected_track_count) {
            multiplayer_results_pending = 1;
            for (i = 0; i < 21; ++i) {
                strcpy(menu_text[i], menu_text[i + 1]);
                menu_item_states[i] = menu_item_states[i + 1];
            }
            RS_SEGS_70();
            strcpy(menu_text[21], "-- ");
            strcat(menu_text[21], player_profiles[current_profile].name);
            strcat(menu_text[21], " completed the netgame.");
            menu_item_states[21] = 0;
            for (i = 0; i < 21; ++i) {
                strcpy(menu_text[i], menu_text[i + 1]);
                menu_item_states[i] = menu_item_states[i + 1];
            }
            strcpy(menu_text[21], "");
            menu_item_states[21] = 0;
        } else {
            for (i = 0; i < 21; ++i) {
                strcpy(menu_text[i], menu_text[i + 1]);
                menu_item_states[i] = menu_item_states[i + 1];
            }
            if (race_states[0].difficulty == -1) {
                strcpy(menu_text[21], "-- Multiplayer connection lost!");
            } else {
                strcpy(menu_text[21], "-- ");
                strcat(menu_text[21], track_names[multiplayer_race_tracks[_pa(current_mp_track_index)]]);
                strcat(menu_text[21], " race completed. Next race ");
                strcat(menu_text[21], track_names[selected_tracks[_pa(current_mp_track_index)]]);
                strcat(menu_text[21], ".");
            }
            menu_item_states[21] = 0;
            for (i = 0; i < 21; ++i) {
                strcpy(menu_text[i], menu_text[i + 1]);
                menu_item_states[i] = menu_item_states[i + 1];
            }
            strcpy(menu_text[21], "");
            menu_item_states[21] = 0;
        }
        race_bonus_award = 0;
        race_cash_award = 0;
        for (i = 0; i < signup_player_count; ++i) {
            player_profiles[lineup[i]].last_income =
                race_states[i].money_pickups * (int)(starting_money * 0.02);
            if (i == network_profile_index)
                race_bonus_award = race_states[i].money_pickups * (int)(starting_money * 0.02);
            if (race_states[i].finish_position == 1) {
                player_profiles[lineup[i]].last_income += (int)(starting_money * 0.3);
                if (i == network_profile_index)
                    race_cash_award = (int)(starting_money * 0.3);
                player_profiles[lineup[i]].points += 6;
            }
            if (race_states[i].finish_position == 2) {
                player_profiles[lineup[i]].last_income += (int)(starting_money * 0.25);
                if (i == network_profile_index)
                    race_cash_award = (int)(starting_money * 0.25);
                player_profiles[lineup[i]].points += 4;
            }
            if (race_states[i].finish_position == 3) {
                player_profiles[lineup[i]].last_income += (int)(starting_money * 0.2);
                if (i == network_profile_index)
                    race_cash_award = (int)(starting_money * 0.2);
                player_profiles[lineup[i]].points += 2;
            }
            if (race_states[i].finish_position == 4) {
                player_profiles[lineup[i]].last_income += (int)(starting_money * 0.15);
                if (i == network_profile_index)
                    race_cash_award = (int)(starting_money * 0.15);
            }
            player_profiles[lineup[i]].money += player_profiles[lineup[i]].last_income;
            player_profiles[lineup[i]].total_income += player_profiles[lineup[i]].last_income;
            if (race_states[i].finish_position == 1)
                ++player_profiles[lineup[i]].wins;
        }
    }

    max_points = 0;
    for (i = 0; i < 20; ++i) {
        if (player_profiles[i].points > max_points && i != current_profile)
            max_points = player_profiles[i].points;
    }
    if (!multiplayer_enabled && player_profiles[current_profile].points > max_points) {
        player_profiles[current_profile].damage = race_states[1].health;
        ++player_profiles[current_profile].races;
    } else {
        for (i = 0; i < player_count; ++i) {
            player_profiles[lineup[i]].damage = race_states[i].health;
            ++player_profiles[lineup[i]].races;
        }
    }

    if (!multiplayer_enabled)
        queue_random_quote();
    allocate_render_buffer();
    load_menu_graphics();

    max_points = 0;
    for (i = 0; i < 20; ++i) {
        if (player_profiles[i].points > max_points && i != current_profile)
            max_points = player_profiles[i].points;
    }
    if (player_profiles[current_profile].points <= max_points ||
        race_exit_requested != 1 ||
        multiplayer_enabled) {
        build_menu_color_ramp(copper_palette[player_profiles[current_profile].car_color * 3],
                              copper_palette[player_profiles[current_profile].car_color * 3 + 1],
                              copper_palette[player_profiles[current_profile].car_color * 3 + 2]);
        load_mixer_context(1, "MEN-MUS.CMF", 2, "MEN-SAM.CMF", 5);
        set_music_gain(music_volume);
        set_sound_rate(22050);
        start_sound_playback();
        set_sound_toggle(1);
        adjust_pit_period();
        set_vesa_640x480();
        program_pit(70, 0);
    }

    load_default_menu_palette();
    for (i = 0; i < 256; ++i)
        set_palette_bgr(0, 0, 0, (unsigned char)i);

    if (multiplayer_enabled) {
        show_multiplayer_results_screen();
        if (multiplayer_results_pending)
            initialize_multiplayer_menu();
        return;
    }

    max_points = 0;
    for (i = 0; i < 20; ++i) {
        if (player_profiles[i].points > max_points && i != current_profile)
            max_points = player_profiles[i].points;
    }
    if (player_profiles[current_profile].points > max_points) {
        prepare_race_choices();
        do {
            add_random_race_signup(1);
        } while (race_signup_counts[0] < 4 || race_signup_counts[1] < 4 || race_signup_counts[2] < 4);
        for (i = 0; i < 4; ++i) text[i] = 0;
        for (i = 0; i < 4; ++i) {
            do {
                race_states[i].finish_position = rand() % 4 + 1;
            } while (text[race_states[i].finish_position - 1]);
            text[race_states[i].finish_position - 1] = 1;
        }
        if (race_exit_requested != 1) {
            show_statistics_screen(0);
            race_menu_refresh_pending = 1;
            return;
        }
        play_ending_sequence();
        return;
    }
    show_statistics_screen(0);
    RS_SEGS_162();
}
