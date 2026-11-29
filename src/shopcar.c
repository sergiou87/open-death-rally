#include "assets.h"
#include "drally.h"
#include "blit.h"
#include <stdlib.h>
#include <string.h>
#include "popup.h"
#include "profile.h"

void draw_menu_frame(int x, int y, int frame, const void *packed, const int *frame_sizes)
{
    int i = 0, offset = 0;

    while (i < frame) {
        offset += frame_sizes[i];
        ++i;
    }
    bpk_decode(shop_frame_scratch, (const unsigned char *)packed + offset);
    copy_menu_frame_words(menu_screen_buffer + y * 640 + x, shop_frame_scratch, 96, 64);
}

void draw_shop_left(void)
{
    char text[2][20];
    unsigned char *destination, *picture;
    copy_menu_frame_words(menu_screen_buffer + 125 * 640 + 16, car_slot_base, 96, 96);
    destination = menu_screen_buffer + 125 * 640 + 16;
    picture = car_name_graphics + shop_selected_car * 1536;
    copy_menu_frame_words(destination, picture, 96, 16);
    draw_menu_frame(16, 141, shop_car_frame,
                    (shop_item_graphics + 14)[shop_selected_car],
                    shop_car_frame_sizes[shop_selected_car]);
    itoa(car_specifications[shop_selected_car].purchase_price, text[1], 10);
    strcpy(text[0], "$");
    strcat(text[0], text[1]);
    draw_price_text(text[0], 207 * 640 + 16 + center_market_price(text[0]));
    draw_menu_box(144, 114, 384, 119, 1);
    if (discounted_repairs)
        DRAW_SHOP_ROWS(car_specifications[shop_selected_car].armed_description);
    else
        DRAW_SHOP_ROWS(car_specifications[shop_selected_car].description);
    copy_menu_frame_pixels(menu_screen_buffer + 141 * 640, shop_arrows_graphic, 16, 64);
    destination = menu_screen_buffer + 141 * 640 + 112;
    picture = shop_arrows_graphic + 1024;
    copy_menu_frame_pixels(destination, picture, 16, 64);
}

void draw_shop_right(void)
{
    char price[20], number[20];

    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 16, engine_slot_base, 96, 96);
    if (player_profiles[current_profile].engine_level
            < car_specifications[player_profiles[current_profile].car_model].engine_levels) {
        draw_menu_frame(16, 269, shop_engine_frame,
                        (shop_item_graphics + 10)[player_profiles[current_profile].engine_level],
                        shop_engine_frame_sizes[player_profiles[current_profile].engine_level]);
        itoa(car_specifications[player_profiles[current_profile].car_model]
                 .engine_prices[player_profiles[current_profile].engine_level], number, 10);
        strcpy(price, "$");
        strcat(price, number);
        draw_price_text(price, 335 * 640 + 16 + center_market_price(price));
        draw_menu_box(144, 114, 384, 119, 1);
        draw_menu_text(car_specifications[player_profiles[current_profile].car_model].engine_descriptions[player_profiles[current_profile].engine_level][0], 124 * 640 + 170);
        draw_menu_text(car_specifications[player_profiles[current_profile].car_model].engine_descriptions[player_profiles[current_profile].engine_level][1], 140 * 640 + 170);
        draw_menu_text(car_specifications[player_profiles[current_profile].car_model].engine_descriptions[player_profiles[current_profile].engine_level][2], 156 * 640 + 170);
        draw_menu_text(car_specifications[player_profiles[current_profile].car_model].engine_descriptions[player_profiles[current_profile].engine_level][3], 172 * 640 + 170);
        draw_menu_text(car_specifications[player_profiles[current_profile].car_model].engine_descriptions[player_profiles[current_profile].engine_level][4], 188 * 640 + 170);
        draw_menu_text(car_specifications[player_profiles[current_profile].car_model].engine_descriptions[player_profiles[current_profile].engine_level][5], 204 * 640 + 170);
    } else {
        unsigned char *destination, *picture;
        destination = menu_screen_buffer + 269 * 640 + 16;
        picture = upgrade_max_graphic
            + (car_specifications[player_profiles[current_profile].car_model].engine_levels - 1) * 6144;
        copy_menu_frame_words(destination, picture, 96, 64);
        draw_menu_box(144, 114, 384, 119, 1);
        DRAW_SHOP_ROWS(upgrade_limit_lines[0]);
    }
}
