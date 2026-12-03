#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "drally.h"
#include "glyphs.h"
#include "controls.h"
#include "network.h"
#include "profile.h"
#include "palette.h"
#include "cfgdefs.h"
#include "fixed.h"
#include "soundcfg.h"
#include "net_udp.h"
#include "net_upnp.h"
#include "splitscreen.h"

static void set_menu_idle_labels(void)
{
    strcpy(menu_labels[2][0], "Local Game");
    strcpy(menu_labels[2][1], "Host Game");
    strcpy(menu_labels[2][2], "Join LAN Game");
    strcpy(menu_labels[2][3], "Join By IP");
    strcpy(menu_labels[2][4], "Previous Menu");
    menu_item_enabled[2][0] = 1;
    menu_item_enabled[2][1] = 1;
    menu_item_enabled[2][2] = 1;
    menu_item_enabled[2][3] = 1;
    menu_item_enabled[2][4] = 1;
    menu_item_enabled[0][0] = 1;
}

static void set_menu_active_game_labels(void)
{
    strcpy(menu_labels[2][0], "Continue Current Game");
    strcpy(menu_labels[2][1], "Abort Current Game");
    strcpy(menu_labels[2][2], "Join LAN Game");
    strcpy(menu_labels[2][3], "Join By IP");
    strcpy(menu_labels[2][4], "Previous Menu");
    menu_item_enabled[2][0] = 1;
    menu_item_enabled[2][1] = 1;
    menu_item_enabled[2][2] = 0;
    menu_item_enabled[2][3] = 0;
    menu_item_enabled[2][4] = 1;
    menu_item_enabled[0][0] = 0;
    menu_layouts[2].selection = 0;
}

static int ensure_driver_profile(void)
{
    current_profile = 19;
    if (!player_profiles[19].name[0]) {
        if (!configure_new_game(0))
            return 0;
    }
    return 1;
}

static void show_notice_dialog(const char *line1, const char *line2)
{
    char prompt[80];
    int key;

    memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(130, 175, 380, 96, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, line1, 192 * 640 + 150);
    if (line2 && line2[0])
        draw_bitmap_text(small_font_yellow, notice_font_widths, line2, 212 * 640 + 150);
    snprintf(prompt, sizeof(prompt), "Press %s to continue...",
             input_inline_glyph(INPUT_ACTION_CONFIRM, "any key"));
    draw_bitmap_text(small_font_yellow, notice_font_widths, prompt, 240 * 640 + 150);
    present_menu_buffer();

    read_key();
    read_extended_key();
    for (;;) {
        update_menu_frame();
        key = read_key();
        if (key != 0)
            break;
    }
}

void show_connection_error(int code)
{
    (void)code;
    show_notice_dialog("Network connection failed!",
                       "Check address/port and try again.");
}

static int prompt_host_address(char *out_host, size_t out_size)
{
    char buf[64];
    int ok;

    strncpy(buf, net_udp_get_last_host(), sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = '\0';

    memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(95, 250, 450, 90, 1);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "Enter host IP address (or host:port):", 264 * 640 + 115);
    present_menu_buffer();

    ok = edit_save_label(buf, 115, 290, input_printable_characters,
                         32, 400, 1, 1, 0);
    if (!ok || !buf[0])
        return 0;

    strncpy(out_host, buf, out_size - 1);
    out_host[out_size - 1] = '\0';
    return 1;
}

void configure_multiplayer_game(int choice)
{
    char money_text[10];

    while (choice != -1) {
        memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
        if (discounted_repairs)
            strcpy(menu_labels[4][2], "Weapons On");
        else
            strcpy(menu_labels[4][2], "Weapons Off");
        if (net_upnp_is_enabled())
            strcpy(menu_labels[4][3], "UPnP On");
        else
            strcpy(menu_labels[4][3], "UPnP Off");
        draw_menu_section(0, 0);
        draw_menu_section(2, 0);
        draw_menu_section(4, 1);
        if (!racing_menu_reveal_pending)
            present_menu_buffer();
        else {
            menu_screen_buffer = menu_primary_buffer;
            wipe_menu_background();
            present_title_buffer();
            racing_menu_reveal_pending = 0;
        }
        choice = select_menu_item(4);
        switch (choice) {
        case 0:
            choose_multiplayer_tracks();
            racing_menu_reveal_pending = 1;
            break;
        case 1:
            draw_menu_section(4, 0);
            draw_menu_box(105, 270, 430, 79, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Enter the sum available to each player?", 282 * 640 + 130);
            draw_bitmap_text(big_font_yellow, help_font_widths, "$", 298 * 640 + 130);
            present_title_buffer();
            itoa(starting_money, money_text, 10);
            edit_save_label(money_text, 150, 298, input_decimal_characters,
                            5, 150, 1, 1, 0);
            starting_money = atoi(money_text);
            while (starting_money < 100) {
                draw_menu_box(105, 270, 430, 79, 1);
                draw_bitmap_text(small_font_white, notice_font_widths,
                                 "Enter the sum available to each player?", 282 * 640 + 130);
                draw_bitmap_text(big_font_yellow, help_font_widths, "$", 298 * 640 + 130);
                present_title_buffer();
                starting_money = 100;
                itoa(starting_money, money_text, 10);
                edit_save_label(money_text, 150, 298, input_decimal_characters,
                                5, 150, 1, 1, 0);
                starting_money = atoi(money_text);
            }
            break;
        case 2:
            if (discounted_repairs) {
                discounted_repairs = 0;
                strcpy(menu_labels[4][2], "Weapons Off");
            } else {
                discounted_repairs = 1;
                strcpy(menu_labels[4][2], "Weapons On");
            }
            break;
        case 3:
            net_upnp_set_enabled(!net_upnp_is_enabled());
            if (net_upnp_is_enabled())
                strcpy(menu_labels[4][3], "UPnP On");
            else
                strcpy(menu_labels[4][3], "UPnP Off");
            save_configuration();
            break;
        case 4:
            if (net_upnp_is_enabled())
                net_upnp_start(net_udp_get_port());
            if (host_network_game())
                choice = -1;
            else
                net_upnp_stop();
            break;
        case 5:
            menu_layouts[4].selection = 0;
            choice = -1;
            break;
        }
    }
}

void initialize_multiplayer_game(int money)
{
    unsigned char *destinations[4];
    int item, status;

    set_menu_active_game_labels();
    prepare_race_availability();
    reset_network_buffers();
    status = 0;
    item = 0;
    do {
        update_menu_frame();
        update_menu_frame();
        if (item % 10 == 1)
            status = poll_network_sync(4, signup_player_count);
        ++item;
    } while (status != 255);

    network_profile_index = configure_network_players(0, 0);
    if (network_profile_index != current_profile)
        memcpy(&player_profiles[network_profile_index], &player_profiles[current_profile],
               sizeof(struct PlayerProfile));
    current_profile = network_profile_index;
    network_track_index = 0;
    menu_cancel_requested = 0;
    shop_action_state[0] = 0;
    shop_action_state[1] = 0;
    shop_action_state[2] = 0;
    player_profiles[current_profile].money = money;
    player_profiles[current_profile].rank = 1;
    player_profiles[current_profile].points = 0;
    player_profiles[current_profile].damage = 0;
    player_profiles[current_profile].engine_level = 0;
    player_profiles[current_profile].tire_level = 0;
    player_profiles[current_profile].armor_level = 0;
    player_profiles[current_profile].car_model = 0;
    player_profiles[current_profile].car_value =
        car_specifications[player_profiles[current_profile].car_model].purchase_price;

    for (item = 0; item < 4; ++item)
        race_network_order[item] = item;

    destinations[0] = (unsigned char *)&player_profiles[0];
    destinations[1] = (unsigned char *)&player_profiles[1];
    destinations[2] = (unsigned char *)&player_profiles[2];
    destinations[3] = (unsigned char *)&player_profiles[3];

    reset_network_buffers();
    item = 0;
    status = 0;
    do {
        update_menu_frame();
        update_menu_frame();
        if (item % 10 == 1)
            status = poll_network_sync_ex(1, signup_player_count,
                                          &player_profiles[current_profile],
                                          sizeof(struct PlayerProfile));
        ++item;
    } while (status != 255);
    configure_network_players(sizeof(struct PlayerProfile), destinations);

    for (item = 0; item < 21; ++item) {
        strcpy(menu_text[item], menu_text[item + 1]);
        menu_item_states[item] = menu_item_states[item + 1];
    }
    strcpy(menu_text[21], "-- Prepare for the first track, ");
    strcat(strcat(menu_text[21], track_names[selected_tracks[network_track_index]]), ".");
    menu_item_states[21] = 0;
    draw_lower_menu_items();
    present_lower_banks();
}

void initialize_multiplayer_menu(void)
{
    if (multiplayer_enabled && network_port_latch > 0) {
        disable_network_timer();
        reset_network_message_counter(0, network_port_latch);
        wait_network_drain();
        shutdown_multiplayer();
    }
    net_udp_close();
    platform_net_disconnect();
    network_port_latch = 0;
    if (multiplayer_enabled)
        current_profile = 19;
    multiplayer_enabled = 0;
    multiplayer_results_pending = 0;
    network_io_mode = 0;
    set_menu_idle_labels();
    menu_layouts[2].selection = 0;
}

void leave_multiplayer_menu(int announce)
{
    if (announce && multiplayer_enabled) {
        strcpy(menu_text[21], "-- ");
        strcat(menu_text[21], player_profiles[current_profile].name);
        strcat(menu_text[21], " left multiplayer.");
        menu_item_states[21] = 0;
        write_network_message((const unsigned char *)menu_text[21], 100, 6);
        wait_network_drain();
    }
    initialize_multiplayer_menu();
}

static void abort_active_game(void)
{
    int confirm = 1;
    unsigned char answer;

    draw_menu_section(2, 0);
    draw_menu_box(170, 220, 300, 80, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, "Abort current game?", 0x23ada);
    answer = confirm_menu_action(180, 258, 1, &confirm);
    if (!confirm || !answer)
        return;

    strcpy(menu_text[21], "-- ");
    strcat(menu_text[21], player_profiles[current_profile].name);
    strcat(menu_text[21], " aborted current netgame.");
    menu_item_states[21] = 0;
    write_network_message((const unsigned char *)menu_text[21], 100, 20);
    wait_network_drain();

    initialize_multiplayer_menu();
    current_profile = 19;
}

void run_multiplayer_menu(int choice)
{
    char host_spec[64];

    if (!multiplayer_enabled) {
        set_menu_idle_labels();
    }

    while (choice != -1) {
        memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
        draw_menu_section(0, 0);
        draw_menu_section(2, 1);
        if (!racing_menu_reveal_pending) {
            present_menu_buffer();
        } else {
            menu_screen_buffer = menu_primary_buffer;
            wipe_menu_background();
            present_title_buffer();
            racing_menu_reveal_pending = 0;
        }

        choice = select_menu_item(2);
        switch (choice) {
        case 0:
            if (strcmp(menu_labels[2][0], "Continue Current Game") == 0) {
                enter_shop();
                racing_menu_reveal_pending = 1;
            } else {
                run_split_screen_menu();
            }
            break;

        case 1:
            if (strcmp(menu_labels[2][1], "Abort Current Game") == 0) {
                abort_active_game();
            } else {
                if (!ensure_driver_profile()) {
                    racing_menu_reveal_pending = 1;
                    break;
                }
                if (!platform_net_ensure_connected()) {
                    break;
                }
                network_io_mode = 2;
                network_port_latch = 0;
                if (!net_udp_start_host(DR_UDP_DEFAULT_PORT)) {
                    show_notice_dialog("Could not bind TCP port 21300!",
                                       "Another host may already be running.");
                    network_io_mode = 0;
                    break;
                }
                multiplayer_enabled = 1;
                configure_multiplayer_game(0);
                /* If host cancelled before starting a game, close UDP cleanly */
                if (strcmp(menu_labels[2][0], "Continue Current Game") != 0) {
                    initialize_multiplayer_menu();
                }
            }
            break;

        case 2:
            if (!ensure_driver_profile()) {
                racing_menu_reveal_pending = 1;
                break;
            }
            if (!platform_net_ensure_connected()) {
                break;
            }
            network_io_mode = 2;
            network_port_latch = 0;
            if (!net_udp_start_lan_client(DR_UDP_DEFAULT_PORT)) {
                show_connection_error(0);
                network_io_mode = 0;
                break;
            }
            multiplayer_enabled = 1;
            join_network_game();
            if (strcmp(menu_labels[2][0], "Continue Current Game") != 0) {
                initialize_multiplayer_menu();
            }
            break;

        case 3:
            if (!ensure_driver_profile()) {
                racing_menu_reveal_pending = 1;
                break;
            }
            if (!platform_net_ensure_connected()) {
                break;
            }
            if (!prompt_host_address(host_spec, sizeof(host_spec))) {
                break;
            }
            network_io_mode = 2;
            network_port_latch = 0;
            if (!net_udp_start_direct_client(host_spec)) {
                show_notice_dialog("Could not resolve host address!", host_spec);
                network_io_mode = 0;
                break;
            }
            multiplayer_enabled = 1;
            join_network_game();
            if (strcmp(menu_labels[2][0], "Continue Current Game") != 0) {
                initialize_multiplayer_menu();
            }
            break;

        case 4:
            menu_layouts[2].selection = 0;
            choice = -1;
            break;
        }
    }

    if (!multiplayer_enabled) {
        platform_net_disconnect();
    }
}
