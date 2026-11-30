#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "glyphs.h"
#include "popup.h"
#include "profile.h"

void draw_shop_repair_panel(void)
{
    char price[20], number[20];
    int row, sampled_damage, cost;

    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 328,
                          repair_slot_base, 96, 96);
    draw_menu_frame(328, 269, shop_repair_frame, repair_anim_graphic,
                    shop_repair_frame_sizes);
    if (player_profiles[current_profile].damage < 10) {
        itoa(player_profiles[current_profile].damage, number, 10);
        draw_bitmap_text(medium_font_graphic, record_font_widths, number,
                         255 * 640 + 410 - measure_record_text(number));
        if (discounted_repairs)
            itoa(((car_specifications[player_profiles[current_profile].car_model]
                         .repair_cost / 10) / 2)
                    * player_profiles[current_profile].damage, number, 10);
        else
            itoa((car_specifications[player_profiles[current_profile].car_model]
                         .repair_cost / 10)
                    * player_profiles[current_profile].damage, number, 10);
        strcpy(price, "$");
        strcat(price, number);
    } else {
        draw_bitmap_text(medium_font_graphic, record_font_widths, "10",
                         255 * 640 + 410 - measure_record_text("10"));
        if (discounted_repairs)
            itoa(car_specifications[player_profiles[current_profile].car_model]
                    .repair_cost / 2, number, 10);
        else
            itoa(car_specifications[player_profiles[current_profile].car_model]
                    .repair_cost, number, 10);
        strcpy(price, "$");
        strcat(price, number);
    }
    draw_price_text(price, 335 * 640 + 328 + center_market_price(price));
    row = 0;
    if (player_profiles[current_profile].damage >= 100) row = 0;
    if (player_profiles[current_profile].damage < 100) row = 1;
    if (player_profiles[current_profile].damage < 90) row = 2;
    if (player_profiles[current_profile].damage < 80) row = 3;
    if (player_profiles[current_profile].damage < 70) row = 4;
    if (player_profiles[current_profile].damage < 60) row = 5;
    if (player_profiles[current_profile].damage < 50) row = 6;
    if (player_profiles[current_profile].damage < 40) row = 7;
    if (player_profiles[current_profile].damage < 30) row = 8;
    if (player_profiles[current_profile].damage < 20) row = 9;
    if (player_profiles[current_profile].damage < 10) row = 10;
    if (player_profiles[current_profile].damage == 0) row = 11;
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS((shop_popup_lines + 4)[row]);
}

static char help_lines_0[2][6][40] = {
    {
        "[CONTINUE",
        "",
        "Exit the Shop and enter the Race",
        "Sign-Up.",
        "",
        "Press [Esc{ for previous menu"
    },
    {
        "[CONTINUE",
        "",
        "Exit the Shop and enter the",
        "Underground Market.",
        "",
        "Press [Esc{ for previous menu"
    }
};
void draw_shop_continue_help(void)
{
    int idx;
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 432, continue_slot_base, 96, 96);
    draw_menu_box(144, 114, 384, 119, 1);
    shop_market_available = check_shop_market_access();
    idx = (discounted_repairs && shop_market_available) ? 1 : 0;
    format_press_action_prompt(help_lines_0[idx][5], sizeof(help_lines_0[idx][5]),
                               "Press [", INPUT_ACTION_BACK, "Esc", "{ for previous menu");
    DRAW_SHOP_ROWS(help_lines_0[idx]);
    draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic, market_continue_frame_sizes);
}

char loan_granted_lines[5][6][40] = {
    {
        "[Loan of $12,000 granted.",
        "",
        "You have 3 races to pay me back the",
        "[$18,000{. Fair is fair [<GRIN>{.",
        "",
        "Press [ESC{ to go back to the shop."
    },
    {
        "[Loan of $9,000 granted.",
        "",
        "You have 3 races to pay me back the",
        "[$13,500{. Fair is fair [<GRIN>{.",
        "",
        "Press [ESC{ to go back to the shop."
    },
    {
        "[Loan of $6,000 granted.",
        "",
        "You have 3 races to pay me back the",
        "[$9,000{. Fair is fair [<GRIN>{.",
        "",
        "Press [ESC{ to go back to the shop."
    },
    {
        "[Loan of $3,000 granted.",
        "",
        "You have 3 races to pay me back the",
        "[$4,500{. Fair is fair [<GRIN>{.",
        "",
        "Press [ESC{ to go back to the shop."
    },
    {
        "[Loan of $1,500 granted.",
        "",
        "You have 3 races to pay me back the",
        "[$2,250{. Fair is fair [<GRIN>{.",
        "",
        "Press [ESC{ to go back to the shop."
    }
};

void show_loan_granted(void)
{
    unsigned char page = 5 - player_profiles[current_profile].car_model;

    if (player_profiles[current_profile].car_model == 0) {
        page = 4;
    }
    format_press_action_prompt(loan_granted_lines[page][5], sizeof(loan_granted_lines[page][5]),
                               "Press [", INPUT_ACTION_BACK, "ESC", "{ to go back to the shop.");
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(loan_granted_lines[page]);
}

void draw_purchased_car(void)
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
    itoa(car_specifications[shop_selected_car].purchase_price, text[0], 10);
    strcpy(text[1], "$");
    strcat(text[1], text[0]);
    draw_price_text(text[1], 207 * 640 + 16 + center_market_price(text[1]));
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(car_specifications[player_profiles[current_profile].car_model]
                       .purchase_description);
    copy_menu_frame_pixels(menu_screen_buffer + 141 * 640, shop_arrows_graphic, 16, 64);
    destination = menu_screen_buffer + 141 * 640 + 112;
    picture = shop_arrows_graphic + 1024;
    copy_menu_frame_pixels(destination, picture, 16, 64);
}

void draw_installed_engine(void)
{
    char price[20], number[20];
    int car;
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 16, engine_slot_base, 96, 96);
    car = player_profiles[current_profile].car_model;
    if (car_specifications[car].engine_levels - 1 == player_profiles[current_profile].engine_level) {
        unsigned char *destination, *picture;
        destination = menu_screen_buffer + 269 * 640 + 16;
        picture = upgrade_max_graphic + 0 * 24576
            + (car_specifications[car].engine_levels - 1) * 6144;
        copy_menu_frame_words(destination, picture, 96, 64);
    } else {
        draw_menu_frame(16, 269, shop_engine_frame,
                        shop_item_graphics[10 + (player_profiles[current_profile].engine_level)],
                        shop_engine_frame_sizes[(player_profiles[current_profile].engine_level)]);
        itoa(car_specifications[player_profiles[current_profile].car_model]
                 .engine_prices[player_profiles[current_profile].engine_level + 1], number, 10);
        strcpy(price, "$");
        strcat(price, number);
        draw_price_text(price, 335 * 640 + 16 + center_market_price(price));
    }
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(engine_installed_lines[player_profiles[current_profile].engine_level]);
}

void draw_installed_tires(void)
{
    char price[20], number[20];
    int car;
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 120, tire_slot_base, 96, 96);
    car = player_profiles[current_profile].car_model;
    if (car_specifications[car].tire_levels - 1 == player_profiles[current_profile].tire_level) {
        unsigned char *destination, *picture;
        destination = menu_screen_buffer + 269 * 640 + 120;
        picture = upgrade_max_graphic + 1 * 24576
            + (car_specifications[car].tire_levels - 1) * 6144;
        copy_menu_frame_words(destination, picture, 96, 64);
    } else {
        draw_menu_frame(120, 269, shop_tire_frame,
                        shop_item_graphics[6 + (player_profiles[current_profile].tire_level)],
                        shop_tire_frame_sizes[(player_profiles[current_profile].tire_level)]);
        itoa(car_specifications[player_profiles[current_profile].car_model]
                 .tire_prices[player_profiles[current_profile].tire_level + 1], number, 10);
        strcpy(price, "$");
        strcat(price, number);
        draw_price_text(price, 335 * 640 + 120 + center_market_price(price));
    }
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(tire_installed_lines[player_profiles[current_profile].tire_level]);
}

void draw_installed_armor(void)
{
    char price[20], number[20];
    int car;
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 224, armor_slot_base, 96, 96);
    car = player_profiles[current_profile].car_model;
    if (car_specifications[car].armor_levels - 1 == player_profiles[current_profile].armor_level) {
        unsigned char *destination, *picture;
        destination = menu_screen_buffer + 269 * 640 + 224;
        picture = upgrade_max_graphic + 2 * 24576
            + (car_specifications[car].armor_levels - 1) * 6144;
        copy_menu_frame_words(destination, picture, 96, 64);
    } else {
        draw_menu_frame(224, 269, shop_armor_frame,
                        shop_item_graphics[20 + (player_profiles[current_profile].armor_level)],
                        shop_armor_frame_sizes[(player_profiles[current_profile].armor_level)]);
        itoa(car_specifications[player_profiles[current_profile].car_model]
                 .armor_prices[player_profiles[current_profile].armor_level + 1], number, 10);
        strcpy(price, "$");
        strcat(price, number);
        draw_price_text(price, 335 * 640 + 224 + center_market_price(price));
    }
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(armor_installed_lines[player_profiles[current_profile].armor_level]);
}
