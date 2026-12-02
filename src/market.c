#include "popup.h"
#include <stdlib.h>
#include <string.h>
#include "loans.h"
#include "profile.h"
#include "assets.h"
#include "blit.h"
#include "controls.h"
#include "drally.h"
#include "glyphs.h"
#include "fixed.h"
#include "network.h"
#include "palette.h"
#include "soundcfg.h"
#include "splitscreen.h"

char item_description_lines[5][6][40] = {
    {
        "[Mines", "",
        "Sow these seeds of destruction",
        "after a blind bend where headlight",
        "eyes are tire-smoke tired.", ""
    },
    {
        "[Spiked Bumpers", "",
        "Nothing wakes you up like an enemy",
        "car, closing in to give you",
        "a sharp kiss with spiked bumpers.", ""
    },
    {
        "[Rocket Fuel", "",
        "This nectar in the veins of your",
        "vehicle takes you right into",
        "orbit, real speedy like.", ""
    },
    {
        "[Sabotage", "",
        "Do you have bad luck always riding",
        "shotgun? Time for that golden",
        "racer boy to get some. Right?", ""
    },
    {
        "[No sabotage. No way.", "",
        "What? You crazy, man? Nobody",
        "touches the Adversary's auto-",
        "mobile and lives, nobody.", ""
    }
};

void show_item_description(int item)
{
    char (*lines)[40];

    draw_menu_box(144, 114, 384, 119, 1);
    lines = item_description_lines[item];
    DRAW_SHOP_ROWS(lines);
}

#define REPAIR_TEXT(first, second, third) { \
    "[Repair", "", first, second, third, "" \
}

char shop_popup_lines[16][6][40] = {
    {
        "[8 Mines loaded into your car", "",
        "Now those rival wheels will reap",
        "only burning engine death, and",
        "that road will be all yours.", ""
    },
    {
        "[Spiked bumpers installed", "",
        "Now you are saying: 'Stay back or",
        "you sorry, you dead.' Now that's",
        "the attitude.", ""
    },
    {
        "[Rocket Fuel bought", "",
        "Warning! We're talking 'bout a",
        "backdraft barbecue party here.",
        "[Using the fuel causes damage!{", ""
    },
    {
        "[Sabotage in progress", "",
        "Sweet deal. Now your arch-racing-",
        "rival will tailslide down that",
        "vile road to wreckhood oblivion.", ""
    },
    {
        "[Repair", "",
        "This used to be a car, huh? Carry",
        "the rest of it in here & we'll see",
        "what can be done.", ""
    },
    REPAIR_TEXT("Sorry, this vehicle is gone for",
                "good... Just kidding. Medic, fast!",
                "We've got a driver in shock."),
    REPAIR_TEXT("Don't tell me. You parked your car",
                "in a nuclear test zone? These",
                "holes need some gum, start chewing."),
    REPAIR_TEXT("Who helped you tow this piece of",
                "junk over the finish line? No",
                "sweat, this can be fixed."),
    REPAIR_TEXT("So. Your car's sorry ass got blown",
                "clean off. Acme glue will fix your",
                "mishap-ridden day at the races."),
    REPAIR_TEXT("As Mr. Nukem sometimes puts it:",
                "'Uh-oh, that's gotta hurt.' This",
                "calls for a screwdriver & aspirin."),
    REPAIR_TEXT("Your conveyance's methylated",
                "spirit receptacle has developed a",
                "chronic hernia, or something..."),
    REPAIR_TEXT("This is no time to rest in pieces.",
                "The race awaits! She'll be back on",
                "her wheels in no time."),
    REPAIR_TEXT("Take five, driver. A straight &",
                "simple sledgehammer job here.",
                "These percussions, gotta love 'em."),
    REPAIR_TEXT("Nothing a fresh paint-job can't",
                "fix. You'll be back on the track",
                "in a pit-stop minute."),
    REPAIR_TEXT("Got your wax coat scratched? Want",
                "to be your shining best? Hey, what-",
                "ever lights up your dashboard."),
    REPAIR_TEXT("Perfect is perfect. What ain't",
                "broken, can't be fixed. Come back",
                "after you've taken in some.")
};

void show_item_purchase(int item)
{
    char (*lines)[40];

    draw_menu_box(144, 114, 384, 119, 1);
    lines = shop_popup_lines[item];
    DRAW_SHOP_ROWS(lines);
}

char out_of_stock_lines[6][40] = {
    "[OUT OF STOCK",
    "",
    "Sorry, no can do. That's out of",
    "stock. Hold your horse(power)s",
    "till after the next race.",
    ""
};

void show_out_of_stock(void)
{
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(out_of_stock_lines);
}

char held_item_lines[6][40] = {
    "[HELD FROM THIS RACE",
    "",
    "This item is always available in the",
    "full version. Register now to get all",
    "the dirty stuff in every race.",
    ""
};

void show_held_item(void)
{
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(held_item_lines);
}

void show_loan_offer(void)
{
    char text[80], amount[16];
    unsigned char tier;

    draw_menu_box(144, 114, 384, 119, 1);
    tier = 5 - player_profiles[current_profile].car_model;
    if (player_profiles[current_profile].car_model == 0)
        tier = 4;
    if (player_profiles[current_profile].loan_races_left == -1) {
        DRAW_SHOP_ROWS(loan_offer_lines[tier]);
    } else {
        strcpy(text, loan_repayment_due_lines[0]);
        if (player_profiles[current_profile].loan_tier == 0)
            itoa((player_profiles[current_profile].loan_races_left - 1) / 3.0 * 6000.0 + 12000.0, amount, 10);
        if (player_profiles[current_profile].loan_tier == 1)
            itoa((player_profiles[current_profile].loan_races_left - 1) / 3.0 * 4500.0 + 9000.0, amount, 10);
        if (player_profiles[current_profile].loan_tier == 2)
            itoa((player_profiles[current_profile].loan_races_left - 1) / 3.0 * 3000.0 + 6000.0, amount, 10);
        if (player_profiles[current_profile].loan_tier == 3)
            itoa((player_profiles[current_profile].loan_races_left - 1) / 3.0 * 1500.0 + 3000.0, amount, 10);
        if (player_profiles[current_profile].loan_tier == 4)
            itoa((player_profiles[current_profile].loan_races_left - 1) / 3.0 * 750.0 + 1500.0, amount, 10);
        strcat(text, amount);
        strcat(text, ".");
        draw_menu_text(text, 124 * 640 + 170);
        draw_menu_text(loan_repayment_due_lines[1], 140 * 640 + 170);
        draw_menu_text(loan_repayment_due_lines[2], 156 * 640 + 170);
        draw_menu_text(loan_repayment_due_lines[3], 172 * 640 + 170);
        draw_menu_text(loan_repayment_due_lines[4], 188 * 640 + 170);
        draw_menu_text(loan_repayment_due_lines[5], 204 * 640 + 170);
    }
}

char loan_denied_lines[6][40] = {
    "[Loan denied, Vagabond driver.",
    "",
    "This is a business, not a charity.",
    "We don't invest in unproven wild",
    "cards. So buzz off, bug.",
    ""
};

void show_loan_denied(void)
{
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(loan_denied_lines);
}

char loan_paid_lines[6][40] = {
    "[Loan paid back.",
    "",
    "It's all here. I knew right from",
    "the start that I could trust you.",
    "Let's do this again anytime.",
    ""
};

void show_loan_paid(void)
{
    draw_menu_box(144, 114, 384, 119, 1);
    DRAW_SHOP_ROWS(loan_paid_lines);
}

void draw_market_right(void)
{
    char text[2][20];
    unsigned char *destination, *source;
    if (race_availability[0] == 1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 0 * 104;
        source = market_items_graphic + 0 * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_item_description(0);
        itoa(market_item_prices[0], text[1 - 1], 10);
        strcpy(text[1], "$");
        strcat(text[1], text[1 - 1]);
        draw_price_text(text[1],
                        center_market_price(text[1]) + 335 * 640 + 16 + 0 * 104);
    }
    if (race_availability[0] == 0) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 0 * 104;
        source = market_items_graphic + (8 + 0) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
            show_out_of_stock();
    }
    if (race_availability[0] == -1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 0 * 104;
        source = market_items_graphic + (4 + 0) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_held_item();
    }
}

void draw_market_item_1(void)
{
    char text[2][20];
    unsigned char *destination, *source;
    if (race_availability[1] == 1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 1 * 104;
        source = market_items_graphic + 1 * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_item_description(1);
        itoa(market_item_prices[1], text[1 - 1], 10);
        strcpy(text[1], "$");
        strcat(text[1], text[1 - 1]);
        draw_price_text(text[1],
                        center_market_price(text[1]) + 335 * 640 + 16 + 1 * 104);
    }
    if (race_availability[1] == 0) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 1 * 104;
        source = market_items_graphic + (8 + 1) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
            show_out_of_stock();
    }
    if (race_availability[1] == -1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 1 * 104;
        source = market_items_graphic + (4 + 1) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_held_item();
    }
}

void draw_market_item_2(void)
{
    char text[2][20];
    unsigned char *destination, *source;
    if (race_availability[2] == 1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 2 * 104;
        source = market_items_graphic + 2 * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_item_description(2);
        itoa(market_item_prices[2], text[1 - 1], 10);
        strcpy(text[1], "$");
        strcat(text[1], text[1 - 1]);
        draw_price_text(text[1],
                        center_market_price(text[1]) + 335 * 640 + 16 + 2 * 104);
    }
    if (race_availability[2] == 0) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 2 * 104;
        source = market_items_graphic + (8 + 2) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
            show_out_of_stock();
    }
    if (race_availability[2] == -1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 2 * 104;
        source = market_items_graphic + (4 + 2) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_held_item();
    }
}

void draw_market_item_3(void)
{
    char text[2][20];
    unsigned char *destination, *source;
    int maximum = 0, player;
    for (player = 0; player < 20; ++player)
        if (maximum < player_profiles[player].points && player != current_profile)
            maximum = player_profiles[player].points;
    if (race_availability[3] == 1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 3 * 104;
        source = market_items_graphic + 3 * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_item_description(3);
        itoa(market_item_prices[3], text[1 - 0], 10);
        strcpy(text[0], "$");
        strcat(text[0], text[1 - 0]);
        draw_price_text(text[0],
                        center_market_price(text[0]) + 335 * 640 + 16 + 3 * 104);
    }
    if (race_availability[3] == 0) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 3 * 104;
        source = market_items_graphic + (8 + 3) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        if (!multiplayer_enabled && maximum < player_profiles[current_profile].points) {
            draw_menu_box(144, 114, 384, 119, 1);
            DRAW_SHOP_ROWS(item_description_lines[4]);
        } else {
            show_out_of_stock();
        }
    }
    if (race_availability[3] == -1) {
        destination = menu_screen_buffer + 253 * 640 + 16 + 3 * 104;
        source = market_items_graphic + (4 + 3) * 96 * 96;
        copy_menu_frame_words(destination, source, 96, 96);
        show_held_item();
    }
}

char help_lines[6][40] = {
    "[CONTINUE",
    "",
    "Exit the Underground Market and",
    "enter the Race Sign-Up.",
    "",
    "Press [Esc{ for previous menu"
};
void draw_market_continue_help(void)
{
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 432, continue_slot_base, 96, 96);
    draw_menu_box(144, 114, 384, 119, 1);
    format_press_action_prompt(help_lines[5], sizeof(help_lines[5]),
                               "Press [", INPUT_ACTION_BACK, "Esc", "{ for previous menu");
    DRAW_SHOP_ROWS(help_lines);
    draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic, market_continue_frame_sizes);
}

void focus_market_left(void)
{
    switch (market_focus) {
    case 1 - 0:
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
        market_focus = 0;
        draw_market_left();
        restore_menu_border(10, 243, 108, 114);
        draw_menu_border(10, 115, 108, 114);
        present_menu_buffer();
        break;
    }
}

void focus_market_right(void)
{
    switch (market_focus) {
    case 1 - 1:
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
        market_focus = 1;
        draw_market_right();
        restore_menu_border(10, 115, 108, 114);
        draw_menu_border(10, 243, 108, 114);
        present_menu_buffer();
        break;
    }
}

void move_market_selection_left(void)
{
    if (market_focus > 0)
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
    switch (market_focus) {
    case 1:
        do { market_focus = 0; draw_market_left(); restore_menu_border(10, 243, 108, 114); draw_menu_border(10, 115, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 2:
        do { market_focus = 1; draw_market_right(); restore_menu_border(114, 243, 108, 114); draw_menu_border(10, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 3:
        do { market_focus = 2; draw_market_item_1(); restore_menu_border(218, 243, 108, 114); draw_menu_border(114, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 4:
        do { market_focus = 3; draw_market_item_2(); restore_menu_border(322, 243, 108, 114); draw_menu_border(218, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 5:
        do { market_focus = 4; draw_market_item_3(); restore_menu_border(426, 243, 108, 114); draw_menu_border(322, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    }
}

void move_market_selection_right(void)
{
    if (market_focus < 5)
        play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
    switch (market_focus) {
    case 1:
        do { market_focus = 2; draw_market_item_1(); restore_menu_border(10, 243, 108, 114); draw_menu_border(114, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 2:
        do { market_focus = 3; draw_market_item_2(); restore_menu_border(114, 243, 108, 114); draw_menu_border(218, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 3:
        do { market_focus = 4; draw_market_item_3(); restore_menu_border(218, 243, 108, 114); draw_menu_border(322, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    case 4:
        do { market_focus = 5; draw_market_continue_help(); restore_menu_border(322, 243, 108, 114); draw_menu_border(426, 243, 108, 114); present_menu_buffer(); } while (0);
        break;
    }
}

void handle_market_action(void)
{
    unsigned char tier, unable, player;
    int repayment, maximum;

    tier = 5 - player_profiles[current_profile].car_model;
    if (player_profiles[current_profile].car_model == 0)
        tier = 4;
    switch (market_focus) {
    case 0:
        if (player_profiles[current_profile].loan_races_left == -1 &&
                player_profiles[current_profile].car_model != 0) {
            play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
            player_profiles[current_profile].loan_races_left = 1;
            player_profiles[current_profile].loan_tier = tier;
            if (tier == 0) player_profiles[current_profile].money += 12000;
            if (tier == 1) player_profiles[current_profile].money += 9000;
            if (tier == 2) player_profiles[current_profile].money += 6000;
            if (tier == 3) player_profiles[current_profile].money += 3000;
            if (tier == 4) player_profiles[current_profile].money += 1500;
            show_loan_granted();
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
            break;
        }
        if (player_profiles[current_profile].loan_races_left == -1 &&
                player_profiles[current_profile].car_model == 0) {
            play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
            shop_warning_frames = 310;
            show_loan_denied();
            present_menu_buffer();
        }
        if (player_profiles[current_profile].loan_races_left != -1) {
            unable = 0;
            if (player_profiles[current_profile].loan_tier == 0)
                repayment = (player_profiles[current_profile].loan_races_left - 1) / 3.0 * 6000.0 + 12000.0;
            if (player_profiles[current_profile].loan_tier == 1)
                repayment = (player_profiles[current_profile].loan_races_left - 1) / 3.0 * 4500.0 + 9000.0;
            if (player_profiles[current_profile].loan_tier == 2)
                repayment = (player_profiles[current_profile].loan_races_left - 1) / 3.0 * 3000.0 + 6000.0;
            if (player_profiles[current_profile].loan_tier == 3)
                repayment = (player_profiles[current_profile].loan_races_left - 1) / 3.0 * 1500.0 + 3000.0;
            if (player_profiles[current_profile].loan_tier == 4)
                repayment = (player_profiles[current_profile].loan_races_left - 1) / 3.0 * 750.0 + 1500.0;
            if (player_profiles[current_profile].money < repayment)
                unable = 1;
            if (!unable) {
                play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
                player_profiles[current_profile].money -= repayment;
                player_profiles[current_profile].loan_races_left = -1;
                player_profiles[current_profile].loan_tier = -1;
                shop_warning_frames = 310;
                show_loan_paid();
                draw_shop_profile();
                present_menu_buffer();
            } else {
                play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
            }
        }
        break;
    case 1:
        if (race_availability[0] != 1 || show_insufficient_funds(market_item_prices[0])) {
            play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
        } else {
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            race_availability[0] = 0;
            player_profiles[current_profile].money -= market_item_prices[0];
            draw_market_right();
            player_profiles[current_profile].market_items[0] = 8;
            show_item_purchase(0);
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
        }
        break;
    case 2:
        if (race_availability[1] != 1 || show_insufficient_funds(market_item_prices[1])) {
            play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
        } else {
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            race_availability[1] = 0;
            player_profiles[current_profile].money -= market_item_prices[1];
            draw_market_item_1();
            player_profiles[current_profile].market_items[1] = 1;
            show_item_purchase(1);
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
        }
        break;
    case 3:
        if (race_availability[2] != 1 || show_insufficient_funds(market_item_prices[2])) {
            play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
        } else {
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            race_availability[2] = 0;
            player_profiles[current_profile].money -= market_item_prices[2];
            draw_market_item_2();
            player_profiles[current_profile].market_items[2] = 1;
            show_item_purchase(2);
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
        }
        break;
    case 4:
        if (race_availability[3] != 1 || show_insufficient_funds(market_item_prices[3])) {
            play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
        } else {
            play_sound_effect(1, 28, 0, menu_sound_volume, market_purchase_pitch, MIXER_PAN_CENTER);
            race_availability[3] = 0;
            player_profiles[current_profile].money -= market_item_prices[3];
            draw_market_item_3();
            player_profiles[current_profile].market_items[3] = 1;
            show_item_purchase(3);
            shop_warning_frames = 310;
            draw_shop_profile();
            present_menu_buffer();
        }
        break;
    case 5:
        if (player_profiles[current_profile].damage == 100) {
            draw_menu_box(144, 114, 384, 119, 1);
            draw_menu_text("[Repair your car first.", 79530);
            draw_menu_text("", 89770);
            draw_menu_text("What'cha gonna do with that pile of", 100010);
            draw_menu_text("junk, carry it around? Let me spell", 110250);
            draw_menu_text("this to you: R-E-P-A-I-R.", 120490);
            present_menu_buffer();
            play_sound_effect(2, 23, 0, menu_sound_volume, message_sound_pitch, MIXER_PAN_CENTER);
        } else {
            play_sound_effect(1, 24, 0, menu_sound_volume, race_confirm_pitch, MIXER_PAN_CENTER);
            if (multiplayer_enabled) {
                if (split_screen_active)
                    split_screen_shop_turn_done = 1;
                else
                    run_race_sequence(signup_player_count);
            } else {
                maximum = 0;
                for (player = 0; player < 20; ++player)
                    if (maximum < player_profiles[player].points && player != current_profile)
                        maximum = player_profiles[player].points;
                if (maximum < player_profiles[current_profile].points)
                    show_adversary_challenge();
                else
                    run_singleplayer_signup();
            }
            market_focus = 4;
            race_menu_refresh_pending = 1;
        }
        break;
    }
}

void prepare_race_availability(void)
{
    int index;
    int highest;

    for (index = 0; index < 4; ++index) {
        race_availability[index] = 1;
    }
    if (multiplayer_enabled) {
        for (index = 0; index < 4; ++index) {
            race_availability[index] = 1;
        }
        race_availability[3] = 0;
    }
    highest = 0;
    for (index = 0; index < 20; ++index) {
        if (highest < player_profiles[index].points && index != current_profile) {
            highest = player_profiles[index].points;
        }
    }
    if (!multiplayer_enabled && highest < player_profiles[current_profile].points) {
        race_availability[3] = 0;
    } else {
        race_availability[3] = 1;
    }
    if (multiplayer_enabled) {
        race_availability[3] = 0;
    }
}

void draw_market_screen(void)
{
    memcpy(menu_screen_buffer + 92 * 640, menu_background + 92 * 640, 271 * 640);
    if (!multiplayer_enabled)
        copy_menu_frame_pixels(menu_screen_buffer + 92 * 640, market_header_active, 640, 16);
    else
        copy_menu_frame_pixels(menu_screen_buffer + 92 * 640, market_header_inactive, 640, 16);
    draw_shop_profile();
    copy_menu_frame_words(menu_screen_buffer + 125 * 640 + 16, market_dealer_graphic, 96, 96);
    copy_menu_frame_words(menu_screen_buffer + 253 * 640 + 432, continue_slot_base, 96, 96);
    draw_market_right();
    draw_market_item_1();
    draw_market_item_2();
    draw_market_item_3();
    draw_market_continue_help();
}

void run_market_menu(void)
{
    int done, color, level, result, highest_points;
    int prev_input_method, prev_gamepad_type;
    unsigned char key;

    highest_points = 0;
    for (color = 0; color < 20; ++color) {
        if (highest_points < player_profiles[color].points && color != current_profile)
            highest_points = player_profiles[color].points;
    }
    if (!multiplayer_enabled && highest_points < player_profiles[current_profile].points)
        race_offer_enabled = 0;
    prepare_profile_menu_palette();
    for (level = 50; level >= 0; --level) {
        wait_for_tick();
        set_master_gain(level * 2 * 655);
        if (level % 2) {
            draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic,
                            market_continue_frame_sizes);
            present_menu_rectangle(269 * 640 + 432,
                                   menu_screen_buffer + 269 * 640 + 432, 96, 64);
            if (++shop_continue_frame > 22)
                shop_continue_frame = 0;
        }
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
    saved_menu_music_position = get_music_position() & 0xff00;
    set_music_position(0x3100);
    market_focus = 5;
    draw_market_screen();
    draw_lower_menu_items();
    if (!menu_selection[1])
        draw_menu_border(426, 243, 108, 114);
    if (menu_selection[1])
        show_market_help();
    present_menu_buffer();
    prepare_profile_menu_palette();
    for (level = 0; level < 50; ++level) {
        wait_for_tick();
        set_master_gain(level * 2 * 655);
        if (level % 2 && !menu_selection[1]) {
            draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic,
                            market_continue_frame_sizes);
            present_menu_rectangle(269 * 640 + 432,
                                   menu_screen_buffer + 269 * 640 + 432, 96, 64);
            if (++shop_continue_frame > 22)
                shop_continue_frame = 0;
        }
        if (level % 2 && menu_selection[1])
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
    if (menu_selection[1]) {
        wait_for_confirmation();
        menu_selection[1] = 0;
        draw_market_screen();
        draw_menu_border(426, 243, 108, 114);
        present_menu_buffer();
    }
    done = 0;
    prev_input_method = (int)platform_input_get_last_method();
    prev_gamepad_type = (int)platform_input_get_gamepad_type();
    while (!done) {
        if (race_menu_refresh_pending)
            break;
        update_menu_frame();
        update_menu_frame();
        if (split_screen_active) {
            int disc = split_screen_check_controller_disconnect_menu(current_profile);
            if (disc == 2 || split_screen_shop_turn_done)
                break;
        }
        if (shop_warning_frames > 0)
            --shop_warning_frames;
        switch (market_focus) {
        case 0:
            if (shop_warning_frames == 1) {
                draw_market_left();
                present_menu_buffer();
            }
            break;
        case 1:
            if (shop_warning_frames == 1) {
                draw_market_right();
                present_menu_buffer();
            }
            break;
        case 2:
            if (shop_warning_frames == 1) {
                draw_market_item_1();
                present_menu_buffer();
            }
            break;
        case 3:
            if (shop_warning_frames == 1) {
                draw_market_item_2();
                present_menu_buffer();
            }
            break;
        case 4:
            if (shop_warning_frames == 1) {
                draw_market_item_3();
                present_menu_buffer();
            }
            break;
        case 5:
            draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic,
                            market_continue_frame_sizes);
            present_menu_rectangle(269 * 640 + 432,
                                   menu_screen_buffer + 269 * 640 + 432, 96, 64);
            if (++shop_continue_frame > 22)
                shop_continue_frame = 0;
            break;
        }
        key = read_key();
        if ((int)platform_input_get_last_method() != prev_input_method ||
            (int)platform_input_get_gamepad_type() != prev_gamepad_type) {
            prev_input_method = (int)platform_input_get_last_method();
            prev_gamepad_type = (int)platform_input_get_gamepad_type();
            draw_lower_menu_items();
            present_lower_banks();
            if (market_focus == 5) {
                draw_market_continue_help();
                present_menu_rectangle(114 * 640 + 144, menu_screen_buffer + 114 * 640 + 144, 384, 119);
            }
        }
        switch (key) {
        case KEY_F1:
            if (multiplayer_enabled)
                show_menu_chat();
            break;
        case KEY_KP_UP:
        case KEY_UP:
            focus_market_left();
            break;
        case KEY_KP_DOWN:
        case KEY_DOWN:
            focus_market_right();
            break;
        case KEY_KP_LEFT:
        case KEY_LEFT:
            move_market_selection_left();
            break;
        case KEY_KP_RIGHT:
        case KEY_RIGHT:
            move_market_selection_right();
            break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
            handle_market_action();
            break;
        case KEY_ESC:
            menu_music_resume_pending = 1;
            done = -1;
            break;
        }
        result = handle_quicksave_keys();
        if (result > 0) {
            memcpy(menu_screen_buffer + 96 * 640, menu_background + 96 * 640, 267 * 640);
            draw_market_screen();
            prepare_profile_menu_palette();
            for (color = 32; color < 256; ++color)
                set_palette_bgr(
                    (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 2], 100 << 16) + 32768) >> 16),
                    (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 1], 100 << 16) + 32768) >> 16),
                    (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 0], 100 << 16) + 32768) >> 16),
                    (unsigned char)color);
            restore_menu_border(426, 243, 108, 114);
            restore_menu_border(10, 115, 108, 114);
            restore_menu_border(10, 243, 108, 114);
            restore_menu_border(114, 243, 108, 114);
            restore_menu_border(218, 243, 108, 114);
            restore_menu_border(322, 243, 108, 114);
            if (market_focus == 0) {
                draw_menu_border(10, 115, 108, 114);
                draw_market_left();
            }
            if (market_focus == 1) {
                draw_menu_border(10, 243, 108, 114);
                draw_market_right();
            }
            if (market_focus == 2) {
                draw_menu_border(114, 243, 108, 114);
                draw_market_item_1();
            }
            if (market_focus == 3) {
                draw_menu_border(218, 243, 108, 114);
                draw_market_item_2();
            }
            if (market_focus == 4) {
                draw_menu_border(322, 243, 108, 114);
                draw_market_item_3();
            }
            if (market_focus == 5) {
                draw_menu_border(426, 243, 108, 114);
                draw_market_continue_help();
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
    race_menu_refresh_pending = 1;
    if (network_menu_ready)
        multiplayer_menu_audio_active = 1;
    if (split_screen_active && split_screen_shop_turn_done)
        set_music_position(saved_menu_music_position);
    if (!network_menu_ready && !racing_menu_exit &&
        !(split_screen_active && split_screen_shop_turn_done)) {
        prepare_profile_menu_palette();
        for (level = 50; level >= 0; --level) {
            wait_for_tick();
            if (level % 2 && market_focus == 5 && done == -1) {
                draw_menu_frame(432, 269, shop_continue_frame, continue_anim_graphic,
                                market_continue_frame_sizes);
                present_menu_rectangle(269 * 640 + 432,
                                       menu_screen_buffer + 269 * 640 + 432, 96, 64);
                if (++shop_continue_frame > 22)
                    shop_continue_frame = 0;
            }
            if (done == -1)
                set_master_gain(level * 2 * 655);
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
    }
}
