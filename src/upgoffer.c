#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "popup.h"
#include "profile.h"

void draw_shop_tire_panel(void)
{
    char price[20], number[20];
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 120, tire_slot_base, 96, 96);
    if (player_profiles[current_profile].tire_level
            < car_specifications[player_profiles[current_profile].car_model].tire_levels) {
        draw_menu_frame(120, 269, shop_tire_frame,
                        shop_item_graphics[6 + (player_profiles[current_profile].tire_level)],
                        shop_tire_frame_sizes[(player_profiles[current_profile].tire_level)]);
        itoa(car_specifications[player_profiles[current_profile].car_model]
                 .tire_prices[player_profiles[current_profile].tire_level], number, 10);
        strcpy(price, "$");
        strcat(price, number);
        draw_price_text(price, 335 * 640 + 120 + center_market_price(price));
        draw_menu_box(144, 114, 384, 119, 1);
        DRAW_SHOP_ROWS(tire_upgrade_lines[player_profiles[current_profile].tire_level]);
    } else {
        unsigned char *destination, *picture;
        destination = menu_screen_buffer + 269 * 640 + 120;
        picture = upgrade_max_graphic + 1 * 24576
            + (car_specifications[player_profiles[current_profile].car_model].tire_levels - 1) * 6144;
        copy_menu_frame_words(destination, picture, 96, 64);
        draw_menu_box(144, 114, 384, 119, 1);
        DRAW_SHOP_ROWS(upgrade_limit_lines[1]);
    }
}

void draw_shop_armor_panel(void)
{
    char price[20], number[20];
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 224, armor_slot_base, 96, 96);
    if (player_profiles[current_profile].armor_level
            < car_specifications[player_profiles[current_profile].car_model].armor_levels) {
        draw_menu_frame(224, 269, shop_armor_frame,
                        shop_item_graphics[20 + (player_profiles[current_profile].armor_level)],
                        shop_armor_frame_sizes[(player_profiles[current_profile].armor_level)]);
        itoa(car_specifications[player_profiles[current_profile].car_model]
                 .armor_prices[player_profiles[current_profile].armor_level], number, 10);
        strcpy(price, "$");
        strcat(price, number);
        draw_price_text(price, 335 * 640 + 224 + center_market_price(price));
        draw_menu_box(144, 114, 384, 119, 1);
        DRAW_SHOP_ROWS(armor_upgrade_lines[player_profiles[current_profile].armor_level]);
    } else {
        unsigned char *destination, *picture;
        destination = menu_screen_buffer + 269 * 640 + 224;
        picture = upgrade_max_graphic + 2 * 24576
            + (car_specifications[player_profiles[current_profile].car_model].armor_levels - 1) * 6144;
        copy_menu_frame_words(destination, picture, 96, 64);
        draw_menu_box(144, 114, 384, 119, 1);
        DRAW_SHOP_ROWS(upgrade_limit_lines[2]);
    }
}
