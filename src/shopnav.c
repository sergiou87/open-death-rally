#include <string.h>
#include "assets.h"
#include "drally.h"
#include "controls.h"
#include "blit.h"
#include <stdlib.h>
#include "profile.h"
#include <math.h>
#include "network.h"
#include "palette.h"
#include <stdio.h>
#include "fixed.h"
#include "soundcfg.h"
#include <i86.h>
#include "dpmi.h"
#include "rotbyte.h"

void restore_menu_border(int x, int y, int width, int height)
{
    int row;

    for (row = 0; row < 5; ++row)
        memcpy(menu_screen_buffer + (y + row) * 640 + x,
               menu_background + (y + row) * 640 + x, width);
    for (row = -5; row < 0; ++row)
        memcpy(menu_screen_buffer + (y + row + height) * 640 + x,
               menu_background + (y + row + height) * 640 + x, width);
    for (row = 0; row < height; ++row)
        memcpy(menu_screen_buffer + (y + row) * 640 + x,
               menu_background + (y + row) * 640 + x, 5);
    for (row = 0; row < height; ++row)
        memcpy(menu_screen_buffer + (y + row) * 640 + x + width - 5,
               menu_background + (y + row) * 640 + x + width - 5, 5);
}

void focus_shop_left(void)
{
    switch (shop_selected_panel) {
    case 1 - 0:
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
        shop_selected_panel = 0;
        draw_shop_left();
        restore_menu_border(10, 243, 108, 114);
        draw_menu_border(0, 115, 128, 114);
        present_menu_buffer();
        break;
    }
}

void focus_shop_right(void)
{
    switch (shop_selected_panel) {
    case 1 - 1:
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
        shop_selected_panel = 1;
        draw_shop_right();
        restore_menu_border(0, 115, 128, 114);
        draw_menu_border(10, 243, 108, 114);
        present_menu_buffer();
        break;
    }
}

#define ADVANCE_SHOP_CAR() do { \
    update_menu_frame(); \
    update_menu_frame(); \
    draw_menu_frame(16, 141, shop_car_frame, (shop_item_graphics + 14)[shop_selected_car], \
                    shop_car_frame_sizes[shop_selected_car]); \
    ++shop_car_frame; \
    if (shop_car_frame > 63) \
        shop_car_frame = 0; \
} while (0)

void animate_shop_car(void)
{
    ADVANCE_SHOP_CAR();
    ADVANCE_SHOP_CAR();
    ADVANCE_SHOP_CAR();
    ADVANCE_SHOP_CAR();
}

void move_shop_selection_left(void)
{
    unsigned char *destination, *source;
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
    switch (shop_selected_panel) {
    case 0:
        if (shop_selected_car > 0)
            --shop_selected_car;
        else
            shop_selected_car = 5;
        draw_shop_left();
        do { destination = menu_screen_buffer + 141 * 640 + (0); source = shop_arrows_graphic + (2) * 16 * 64; copy_menu_frame_pixels(destination, source, 16, 64); } while (0);
        present_menu_buffer();
        draw_shop_left();
        animate_shop_car();
        do { destination = menu_screen_buffer + 141 * 640 + (0); source = shop_arrows_graphic + (0) * 16 * 64; copy_menu_frame_pixels(destination, source, 16, 64); } while (0);
        present_menu_buffer();
        break;
    case 1:
        shop_selected_panel = 0;
        draw_shop_left();
        restore_menu_border(10, 243, 108, 114);
        draw_menu_border(0, 115, 128, 114);
        present_menu_buffer();
        break;
    case 2:
        do { shop_selected_panel = 1; draw_shop_right(); restore_menu_border(114, 243, 108, 114); draw_menu_border(10, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 3:
        do { shop_selected_panel = 2; draw_shop_tire_panel(); restore_menu_border(218, 243, 108, 114); draw_menu_border(114, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 4:
        do { shop_selected_panel = 3; draw_shop_armor_panel(); restore_menu_border(322, 243, 108, 114); draw_menu_border(218, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 5:
        do { shop_selected_panel = 4; draw_shop_repair_panel(); restore_menu_border(426, 243, 108, 114); draw_menu_border(322, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    }
}

void move_shop_selection_right(void)
{
    if (shop_selected_panel < 5)
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
    switch (shop_selected_panel) {
    case 0:
        if (shop_selected_car < 5)
            ++shop_selected_car;
        else
            shop_selected_car = 0;
        draw_shop_left();
        do { unsigned char *destination, *source; destination = menu_screen_buffer + 141 * 640 + (112); source = shop_arrows_graphic + (3) * 16 * 64; copy_menu_frame_pixels(destination, source, 16, 64); } while (0);
        present_menu_buffer();
        animate_shop_car();
        do { unsigned char *destination, *source; destination = menu_screen_buffer + 141 * 640 + (112); source = shop_arrows_graphic + (1) * 16 * 64; copy_menu_frame_pixels(destination, source, 16, 64); } while (0);
        present_menu_buffer();
        break;
    case 1:
        do { shop_selected_panel = 2; draw_shop_tire_panel(); restore_menu_border(10, 243, 108, 114); draw_menu_border(114, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 2:
        do { shop_selected_panel = 3; draw_shop_armor_panel(); restore_menu_border(114, 243, 108, 114); draw_menu_border(218, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 3:
        do { shop_selected_panel = 4; draw_shop_repair_panel(); restore_menu_border(218, 243, 108, 114); draw_menu_border(322, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 4:
        do { shop_selected_panel = 5; draw_shop_continue_panel(); restore_menu_border(322, 243, 108, 114); draw_menu_border(426, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    }
}

int show_insufficient_funds(int price)
{
    char text[32], amount[20];
    int row;

    if (price > player_profiles[current_profile].money) {
        for (row = 140; row < 220; ++row)
            memset(menu_screen_buffer + row * 640 + 170, 196, 347);
        itoa(price - player_profiles[current_profile].money, amount, 10);
        strcpy(text, "honey. [You are $");
        strcat(text, amount);
        strcat(text, " [short.");
        draw_menu_text("No dough, no go, bro. No money,", 156 * 640 + 170);
        draw_menu_text(text, 172 * 640 + 170);
        draw_menu_text("Gotta earn it. Go do it already.", 188 * 640 + 170);
        present_menu_buffer();
        play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
        shop_warning_frames = 310;
        return 1;
    }
    return 0;
}

int prepare_market_item_prices(void)
{
    int minimum;

    if (player_profiles[current_profile].car_model == 5) {
        market_item_prices[0] = 2525;
        market_item_prices[1] = 2750;
        market_item_prices[2] = 3275;
        market_item_prices[3] = 2625;
    }
    if (player_profiles[current_profile].car_model == 4) {
        market_item_prices[0] = 1250;
        market_item_prices[1] = 1750;
        market_item_prices[2] = 2250;
        market_item_prices[3] = 2125;
    }
    if (player_profiles[current_profile].car_model == 3) {
        market_item_prices[0] = 500;
        market_item_prices[1] = 550;
        market_item_prices[2] = 625;
        market_item_prices[3] = 570;
    }
    if (player_profiles[current_profile].car_model == 2) {
        market_item_prices[0] = 450;
        market_item_prices[1] = 500;
        market_item_prices[2] = 675;
        market_item_prices[3] = 550;
    }
    if (player_profiles[current_profile].car_model == 1) {
        market_item_prices[0] = 200;
        market_item_prices[1] = 225;
        market_item_prices[2] = 350;
        market_item_prices[3] = 325;
    }
    if (player_profiles[current_profile].car_model == 0) {
        market_item_prices[0] = 150;
        market_item_prices[1] = 200;
        market_item_prices[2] = 275;
        market_item_prices[3] = 250;
    }
    minimum = 1;
    if (race_availability[0] == 1)
        minimum = market_item_prices[0];
    if (minimum > market_item_prices[1] && race_availability[1] == 1)
        minimum = market_item_prices[1];
    if (minimum > market_item_prices[2] && race_availability[2] == 1)
        minimum = market_item_prices[2];
    if (minimum > market_item_prices[3] && race_availability[3] == 1)
        minimum = market_item_prices[3];
    return 1;
}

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

void draw_shop_right(void);
void draw_shop_tire_panel(void);
void draw_shop_armor_panel(void);
void draw_shop_repair_panel(void);
void draw_purchased_car(void);
void draw_installed_engine(void);
void draw_installed_tires(void);
void draw_installed_armor(void);
void show_menu_chat(void);
void run_market_menu(void);
void run_singleplayer_signup(void);
void run_race_sequence(int players);
extern int race_menu_refresh_pending;

void handle_shop_action(void)
{
    char text[60];
    char amount[20];
    int refund;
    int done;
    int repair;
    int choice;
    int row;
    unsigned char *dest, *src;
    int offset;
    int max_points;
    int i;
    unsigned char key[2];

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
    itoa(refund, amount, 10);
    amount[strlen(amount) - 1] = '0';
    refund = atoi(amount);

    switch (shop_selected_panel) {
    case 0:
        if (car_specifications[shop_selected_car].purchase_price - refund < 0) {
            if (show_insufficient_funds(car_specifications[shop_selected_car].purchase_price - refund))
                return;
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            draw_menu_box(144, 114, 384, 119, 1);
            strcpy(text, "You would get a $");
            itoa(refund, amount, 10);
            strcat(text, amount);
            strcat(text, " refund");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x136aa);
            strcpy(text, "from your old car and upgrades.");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x15eaa);
            /* Dead local store eliminated by DSE: shifts front-end 80-insn block split from call itoa_ to 0x15eaa and flips 0x27683 esi/edi tie. */
            max_points = (done + choice) + (row + offset) + (i + done) + (choice + row) + (offset + i) + done + choice;
            repair = car_specifications[shop_selected_car].purchase_price;
            strcpy(text, "Money returned: ");
            itoa(abs(repair - refund), amount, 10);
            strcat(text, "$");
            strcat(text, amount);
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x186aa);
            strcpy(text, "Buy a ");
            strcat(text, car_specifications[shop_selected_car].name);
            strcat(text, " ?");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x1aeaa);
        } else {
            if (show_insufficient_funds(car_specifications[shop_selected_car].purchase_price - refund))
                return;
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            draw_menu_box(144, 114, 384, 119, 1);
            strcpy(text, "You would get a $");
            itoa(refund, amount, 10);
            strcat(text, amount);
            strcat(text, " refund");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x136aa);
            strcpy(text, "from your old car and upgrades.");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x15eaa);
            strcpy(text, car_specifications[shop_selected_car].name);
            strcat(text, " would cost ");
            itoa(car_specifications[shop_selected_car].purchase_price - refund, amount, 10);
            strcat(text, "$");
            strcat(text, amount);
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x186aa);
            strcpy(text, "Purchase it ?");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x1aeaa);
        }
        draw_bitmap_text(big_font_white, help_font_widths, "yes", 0x1cf70);
        draw_bitmap_text(big_font_yellow, help_font_widths, "no", 0x1d01a);
        done = 0;
        choice = 0;
        present_menu_buffer();
        do {
            offset = choice * 170 + 0x1e0d9;
            update_menu_frame();
            update_menu_frame();
            draw_menu_frame(16, 141, shop_car_frame,
                            (shop_item_graphics + 14)[shop_selected_car],
                            shop_car_frame_sizes[shop_selected_car]);
            present_menu_rectangle(0x16090, menu_screen_buffer + 0x16090, 96, 64);
            ++shop_car_frame;
            if (shop_car_frame > 63)
                shop_car_frame = 0;
            for (row = 0; row < 20; ++row)
                memset(menu_screen_buffer + offset + row * 640, 196, 20);
            copy_menu_frame_pixels_sd(menu_cursor_graphic + menu_cursor_frame * 400,
                                      menu_screen_buffer + offset, 20, 20);
            present_menu_rectangle(0x1e0a5, menu_screen_buffer + 0x1e0a5, 335, 28);
            ++menu_cursor_frame;
            if (menu_cursor_frame > 49)
                menu_cursor_frame = 0;
            key[0] = read_key();
            if (key[0] == 0x15)
                key[0] = 0xcb;
            if (key[0] == 0x31)
                key[0] = 0xcd;
            switch (key[0]) {
            case 0x3b:
                if (multiplayer_enabled)
                    show_menu_chat();
                break;
            case 0x4b:
            case 0xcb:
                if (choice == 1)
                    play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                choice = 0;
                for (row = 0; row < 25; ++row)
                    memset(menu_screen_buffer + (192 + row) * 640 + 168, 196, 335);
                draw_bitmap_text(big_font_white, help_font_widths, "yes", 0x1cf70);
                draw_bitmap_text(big_font_yellow, help_font_widths, "no", 0x1d01a);
                break;
            case 0x4d:
            case 0xcd:
                if (choice == 0)
                    play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                choice = 1;
                for (row = 0; row < 25; ++row)
                    memset(menu_screen_buffer + (192 + row) * 640 + 168, 196, 335);
                draw_bitmap_text(big_font_yellow, help_font_widths, "yes", 0x1cf70);
                draw_bitmap_text(big_font_white, help_font_widths, "no", 0x1d01a);
                break;
            case 0x1c:
            case 0x9c:
                done = -1;
                play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
                break;
            case 1:
                choice = 1;
                done = -1;
                break;
            }
        } while (!done);
        if (choice == 0) {
            play_sound_effect(5, 4, 0, menu_sound_volume, 0x24000, MIXER_PAN_CENTER);
            player_profiles[current_profile].car_model = shop_selected_car;
            player_profiles[current_profile].money -=
                car_specifications[shop_selected_car].purchase_price - refund;
            player_profiles[current_profile].damage = 0;
            player_profiles[current_profile].engine_level = 0;
            player_profiles[current_profile].tire_level = 0;
            player_profiles[current_profile].armor_level = 0;
            player_profiles[current_profile].car_value =
                car_specifications[player_profiles[current_profile].car_model].purchase_price;
            draw_shop_profile();
            draw_shop_right();
            draw_shop_armor_panel();
            draw_shop_tire_panel();
            draw_shop_repair_panel();
            draw_shop_left();
            draw_menu_box(144, 114, 384, 119, 1);
            copy_menu_frame_pixels_sd(color_slider_graphic, menu_screen_buffer + 0x1e83c, 294, 16);
            strcpy(text, "Use arrows to change the color");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x136aa);
            strcpy(text, "of your car and press Enter");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x15eaa);
            strcpy(text, "when finished.");
            draw_bitmap_text(small_font_gray, notice_font_widths, text, 0x186aa);
            present_menu_buffer();
            key[0] = 0;
            while (key[0] != 0x1c && key[0] != 0x9c && !network_menu_ready) {
                key[0] = read_key();
                if (key[0] == 0x3b && multiplayer_enabled)
                    show_menu_chat();
                if (key[0] == 0xcb && player_profiles[current_profile].car_color > 0)
                    player_profiles[current_profile].car_color -= 2;
                if (key[0] == 0x4b && player_profiles[current_profile].car_color > 0)
                    player_profiles[current_profile].car_color -= 2;
                if (key[0] == 0xcd && player_profiles[current_profile].car_color < 253)
                    player_profiles[current_profile].car_color += 2;
                if (key[0] == 0x4d && player_profiles[current_profile].car_color < 253)
                    player_profiles[current_profile].car_color += 2;
                build_menu_color_ramp(copper_palette[player_profiles[current_profile].car_color * 3],
                                      copper_palette[player_profiles[current_profile].car_color * 3 + 1],
                                      copper_palette[player_profiles[current_profile].car_color * 3 + 2]);
                for (row = 0; row < 24; ++row)
                    memset(menu_screen_buffer + (191 + row) * 640 + 182, 196, 294);
                copy_menu_frame_pixels_sd(color_slider_graphic, menu_screen_buffer + 0x1e83c, 294, 16);
                copy_menu_frame_pixels_sd(slider_cursor_graphic,
                                          menu_screen_buffer + 0x1de3c + player_profiles[current_profile].car_color + 14,
                                          10, 24);
                update_menu_frame();
                update_menu_frame();
                present_menu_rectangle(0x1de48 + player_profiles[current_profile].car_color,
                                       menu_screen_buffer + 0x1de3c + player_profiles[current_profile].car_color + 12,
                                       14, 24);
                draw_menu_frame(16, 141, shop_car_frame,
                                (shop_item_graphics + 14)[shop_selected_car],
                                shop_car_frame_sizes[shop_selected_car]);
                present_menu_rectangle(0x16090, menu_screen_buffer + 0x16090, 96, 64);
                ++shop_car_frame;
                if (shop_car_frame > 63)
                    shop_car_frame = 0;
            }
            if (player_profiles[current_profile].car_model < 5)
                shop_selected_car = player_profiles[current_profile].car_model + 1;
            else
                shop_selected_car = 5;
            draw_purchased_car();
            shop_warning_frames = 310;
            present_menu_buffer();
            return;
        }
        draw_shop_left();
        present_menu_buffer();
        return;

    case 1:
        if (player_profiles[current_profile].engine_level <
                car_specifications[player_profiles[current_profile].car_model].engine_levels) {
            if (show_insufficient_funds(
                    car_specifications[player_profiles[current_profile].car_model]
                        .engine_prices[player_profiles[current_profile].engine_level]))
                return;
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            player_profiles[current_profile].money -=
                car_specifications[player_profiles[current_profile].car_model]
                    .engine_prices[player_profiles[current_profile].engine_level];
            player_profiles[current_profile].car_value +=
                car_specifications[player_profiles[current_profile].car_model]
                    .engine_prices[player_profiles[current_profile].engine_level];
            draw_installed_engine();
            ++player_profiles[current_profile].engine_level;
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
            return;
        }
        draw_shop_right();
        present_menu_buffer();
        return;

    case 2:
        if (player_profiles[current_profile].tire_level <
                car_specifications[player_profiles[current_profile].car_model].tire_levels) {
            if (show_insufficient_funds(
                    car_specifications[player_profiles[current_profile].car_model]
                        .tire_prices[player_profiles[current_profile].tire_level]))
                return;
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            player_profiles[current_profile].money -=
                car_specifications[player_profiles[current_profile].car_model]
                    .tire_prices[player_profiles[current_profile].tire_level];
            player_profiles[current_profile].car_value +=
                car_specifications[player_profiles[current_profile].car_model]
                    .tire_prices[player_profiles[current_profile].tire_level];
            draw_installed_tires();
            ++player_profiles[current_profile].tire_level;
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
            return;
        }
        draw_shop_tire_panel();
        present_menu_buffer();
        return;

    case 3:
        if (player_profiles[current_profile].armor_level <
                car_specifications[player_profiles[current_profile].car_model].armor_levels) {
            if (show_insufficient_funds(
                    car_specifications[player_profiles[current_profile].car_model]
                        .armor_prices[player_profiles[current_profile].armor_level]))
                return;
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            player_profiles[current_profile].money -=
                car_specifications[player_profiles[current_profile].car_model]
                    .armor_prices[player_profiles[current_profile].armor_level];
            player_profiles[current_profile].car_value +=
                car_specifications[player_profiles[current_profile].car_model]
                    .armor_prices[player_profiles[current_profile].armor_level];
            draw_installed_armor();
            ++player_profiles[current_profile].armor_level;
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
            return;
        }
        draw_shop_armor_panel();
        present_menu_buffer();
        return;

    case 4:
        if (player_profiles[current_profile].damage < 10 && discounted_repairs)
            repair = ((car_specifications[player_profiles[current_profile].car_model].repair_cost / 10)
                      * player_profiles[current_profile].damage) / 2;
        if (player_profiles[current_profile].damage >= 10 && discounted_repairs)
            repair = car_specifications[player_profiles[current_profile].car_model].repair_cost / 2;
        if (player_profiles[current_profile].damage < 10 && !discounted_repairs)
            repair = (car_specifications[player_profiles[current_profile].car_model].repair_cost / 10)
                     * player_profiles[current_profile].damage;
        if (player_profiles[current_profile].damage >= 10 && !discounted_repairs)
            repair = car_specifications[player_profiles[current_profile].car_model].repair_cost;
        if (player_profiles[current_profile].damage > 0) {
            if (show_insufficient_funds(repair))
                return;
            play_sound_effect(1, 31, 0, menu_sound_volume, sound_effect_pitches[32], MIXER_PAN_CENTER);
            if (player_profiles[current_profile].damage < 10)
                player_profiles[current_profile].damage = 0;
            else
                player_profiles[current_profile].damage -= 10;
            player_profiles[current_profile].money -= repair;
            player_profiles[current_profile].car_value += repair;
            draw_shop_profile();
            draw_shop_repair_panel();
            present_menu_buffer();
            return;
        }
        break;

    case 5:
        if (player_profiles[current_profile].damage == 100 && !discounted_repairs) {
            draw_menu_box(144, 114, 384, 119, 1);
            draw_menu_text("[Repair your car first.", 0x136aa);
            draw_menu_text("", 0x15eaa);
            draw_menu_text("What'cha gonna do with that pile of", 0x186aa);
            draw_menu_text("junk, carry it around? Let me spell", 0x1aeaa);
            draw_menu_text("this out for you: R-E-P-A-I-R.", 0x1d6aa);
            present_menu_buffer();
            play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
            return;
        }
        if (multiplayer_enabled) {
            result_race_class = 0;
            shop_market_available = prepare_market_item_prices();
            if (discounted_repairs && shop_market_available)
                run_market_menu();
            else {
                play_sound_effect(1, 24, 0, menu_sound_volume, race_confirm_pitch, MIXER_PAN_CENTER);
                run_race_sequence(signup_player_count);
            }
            race_menu_refresh_pending = 1;
            return;
        }
        shop_market_available = prepare_market_item_prices();
        if (discounted_repairs && shop_market_available) {
            run_market_menu();
            return;
        }
        play_sound_effect(1, 24, 0, menu_sound_volume, race_confirm_pitch, MIXER_PAN_CENTER);
        max_points = 0;
        for (i = 0; i < 20; ++i) {
            if (player_profiles[i].points > max_points && i != current_profile)
                max_points = player_profiles[i].points;
        }
        if (player_profiles[current_profile].points > max_points) {
            show_adversary_challenge();
            return;
        }
        run_singleplayer_signup();
        break;
    }
}

void pulse_shop_palette(void)
{
    int color;
    for (color = 16; color < 32; ++color)
        set_palette_bgr(
            (unsigned char)((fixed_multiply_rounded(backup_menu_palette[color][2],
                              (unsigned)shop_pulse_brightness << 16) + 32768) >> 16),
            (unsigned char)((fixed_multiply_rounded(backup_menu_palette[color][1],
                              (unsigned)shop_pulse_brightness << 16) + 32768) >> 16),
            (unsigned char)((fixed_multiply_rounded(backup_menu_palette[color][0],
                              (unsigned)shop_pulse_brightness << 16) + 32768) >> 16),
            (unsigned char)color);
    if (shop_pulse_brightness == 49)
        shop_pulse_dir = 1;
    if (shop_pulse_brightness == 100)
        shop_pulse_dir = 0;
    if (!shop_pulse_dir)
        shop_pulse_brightness -= 3;
    else
        shop_pulse_brightness += 3;
}

long get_free_memory(void)
{
    struct DpmiMemoryInfo memory;
    union REGS regs;
    struct SREGS segments;
    regs.x.eax = DPMI_GET_FREE_MEMORY_INFO;
    memset(&segments, 0, sizeof(segments));
    segments.es = FP_SEG(&memory);
    regs.x.edi = FP_OFF(&memory);
    int386x(INT_DPMI, &regs, &regs, &segments);
    return memory.largest_free_block;
}

void log_debug_separator(void)
{
    char line[32];
    FILE *stream;

    strcpy(line, "--------------------");
    stream = fopen("dr.log", "a");
    fwrite(line, 1, strlen(line), stream);
    fputc('\n', stream);
    fclose(stream);
}

void log_available_memory(void)
{
    char line[80];
    char number[80];
    FILE *stream;

    itoa(query_free_memory(), number, 10);
    strcpy(line, "Memory available: ");
    strcat(line, number);
    stream = fopen("dr.log", "a");
    fwrite(line, 1, strlen(line), stream);
    fputc('\n', stream);
    fclose(stream);
}


void show_centered_notice(const char *text)
{
    draw_menu_box(110, 210, 428, 90, 1);
    draw_bitmap_text(big_font_white, help_font_widths, text,
                     230 * 640 + 324 - measure_half_text(text));
    draw_bitmap_text(small_font_white, notice_font_widths, "Press any key to continue.",
                     271 * 640 + 208);
    present_menu_buffer();
    read_key();
    read_extended_key();
    while (!read_key()) {
        update_menu_frame();
    }
    key_f2_pressed = 0;
    key_f3_pressed = 0;
    read_key();
    read_extended_key();
}

int handle_quicksave_keys(void)
{
    char label[16];
    int slot, size, result, key;
    FILE *stream;

    result = 0;
    if (!multiplayer_enabled) {
        if (key_f2_pressed) {
            size = 2179;
            saved_game_buffer = allocate_memory(size);
            memset(saved_game_buffer, 0, size);
            key = rand() % 255;
            saved_game_buffer[0] = key;
            saved_game_buffer[1] = current_profile;
            saved_game_buffer[2] = discounted_repairs;
            saved_game_buffer[3] = game_difficulty;
            strcpy(label, "Quicksave Slot");
            result = 1;
            for (slot = 0; slot < strlen(label); ++slot)
                saved_game_buffer[slot + 4] = label[slot];
            memcpy(saved_game_buffer + 19, player_profiles, 20 * sizeof(*player_profiles));
            for (slot = 1; slot < size; ++slot) {
                saved_game_buffer[slot] -= (unsigned char)key;
                saved_game_buffer[slot] += (unsigned char)(slot * 17);
                rotate_byte_right(saved_game_buffer + slot, slot % 6);
            }
            stream = fopen("DR.SG7", "wb");
            fwrite(saved_game_buffer, size, 1, stream);
            fclose(stream);
            free_memory(saved_game_buffer);
        }
        if (key_f3_pressed) {
            result = 2;
            game_menu_ready = 0;
            player_is_leader = 0;
            saved_game_buffer = allocate_memory(2179);
            memset(saved_game_buffer, 0, 2179);
            stream = fopen("DR.SG7", "rb");
            if (stream) {
                fread(saved_game_buffer, 2179, 1, stream);
                fclose(stream);
                key = saved_game_buffer[0];
                for (slot = 1; slot < 2179; ++slot) {
                    rotate_byte_left(saved_game_buffer + slot, slot % 6);
                    saved_game_buffer[slot] -= (unsigned char)(slot * 17);
                    saved_game_buffer[slot] += key;
                }
                current_profile = saved_game_buffer[1];
                discounted_repairs = saved_game_buffer[2];
                game_difficulty = saved_game_buffer[3];
                memcpy(player_profiles, saved_game_buffer + 19, 20 * sizeof(*player_profiles));
                free_memory(saved_game_buffer);
                race_availability[0] = player_profiles[current_profile].market_items[0] != 8;
                race_availability[1] = player_profiles[current_profile].market_items[1] != 1;
                race_availability[2] = player_profiles[current_profile].market_items[2] != 1;
                if (player_profiles[current_profile].market_items[3] == 1)
                    race_availability[3] = 0;
                else
                    race_availability[3] = 1;
            } else {
                result = 3;
            }
        }
    }
    return result;
}

void tick_menu_palette(void)
{
    int color;
    float red, green, blue;
    if (keyboard_state[KEY_F12])
        capture_menu_screenshot();
    ++menu_palette_ticks;
    wait_for_tick();
    pulse_shop_palette();
    if (menu_palette_ticks % 70 == 1) {
        --menu_palette_selection;
        if (menu_palette_selection < 0)
            menu_palette_selection = 511;
        red = bg_copper_palette[menu_palette_selection * 3] * 0.015625;
        green = bg_copper_palette[menu_palette_selection * 3 + 1] * 0.015625;
        blue = bg_copper_palette[menu_palette_selection * 3 + 2] * 0.015625;
        for (color = 0; color < 32; ++color)
            set_palette_bgr((unsigned char)(blue * color), (unsigned char)(green * color),
                            (unsigned char)(red * color), (unsigned char)(color + 192));
    }
}

void update_menu_frame(void)
{
    unsigned char message[1024], player[11];
    int item;
    float red, green, blue;
    char *destination;
    const char *source;

    if (keyboard_state[KEY_F12])
        capture_menu_screenshot();
    ++menu_palette_ticks;
    wait_for_tick();
    pulse_shop_palette();
    if (menu_palette_ticks % 70 == 1) {
        --menu_palette_selection;
        if (menu_palette_selection < 0)
            menu_palette_selection = 511;
        red = bg_copper_palette[menu_palette_selection * 3] * 0.015625;
        green = bg_copper_palette[menu_palette_selection * 3 + 1] * 0.015625;
        blue = bg_copper_palette[menu_palette_selection * 3 + 2] * 0.015625;
        for (item = 0; item < 32; ++item)
            set_palette_bgr((unsigned char)(blue * item), (unsigned char)(green * item),
                            (unsigned char)(red * item), (unsigned char)(item + 192));
    }
    if (multiplayer_enabled) {
        reset_network_driver();
        if (read_network_message(message, 1)) {
            for (item = 0; item < 21; ++item) {
                strcpy(menu_text[item], menu_text[item + 1]);
                menu_item_states[item] = menu_item_states[item + 1];
            }
            strcpy(menu_text[21], (char *)message);
            menu_item_states[21] = 1;
            if (!menu_chat_active) {
                if (multiplayer_menu_idle == 1) {
                    draw_lower_menu_items();
                    present_lower_banks();
                }
            } else {
                if (multiplayer_menu_idle == 1) {
                    draw_short_menu_items();
                    present_menu_buffer();
                }
            }
        }
        if (read_network_message(message, 6)) {
            item = 0;
            destination = menu_text[0];
            source = destination + 150;
            for (; item < 21; ++item) {
                strcpy(destination, source);
                menu_item_states[item] = menu_item_states[item + 1];
                destination += 150;
                source += 150;
            }
            strcpy(menu_text[21], (char *)message);
            menu_item_states[21] = 0;
            if (!menu_chat_active) {
                if (multiplayer_menu_idle == 1) {
                    draw_lower_menu_items();
                    present_lower_banks();
                }
            } else {
                if (multiplayer_menu_idle == 1) {
                    draw_short_menu_items();
                    present_menu_buffer();
                }
            }
        }
        if (read_network_message(message, 7)) {
            saved_game_buffer = allocate_memory(100);
            strcpy((char *)saved_game_buffer, "-- ");
            strcat((char *)saved_game_buffer, player_profiles[current_profile].name);
            strcat((char *)saved_game_buffer, " is currently on Death Rally.");
            write_network_message(saved_game_buffer, 100, 8);
            free_memory(saved_game_buffer);
        }
        if (read_network_message(message, 20)) {
            item = 0;
            destination = menu_text[0];
            source = destination + 150;
            for (; item < 21; ++item) {
                strcpy(destination, source);
                menu_item_states[item] = menu_item_states[item + 1];
                destination += 150;
                source += 150;
            }
            strcpy(menu_text[21], (char *)message);
            menu_item_states[21] = 0;
            if (!menu_chat_active) {
                if (multiplayer_menu_idle == 1) {
                    draw_lower_menu_items();
                    present_lower_banks();
                }
            } else {
                if (multiplayer_menu_idle == 1) {
                    draw_short_menu_items();
                    present_menu_buffer();
                }
            }
            initialize_multiplayer_menu();
            current_profile = 19;
        }
        if (read_network_message(message, 9)) {
            item = 0;
            destination = menu_text[0];
            source = destination + 150;
            for (; item < 21; ++item) {
                strcpy(destination, source);
                menu_item_states[item] = menu_item_states[item + 1];
                destination += 150;
                source += 150;
            }
            strcpy(menu_text[21], (char *)message);
            menu_item_states[21] = 0;
            if (!menu_chat_active) {
                if (multiplayer_menu_idle == 1) {
                    draw_lower_menu_items();
                    present_lower_banks();
                }
            } else {
                if (multiplayer_menu_idle == 1) {
                    draw_short_menu_items();
                    present_menu_buffer();
                }
            }
            leave_multiplayer_menu(1);
        }
        if (read_network_message(player, 19)) {
            for (item = 0; item < 21; ++item) {
                strcpy(menu_text[item], menu_text[item + 1]);
                menu_item_states[item] = menu_item_states[item + 1];
            }
            strcpy(menu_text[21], "-- ");
            strcat(menu_text[21], player_profiles[player[0]].name);
            strcat(menu_text[21], " is waiting for you to join the next race.");
            menu_item_states[21] = 0;
            if (!menu_chat_active) {
                if (multiplayer_menu_idle == 1) {
                    draw_lower_menu_items();
                    present_lower_banks();
                }
            } else {
                if (multiplayer_menu_idle == 1) {
                    draw_short_menu_items();
                    present_menu_buffer();
                }
            }
        }
        if (network_io_mode == 3 || network_io_mode == 4) {
            if (!(uart_modem_status & 0x80)) {
                item = 0;
                destination = menu_text[0];
                source = destination + 150;
                for (; item < 21; ++item) {
                    strcpy(destination, source);
                    menu_item_states[item] = menu_item_states[item + 1];
                    destination += 150;
                    source += 150;
                }
                strcpy(menu_text[21], "-- Modem connection lost!");
                menu_item_states[21] = 0;
                if (!menu_chat_active) {
                    if (multiplayer_menu_idle == 1) {
                        draw_lower_menu_items();
                        present_lower_banks();
                    }
                } else {
                    if (multiplayer_menu_idle == 1) {
                        draw_short_menu_items();
                        present_menu_buffer();
                    }
                }
                leave_multiplayer_menu(0);
            }
        }
    }
}

void prepare_profile_menu_palette(void)
{
    int color, value;
    load_default_menu_palette();
    build_menu_palette_ramp(copper_palette[player_profiles[current_profile].car_color * 3],
                            copper_palette[player_profiles[current_profile].car_color * 3 + 1],
                            copper_palette[player_profiles[current_profile].car_color * 3 + 2]);
    build_shop_palette_ramp(copper_palette[player_profiles[current_profile].car_color * 3],
                            copper_palette[player_profiles[current_profile].car_color * 3 + 1],
                            copper_palette[player_profiles[current_profile].car_color * 3 + 2]);
    for (color = 0; color < 32; ++color) {
        value = bg_copper_palette[menu_palette_selection * 3] * 0.015625 * color;
        normalized_menu_palette[color + 192][0] = fixed_divide(value << 16, 100 << 16);
        value = bg_copper_palette[menu_palette_selection * 3 + 1] * 0.015625 * color;
        normalized_menu_palette[color + 192][1] = fixed_divide(value << 16, 100 << 16);
        value = bg_copper_palette[menu_palette_selection * 3 + 2] * 0.015625 * color;
        normalized_menu_palette[color + 192][2] = fixed_divide(value << 16, 100 << 16);
    }
    for (color = 16; color < 32; ++color) {
        value = (fixed_multiply_rounded(backup_menu_palette[color][0], shop_pulse_brightness << 16) + 32768) >> 16;
        normalized_menu_palette[color][0] = fixed_divide(value << 16, 100 << 16);
        value = (fixed_multiply_rounded(backup_menu_palette[color][1], shop_pulse_brightness << 16) + 32768) >> 16;
        normalized_menu_palette[color][1] = fixed_divide(value << 16, 100 << 16);
        value = (fixed_multiply_rounded(backup_menu_palette[color][2], shop_pulse_brightness << 16) + 32768) >> 16;
        normalized_menu_palette[color][2] = fixed_divide(value << 16, 100 << 16);
    }
}

void apply_menu_palette(void)
{
    int color;
    for (color = 0; color < 256; ++color)
        set_palette_bgr(
            (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], 100 << 16) + 32768) >> 16),
            (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], 100 << 16) + 32768) >> 16),
            (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], 100 << 16) + 32768) >> 16),
            (unsigned char)color);
}

void draw_shop_screen(void)
{
    if (!multiplayer_enabled)
        copy_menu_frame_pixels(menu_screen_buffer + 92 * 640, shop_header_active, 640, 16);
    else
        copy_menu_frame_pixels(menu_screen_buffer + 92 * 640, shop_header_inactive, 640, 16);
    draw_shop_profile();
    if (!menu_selection[0] && shop_action_state[0] != 3 &&
        shop_action_state[1] != 1 && shop_action_state[2] != 1 &&
        !shop_action_state[3] && !shop_action_state[4] &&
        player_profiles[current_profile].loan_races_left != 4)
        draw_menu_border(426, 243, 108, 114);
    draw_shop_left();
    draw_shop_right();
    draw_shop_tire_panel();
    draw_shop_armor_panel();
    draw_shop_repair_panel();
    draw_shop_continue_panel();
}

void reset_game_menu(void)
{
    menu_start_racing_enabled = 1;
    menu_continue_enabled = 0;
    menu_save_game_enabled = 0;
    strcpy(new_game_label, "Start A New Game");
    menu_load_game_enabled = 0;
    menu_selection[0] = menu_selection[1] = menu_selection[2] = menu_selection[3] = 0;
    strcpy(start_racing_label, "Start Racing");
    reset_menu_state();
    menu_return_state = 0;
    game_menu_ready = 1;
}

int get_repair_cost(void)
{
    int profile = current_profile;

    if (discounted_repairs) {
        return car_specifications[player_profiles[profile].car_model].repair_cost / 2;
    }
    return car_specifications[player_profiles[profile].car_model].repair_cost;
}
