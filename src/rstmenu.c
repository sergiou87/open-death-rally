#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "drally.h"
#include "network.h"
#include "palette.h"
#include "profile.h"
#include "racerun.h"

extern int new_game_started;
extern int shop_action_state[5];
extern int shop_continue_frame, shop_tire_frame, shop_armor_anim_dir;
extern int shop_armor_frame, shop_engine_frame, shop_car_frame;
/* Only this module sees the selected car as volatile; the shop code that
   draws it caches it in registers. */
extern volatile int shop_selected_car;

void reset_menu_state(void)
{
    char names[20][11] = {
        "SAM SPEED", "JANE HONDA", "DUKE NUKEM", "NASTY NICK", "MOTOR MARY",
        "MAD MAC", "MATT MILER", "CLINT WEST", "LEE VICE", "DARK RYDER",
        "GREG PECK", "SUZY STOCK", "IRON JOHN", "MORI SATO", "CHER STONE",
        "DIESEL JOE", "MIC DAIR", "LIZ ARDEN", "BOGUS BILL", "FARMER TED"
    };
    unsigned char used[20];
    int i, j, k, maximum;

    for (i = 0; i < 20; ++i)
        used[i] = 0;
    current_profile = 19;
    network_menu_ready = 0;
    shop_action_state[0] = 0;
    shop_action_state[1] = 0;
    shop_action_state[2] = 0;
    selected_race_class = 0;
    prepare_race_availability();
    race_cheat_override = 0;
    new_game_started = 0;
    for (i = 0; i < 20; ++i) {
        player_profiles[i].market_items[0] = 0;
        player_profiles[i].market_items[1] = 0;
        player_profiles[i].market_items[2] = 0;
        player_profiles[i].market_items[3] = 0;
    }
    for (i = 0; i < 3; ++i)
        player_profiles[i].car_model = 5;
    for (; i < 7; ++i)
        player_profiles[i].car_model = 4;
    for (; i < 10; ++i)
        player_profiles[i].car_model = 3;
    for (; i < 14; ++i)
        player_profiles[i].car_model = 2;
    for (; i < 17; ++i)
        player_profiles[i].car_model = 1;
    for (; i < 20; ++i)
        player_profiles[i].car_model = 0;
    for (i = 0, j = 1, k = 18; i < 19; ++i, ++j, --k)
        player_profiles[i].points =
            (100.0f - (int)((float)log10(j) * 77.0f) +
             ((float)(k * 5.5) + 2.0f)) * 0.5f;
    for (i = 0; i < 19; ++i) {
        player_profiles[i].wins = 0;
        player_profiles[i].races = 0;
        player_profiles[i].last_income = 0;
        player_profiles[i].total_income = 0;
        player_profiles[i].money = rand() % 100000;
        player_profiles[i].damage = 0;
        maximum = car_specifications[player_profiles[i].car_model].engine_levels;
        player_profiles[i].engine_level = rand() % maximum;
        maximum = car_specifications[player_profiles[i].car_model].tire_levels;
        player_profiles[i].tire_level = rand() % maximum;
        maximum = car_specifications[player_profiles[i].car_model].armor_levels;
        player_profiles[i].armor_level = rand() % maximum;
        player_profiles[i].car_value =
            car_specifications[player_profiles[i].car_model].purchase_price;
        player_profiles[i].rank = i + 1;
        j = i;
        while (used[j] || j == player_profiles[current_profile].portrait)
            ++j;
        used[j] = 1;
        strcpy(player_profiles[i].name, names[j]);
        player_profiles[i].portrait = j;
        player_profiles[i].car_color = j;
    }
    i = current_profile;
    player_profiles[i].money = 495;
    player_profiles[i].damage = 0;
    player_profiles[i].engine_level = 0;
    player_profiles[i].armor_level = 0;
    player_profiles[i].tire_level = 0;
    player_profiles[i].car_model = 0;
    player_profiles[i].car_value =
        car_specifications[player_profiles[i].car_model].purchase_price;
    player_profiles[i].rank = 20;
    player_profiles[i].wins = 0;
    player_profiles[i].races = 0;
    player_profiles[i].last_income = 0;
    player_profiles[i].points = 0;
    player_profiles[i].total_income = 0;
    player_profiles[i].loan_tier = -1;
    player_profiles[i].loan_races_left = -1;
    prepare_profile_menu_palette();
    shop_continue_frame = 0;
    shop_armor_anim_dir = 0;
    shop_armor_frame = 0;
    shop_tire_frame = 0;
    shop_engine_frame = 0;
    shop_car_frame = 0;
    shop_selected_car = 1;
}
