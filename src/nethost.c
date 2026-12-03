#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "blit.h"
#include "drally.h"
#include "glyphs.h"
#include "controls.h"
#include "network.h"
#include "net_udp.h"
#include "net_upnp.h"
#include "profile.h"

void present_lower_banks(void);

static void copy_menu_frame_words_sd(const unsigned char *source, unsigned char *destination,
                                     unsigned width, unsigned height)
{
    copy_menu_frame_words(destination, source, width, height);
}

int host_network_game(void)
{
    int key;
    int x;
    int last_upnp_status;
    unsigned char *advert;
    char money_text[7];
    char peer_name[11];
    unsigned char *cursor;
    int redraw;
    char text[80];
    signed char _x3;
    unsigned char reserved[4];
    int players;
    int i;
    int frame;
    int game;
    char number[80];
    unsigned char pending;
    int peer_id;
    unsigned char *request;
    int y;
    int _x1;
    int _x2;

    x = 88;
    y = 104;
    advert = allocate_memory(31);
    request = allocate_memory(31);
    itoa(starting_money, money_text, 10);
    restore_menu_panel(0, 371, 639, 109);
    { int _d = x * 0x1c + 0x9c; (void)_d; }
    draw_lower_menu_items();

    draw_menu_section(4, 0);
    draw_menu_box(233, 233, 136, 100, 1);
    draw_bitmap_text(big_font_white, help_font_widths, "Wait...", 0x294fa);
    present_title_buffer();
    network_receive_ring->read_index = network_receive_ring->write_index;
    for (i = 0; i < 4; ++i)
        reserved[i] = 0;
    for (i = 0; i < 70; ++i) {
        update_menu_frame();
        if (read_network_message(advert, 10)) {
            if (advert[1] == 1)
                reserved[advert[0]] = 1;
            if (advert[1] == 2)
                reserved[advert[0]] = 1;
            if (advert[1] == 0)
                reserved[advert[0]] = 0;
        }
        if (read_network_message(advert, 18)) {
            if (advert[1] == 1)
                reserved[advert[0]] = 1;
            if (advert[1] == 0)
                reserved[advert[0]] = 0;
        }
    }

    game = 4;
    for (i = 0; i < 4; ++i) {
        if (reserved[i] == 0) {
            game = i;
            break;
        }
    }
    if (game > 3) {
        draw_menu_section(4, 0);

        draw_menu_box(70, 198, 482, 88, 1);
        draw_bitmap_text(big_font_white, help_font_widths, "All netgames are reserved!", 0x20851);
        {
            char prompt[48];
            format_press_any_prompt_with_widths(prompt, sizeof(prompt), " to continue.",
                                                help_font_widths);
            draw_bitmap_text(big_font_white, help_font_widths, prompt, 0x25851);
        }
        present_title_buffer();
        read_key();
        read_extended_key();
        while (!read_continue_input())
            ;
        read_key();
        read_extended_key();
        return 0;
    }
    for (i = 0; i < 21; ++i) {
        strcpy(menu_text[i], menu_text[i + 1]);
        menu_item_states[i] = menu_item_states[i + 1];
    }
    strcpy(menu_text[21], "-- ");
    strcat(menu_text[21], player_profiles[current_profile].name);
    strcat(menu_text[21], " has initialized a new netgame.");
    menu_item_states[21] = 0;
    write_network_message((const unsigned char *)menu_text[21], strlen(menu_text[21]) + 1, 6);
    draw_lower_menu_items();
    present_lower_banks();

    players = 1;
    for (i = 0; i < 4; ++i)
        strcpy((char *)lobby_peer_names[i], "");
    for (i = 0; i < 4; ++i)
        lobby_peer_ids[i] = 0;
    advert[0] = game;
    advert[1] = 1;
    cursor = advert;
    for (i = 0; i < 11; ++i) {
        cursor[2] = player_profiles[current_profile].name[i];
        ++cursor;
    }
    for (i = 0; i < 7; ++i)
        advert[i + 13] = money_text[i];
    advert[20] = selected_track_count;
    cursor = advert;
    for (i = 0; i < 9; ++i) {
        cursor[21] = selected_tracks[i];
        ++cursor;
    }
    advert[30] = discounted_repairs;
    draw_menu_box(x, y, 450, 262, 1);
    strcpy(text, player_profiles[current_profile].name);
    strcat(text, "'s game");
    draw_bitmap_text(small_font_gray, notice_font_widths, text, (y + 115) * 640 + x + 22);
    strcpy(text, "Selected tracks: ");
    itoa(selected_track_count, number, 10);
    strcat(text, number);
    draw_bitmap_text(small_font_gray, notice_font_widths, text, (y + 46) * 640 + x + 93);
    strcpy(text, "Starting money: $");
    strcat(text, money_text);
    draw_bitmap_text(small_font_gray, notice_font_widths, text, (y + 62) * 640 + x + 93);
    strcpy(text, "Weapon mode: ");
    if (discounted_repairs)
        strcat(text, "On");
    else
        strcat(text, "Off");

    draw_bitmap_text(small_font_gray, notice_font_widths, text, (y + 78) * 640 + x + 93);
    if (!net_upnp_is_enabled()) {
        snprintf(text, sizeof(text), "Port: TCP %u", (unsigned)net_udp_get_port());
        draw_bitmap_text(small_font_gray, notice_font_widths, text, (y + 94) * 640 + x + 93);
    }
    copy_menu_frame_words_sd(driver_portraits[player_profiles[current_profile].portrait],
                             menu_screen_buffer + (y + 39) * 640 + x + 23,
                             64, 64);
    for (i = 0; i < 65; ++i) {
        *(menu_screen_buffer + (y + i + 39) * 640 + x + 87) = 9;
        *(menu_screen_buffer + (y + i + 39) * 640 + x + 23) = 196;
        *(menu_screen_buffer + (y + i + 39) * 640 + x + 24) = 196;
    }
    for (i = 4; i < 64; ++i)
        *(menu_screen_buffer + (y + 104) * 640 + x + 23 + i) = 9;
    *(menu_screen_buffer + (y + 104) * 640 + x + 87) = 15;
    strcpy(text, "Initializing a new netgame");
    draw_bitmap_text(small_font_white, notice_font_widths, text,
                     (y + 10) * 640 + x + 225 - measure_help_text(text) / 2);
    format_press_action_prompt(text, sizeof(text), "Press ", INPUT_ACTION_CONFIRM, "ENTER", " when all players have arrived");
    draw_bitmap_text(small_font_white, notice_font_widths, text, (y + 218) * 640 + x + 20);
    format_press_action_prompt(text, sizeof(text), "or press ", INPUT_ACTION_BACK, "ESC", " to close your game.");
    draw_bitmap_text(small_font_white, notice_font_widths, text, (y + 234) * 640 + x + 20);
    strcpy(text, "1.");
    draw_bitmap_text(small_font_white, notice_font_widths, text,
                     (y + 141) * 640 + x + 39 - measure_help_text(text));
    draw_bitmap_text(small_font_white, notice_font_widths,
                     player_profiles[current_profile].name, (y + 141) * 640 + x + 44);
    strcpy(text, "2.");
    draw_bitmap_text(small_font_white, notice_font_widths, text,
                     (y + 157) * 640 + x + 39 - measure_help_text(text));
    strcpy(text, "3.");
    draw_bitmap_text(small_font_white, notice_font_widths, text,
                     (y + 173) * 640 + x + 39 - measure_help_text(text));
    strcpy(text, "4.");
    draw_bitmap_text(small_font_white, notice_font_widths, text,
                     (y + 189) * 640 + x + 39 - measure_help_text(text));
    present_title_buffer();
    network_receive_ring->read_index = network_receive_ring->write_index;
    read_key();
    read_extended_key();
    key = -1;
    frame = 0;
    redraw = 1;
    last_upnp_status = -1;
    while (key != KEY_ESC) {
        if (key == KEY_ENTER || key == KEY_KP_ENTER)
            break;

        update_menu_frame();
        if (net_upnp_is_enabled()) {
            int cur_upnp = net_upnp_get_status();
            if (cur_upnp != last_upnp_status) {
                char upnp_line[80];
                const unsigned char *font = small_font_gray;
                if (cur_upnp == NET_UPNP_STATUS_MAPPED) {
                    char ext_ip[64];
                    net_upnp_get_external_ip(ext_ip, (int)sizeof(ext_ip));
                    if (ext_ip[0])
                        snprintf(upnp_line, sizeof(upnp_line), "UPnP: %s:%u",
                                 ext_ip, (unsigned)net_udp_get_port());
                    else
                        snprintf(upnp_line, sizeof(upnp_line), "UPnP: Port %u open",
                                 (unsigned)net_udp_get_port());
                    font = small_font_yellow;
                } else if (cur_upnp == NET_UPNP_STATUS_FAILED) {
                    snprintf(upnp_line, sizeof(upnp_line), "UPnP: Unavailable (TCP %u)",
                             (unsigned)net_udp_get_port());
                } else {
                    snprintf(upnp_line, sizeof(upnp_line), "UPnP: Mapping TCP %u...",
                             (unsigned)net_udp_get_port());
                }
                for (i = 0; i < 14; ++i)
                    memset(menu_screen_buffer + (y + 94 + i) * 640 + x + 93, 196, 340);
                draw_bitmap_text(font, notice_font_widths, upnp_line,
                                 (y + 94) * 640 + x + 93);
                present_menu_rectangle((y + 94) * 640 + x + 93,
                                       menu_screen_buffer + (y + 94) * 640 + x + 93,
                                       340, 14);
                last_upnp_status = cur_upnp;
            }
        }
        pending = 1;
        ++frame;
        while (pending == 1) {
            if (read_network_message(request, game + 11)) {

                if (request[0] == 1) {
                    cursor = request;
                    for (i = 0; i < 11; ++i) {
                        peer_name[i] = cursor[5];
                        ++cursor;
                    }

                    peer_id = request[1];
                    peer_id += request[2] << 8;
                    peer_id += request[3] << 16;
                    peer_id += request[4] << 24;
                    for (i = 0; i < 4; ++i) {
                        if (peer_id != lobby_peer_ids[0] && peer_id != lobby_peer_ids[1] &&
                            peer_id != lobby_peer_ids[2] && peer_id != lobby_peer_ids[3] &&
                            lobby_peer_ids[i] == 0) {
                            strcpy((char *)lobby_peer_names[i], peer_name);
                            lobby_peer_ids[i] = peer_id;
                            ++players;
                            redraw = 1;
                            break;
                        }
                    }
                }
                if (request[0] == 0) {
                    peer_id = request[1];
                    peer_id += request[2] << 8;
                    peer_id += request[3] << 16;
                    peer_id += request[4] << 24;
                    for (i = 0; i < 4; ++i) {
                        if (peer_id == lobby_peer_ids[i]) {
                            strcpy((char *)lobby_peer_names[i], "");
                            lobby_peer_ids[i] = 0;
                            --players;
                            redraw = 1;
                            break;
                        }
                    }
                }
            } else
                pending = 0;
        }

        if (frame % 4 == 0)
            write_network_message(advert, 31, 10);
        key = read_key();

        if (players == 4)
            key = 0x1c;
        if ((key == KEY_ENTER || key == KEY_KP_ENTER) && players > 1) {
            advert[1] = 2;
            advert[2] = players;
            write_network_message(advert, 31, 10);
        }
        if ((key == KEY_ENTER || key == KEY_KP_ENTER) && players <= 1)
            key = -1;

        if (redraw) {
            for (i = 0; i < 75; ++i)
                memset(menu_screen_buffer + (y + 141 + i) * 640 + x + 44, 196, 400);
            sort_lobby_peers(0, 3);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             player_profiles[current_profile].name, (y + 141) * 640 + x + 44);
            for (i = 0; i < 3; ++i) {
                if (strlen((char *)lobby_peer_names[3 - i]) > 0)
                    draw_bitmap_text(small_font_white, notice_font_widths,
                                     (char *)lobby_peer_names[3 - i],
                                     (y + 157 + i * 16) * 640 + x + 44);
            }
            present_menu_rectangle((y + 141) * 640 + x + 44,
                                   menu_screen_buffer + (y + 141) * 640 + x + 44, 400, 75);
            redraw = 0;
        }
    }
    draw_bitmap_text(small_font_yellow, notice_font_widths, "press   to enter chat mode", 0x390a3);
    draw_bitmap_text(small_font_white, notice_font_widths, "F1", 0x390d9);
    draw_lower_menu_items();
    if (key == KEY_ENTER || key == KEY_KP_ENTER) {
        for (i = 0; i < 21; ++i) {
            strcpy(menu_text[i], menu_text[i + 1]);
            menu_item_states[i] = menu_item_states[i + 1];
        }
        strcpy(menu_text[21], "-- ");
        strcat(menu_text[21], player_profiles[current_profile].name);
        strcat(menu_text[21], "'s game started with ");
        itoa(players, text, 10);
        strcat(menu_text[21], text);
        strcat(menu_text[21], " players and ");
        itoa(selected_track_count, text, 10);
        strcat(menu_text[21], text);
        strcat(menu_text[21], " track(s).");
        menu_item_states[21] = 0;
        draw_lower_menu_items();
        present_lower_banks();
        write_network_message((const unsigned char *)menu_text[21], strlen(menu_text[21]) + 1, 6);
        free_memory(advert);
        free_memory(request);
        wait_network_drain();
        shutdown_multiplayer();
        network_port_latch = game + 1;
        if (!initialize_network_driver())
            fatal_multiplayer_error();
        signup_player_count = players;
        multiplayer_enabled = 1;

        if (network_io_mode == 2)
            enable_network_timer(broadcast_network_tick);
        initialize_multiplayer_game(starting_money);
        enter_shop();
        racing_menu_reveal_pending = 1;
        return 1;
    }
    for (i = 0; i < 21; ++i) {
        strcpy(menu_text[i], menu_text[i + 1]);
        menu_item_states[i] = menu_item_states[i + 1];
    }
    strcpy(menu_text[21], "-- ");
    strcat(menu_text[21], player_profiles[current_profile].name);
    strcat(menu_text[21], " closed the netgame.");
    menu_item_states[21] = 0;
    draw_lower_menu_items();
    present_lower_banks();
    write_network_message((const unsigned char *)menu_text[21], strlen(menu_text[21]) + 1, 6);

    advert[1] = 0;
    write_network_message(advert, 31, 10);
    network_receive_ring->read_index = network_receive_ring->write_index;
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    read_key();
    read_extended_key();
    free_memory(advert);
    free_memory(request);
    return 0;
}

int wait_network_game(int x, int y, int game)
{
    unsigned char *request, *reply, *cursor;
    int item, key, checksum, marker_x, marker_y;

    request = allocate_memory(31);
    reply = allocate_memory(31);
    draw_menu_box(x, y, 334, 81, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for other players...",
                     (y + 13) * 640 + x + 40);
    {
        char prompt[48];
        format_press_action_prompt(prompt, sizeof(prompt), "Press ", INPUT_ACTION_BACK, "ESC", " to leave netgame");
        draw_bitmap_text(small_font_white, notice_font_widths, prompt,
                         (y + 30) * 640 + x + 40);
    }
    present_menu_buffer();
    checksum = (int)platform_bios_ticks();
    /* Original DOS code summed low real-mode memory 0..30000 for randomness. */
    checksum ^= (int)rand();
    request[0] = 1;
    request[1] = checksum;
    request[2] = checksum >> 8;
    request[3] = checksum >> 16;
    request[4] = checksum >> 24;
    cursor = request;
    for (item = 0; item < 11; ++item) {
        cursor[5] = player_profiles[current_profile].name[item];
        ++cursor;
    }
    write_network_message(request, 30, game + 11);
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    network_receive_ring->read_index = network_receive_ring->write_index;
    marker_y = y + 19;
    marker_x = x + 15;
    key = 0;
    while (key != KEY_ESC) {
        key = read_key();
        update_menu_frame();
        update_menu_frame();
        draw_confirmation_marker(marker_x, marker_y);
        if (read_network_message(reply, 10)) {
            if (reply[0] == game && reply[1] == 0) {
                draw_bitmap_text(small_font_white, notice_font_widths, "Host closed the game!",
                                 (y + 47) * 640 + x + 40);
                present_menu_buffer();
                clear_menu_square(marker_x, marker_y);
                for (item = 0; item < 40; ++item)
                    update_menu_frame();
                memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
                free_memory(reply);
                free_memory(request);
                return 2;
            }
            if (reply[0] == game && reply[1] == 2) {
                configured_racer_count = reply[2];
                draw_bitmap_text(small_font_white, notice_font_widths, "Host started the game!",
                                 (y + 47) * 640 + x + 40);
                present_menu_buffer();
                clear_menu_square(x + 15, y + 19);
                for (item = 0; item < 40; ++item)
                    update_menu_frame();
                memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
                free_memory(reply);
                free_memory(request);
                return 1;
            }
        }
    }
    request[0] = 0;
    write_network_message(request, 30, game + 11);
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    network_receive_ring->read_index = network_receive_ring->write_index;
    free_memory(reply);
    free_memory(request);
    return 0;
}

void draw_network_game_list(int x, int y, int selected)
{
    int row;
    char text[80], number[80];
    draw_menu_box(x, y, 450, 269, 1);
    snprintf(text, sizeof(text), "Looking for netgames, press %s to join...",
             input_inline_glyph(INPUT_ACTION_CONFIRM, "enter"));
    draw_bitmap_text(small_font_gray, notice_font_widths, text, (y + 13) * 640 + x + 20);
    for (row = 0; row < 4; ++row) {
        itoa(row + 1, text, 10);
        strcat(text, ". ");
        if (selected == row)
            draw_bitmap_text(small_font_white, notice_font_widths, text,
                             ((y + 41 + row * 52) * 640 + x + 40) - measure_help_text(text));
        else
            draw_bitmap_text(small_font_yellow, notice_font_widths, text,
                             ((y + 41 + row * 52) * 640 + x + 40) - measure_help_text(text));
        if (strlen(network_game_ads[row].host) > 0
                && (unsigned char)network_game_ads[row].host[0] != 255) {
            strcpy(text, network_game_ads[row].host);
            strcat(text, "'s game");
            strcat(text, network_game_ads[row].weapons ? " with " : " without ");
            strcat(text, "weapons");
            if (selected == row)
                draw_bitmap_text(small_font_white, notice_font_widths, text, ((y + 41 + row * 52) * 640 + x + 32));
            else
                draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 41 + row * 52) * 640 + x + 32));
            strcpy(text, "Selected tracks: ");
            itoa(network_game_ads[row].track_count, number, 10);
            strcat(text, number);
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 57 + row * 52) * 640 + x + 32));
            strcpy(text, "Starting money: $");
            strcat(text, network_game_ads[row].money);
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 73 + row * 52) * 640 + x + 32));
        }
        if ((unsigned char)network_game_ads[row].host[0] == 255) {
            draw_bitmap_text(small_font_yellow, notice_font_widths, "--", ((y + 41 + row * 52) * 640 + x + 32));
            strcpy(text, "The netgame is already in use!");
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, ((y + 57 + row * 52) * 640 + x + 32));
            draw_bitmap_text(small_font_yellow, notice_font_widths, "--", ((y + 73 + row * 52) * 640 + x + 32));
        }
    }
    present_menu_buffer();
}

void join_network_game(void)
{
    unsigned char redraw, selected;
    int pending, track, item, key, text_offset;
    char *host;
    int x = 80, y = 96, result;
    unsigned char states[4];
    int joined = 0;
    unsigned char *cursor, *message;

    message = allocate_memory(100);
    for (item = 0; item < 4; ++item)
        states[item] = 0;
    for (item = 0; item < 4; ++item)
        strcpy(network_game_ads[item].host, "");
    for (item = 0; item < 4; ++item)
        strcpy(network_game_ads[item].money, "");
    for (item = 0; item < 4; ++item)
        for (track = 0; track < 9; ++track)
            network_game_ads[item].tracks[track] = 0;
    for (item = 0; item < 4; ++item)
        network_game_ads[item].track_count = 0;
    for (item = 0; item < 4; ++item)
        network_game_ads[item].weapons = 0;
    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(233, 233, 136, 100, 1);
    draw_bitmap_text(big_font_white, help_font_widths, "Wait...", 0x294fa);
    present_title_buffer();
    network_receive_ring->write_index = network_receive_ring->read_index;
    for (item = 0; item < 70; ++item) {
        update_menu_frame();
        if (read_network_message(message, 10)) {
            if (message[1] == 1) {
                cursor = message;
                for (track = 0; track < 11; ++track) {
                    network_game_ads[message[0]].host[track] = cursor[2];
                    ++cursor;
                }
                cursor = message;
                for (track = 0; track < 7; ++track) {
                    network_game_ads[message[0]].money[track] = cursor[13];
                    ++cursor;
                }
                cursor = message;
                for (track = 0; track < 9; ++track) {
                    network_game_ads[message[0]].tracks[track] = cursor[21];
                    ++cursor;
                }
                network_game_ads[message[0]].track_count = message[20];
                network_game_ads[message[0]].weapons = message[30];
                states[message[0]] = 1;
            }
            if (message[1] == 0) {
                for (track = 0; track < 4; ++track)
                    strcpy(network_game_ads[message[0]].host, "");
                for (track = 0; track < 4; ++track)
                    strcpy(network_game_ads[message[0]].money, "");
                for (track = 0; track < 4; ++track)
                    for (pending = 0; pending < 9; ++pending)
                        network_game_ads[message[0]].tracks[pending] = 0;
                for (track = 0; track < 4; ++track)
                    network_game_ads[message[0]].track_count = 0;
                for (track = 0; track < 4; ++track)
                    network_game_ads[message[0]].weapons = 0;
                states[message[0]] = 0;
            }
            if (message[1] == 2) {
                network_game_ads[message[0]].host[0] = 255;
                states[message[0]] = 2;
            }
        }
        if (read_network_message(message, 18)) {
            if (message[1] == 1) {
                network_game_ads[message[0]].host[0] = 255;
                states[message[0]] = 2;
            }
            if (message[1] == 0) {
                for (track = 0; track < 4; ++track)
                    strcpy(network_game_ads[message[0]].host, "");
                for (track = 0; track < 4; ++track)
                    strcpy(network_game_ads[message[0]].money, "");
                for (track = 0; track < 4; ++track)
                    for (pending = 0; pending < 9; ++pending)
                        network_game_ads[message[0]].tracks[pending] = 0;
                for (track = 0; track < 4; ++track)
                    network_game_ads[message[0]].track_count = 0;
                for (track = 0; track < 4; ++track)
                    network_game_ads[message[0]].weapons = 0;
                states[message[0]] = 0;
            }
        }
    }
    read_key();
    read_extended_key();
    network_receive_ring->write_index = network_receive_ring->read_index;
    selected = 0;
    redraw = 1;
    text_offset = (y + 13) * 640 + x + 20;
    do {
        update_menu_frame();
        pending = 1;
        while (pending == 1) {
            if (read_network_message(message, 10)) {
                if (message[1] == 1 && (states[message[0]] == 0 || states[message[0]] == 2)) {
                    cursor = message;
                    for (item = 0; item < 11; ++item) {
                        network_game_ads[message[0]].host[item] = cursor[2];
                        ++cursor;
                    }
                    cursor = message;
                    for (item = 0; item < 7; ++item) {
                        network_game_ads[message[0]].money[item] = cursor[13];
                        ++cursor;
                    }
                    cursor = message;
                    for (item = 0; item < 9; ++item) {
                        network_game_ads[message[0]].tracks[item] = cursor[21];
                        ++cursor;
                    }
                    network_game_ads[message[0]].track_count = message[20];
                    network_game_ads[message[0]].weapons = message[30];
                    states[message[0]] = 1;
                    redraw = 1;
                }
                if (message[1] == 0 && (states[message[0]] == 1 || states[message[0]] == 2)) {
                    for (item = 0; item < 4; ++item)
                        strcpy(network_game_ads[message[0]].host, "");
                    for (item = 0; item < 4; ++item)
                        strcpy(network_game_ads[message[0]].money, "");
                    for (item = 0; item < 4; ++item)
                        for (track = 0; track < 9; ++track)
                            network_game_ads[message[0]].tracks[track] = 0;
                    for (item = 0; item < 4; ++item)
                        network_game_ads[message[0]].track_count = 0;
                    for (item = 0; item < 4; ++item)
                        network_game_ads[message[0]].weapons = 0;
                    states[message[0]] = 0;
                    redraw = 1;
                }
                if (message[1] == 2 && (states[message[0]] == 1 || states[message[0]] == 0)) {
                    network_game_ads[message[0]].host[0] = 255;
                    states[message[0]] = 2;
                    redraw = 1;
                }
            } else
                pending = 0;
        }
        pending = 1;
        while (pending == 1) {
            if (read_network_message(message, 18)) {
                if (message[1] == 1 && (states[message[0]] == 1 || states[message[0]] == 0)) {
                    network_game_ads[message[0]].host[0] = 255;
                    states[message[0]] = 2;
                    redraw = 1;
                }
                if (message[1] == 0 && (states[message[0]] == 1 || states[message[0]] == 2)) {
                    for (item = 0; item < 4; ++item)
                        strcpy(network_game_ads[message[0]].host, "");
                    for (item = 0; item < 4; ++item)
                        strcpy(network_game_ads[message[0]].money, "");
                    for (item = 0; item < 4; ++item)
                        for (track = 0; track < 9; ++track)
                            network_game_ads[message[0]].tracks[track] = 0;
                    for (item = 0; item < 4; ++item)
                        network_game_ads[message[0]].track_count = 0;
                    for (item = 0; item < 4; ++item)
                        network_game_ads[message[0]].weapons = 0;
                    states[message[0]] = 0;
                    redraw = 1;
                }
            } else
                pending = 0;
        }
        key = read_key();
        switch (key) {
        case KEY_KP_UP:
        case KEY_UP:
            if (selected > 0)
                --selected;
            else
                selected = 3;
            redraw = 1;
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            break;
        case KEY_KP_DOWN:
        case KEY_DOWN:
            if (selected < 3)
                ++selected;
            else
                selected = 0;
            redraw = 1;
            play_sound_effect(1, 26, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            break;
        case KEY_ENTER:
        case KEY_KP_ENTER:
            host = network_game_ads[selected].host;
            if (strlen(host) > 0 &&
                    (unsigned char)network_game_ads[selected].host[0] != 255) {
                play_sound_effect(1, 25, 0, menu_sound_volume, sound_effect_pitches[26], MIXER_PAN_CENTER);
                starting_money = atoi(host + 11);
                discounted_repairs = network_game_ads[selected].weapons;
                selected_track_count = network_game_ads[selected].track_count;
                for (item = 0; item < 9; ++item)
                    selected_tracks[item] = network_game_ads[selected].tracks[item];
                memcpy(menu_screen_buffer + 96 * 640, menu_background + 96 * 640, 271 * 640);
                draw_menu_section(0, 0);
                draw_menu_section(2, 0);
                result = wait_network_game(151, 197, selected);
                if (result == 1) {
                    joined = 1;
                    key = 1;
                } else {
                    memcpy(menu_screen_buffer + 96 * 640, menu_background + 96 * 640, 271 * 640);
                    draw_menu_section(0, 0);
                    draw_menu_section(2, 0);
                    draw_menu_box(x, y, 450, 269, 1);
                    {
                        char join_prompt[80];
                        snprintf(join_prompt, sizeof(join_prompt),
                                 "Looking for netgames, press %s to join...",
                                 input_inline_glyph(INPUT_ACTION_CONFIRM, "enter"));
                        draw_bitmap_text(small_font_white, notice_font_widths,
                                         join_prompt, text_offset);
                    }
                    redraw = 1;
                }
                if (result == 2) {
                    for (item = 0; item < 4; ++item)
                        strcpy(network_game_ads[selected].host, "");
                    for (item = 0; item < 4; ++item)
                        strcpy(network_game_ads[selected].money, "");
                    for (item = 0; item < 4; ++item)
                        for (track = 0; track < 9; ++track)
                            network_game_ads[selected].tracks[track] = 0;
                    for (item = 0; item < 4; ++item)
                        network_game_ads[selected].track_count = 0;
                    for (item = 0; item < 4; ++item)
                        network_game_ads[selected].weapons = 0;
                    states[selected] = 0;
                }
            } else
                play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
            break;
        }
        if (key == KEY_ESC)
            break;
        if (redraw) {
            draw_network_game_list(x, y, selected);
            redraw = 0;
        }
    } while (key != KEY_ESC);
    network_receive_ring->write_index = network_receive_ring->read_index;
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    read_key();
    read_extended_key();
    free_memory(message);
    draw_bitmap_text(small_font_yellow, notice_font_widths, "press   to enter chat mode", 0x390a3);
    draw_bitmap_text(small_font_white, notice_font_widths, "F1", 0x390d9);
    draw_lower_menu_items();
    if (joined) {
        wait_network_drain();
        shutdown_multiplayer();
        network_port_latch = selected + 1;
        if (!initialize_network_driver())
            fatal_multiplayer_error();
        multiplayer_enabled = 1;
        signup_player_count = configured_racer_count;
        if (network_io_mode == 2)
            enable_network_timer(broadcast_network_tick);
        initialize_multiplayer_game(starting_money);
        enter_shop();
        racing_menu_reveal_pending = 1;
    }
}

void present_lower_banks(void);

int host_serial_game(void)
{
    char count_text[12];
    char money_text[8];
    int y;
    int x;
    unsigned char *acknowledgment;
    unsigned char *settings;
    unsigned char *cursor;
    int item, key, marker_x, marker_y;
    char *dst;
    const char *src;

    x = 151;
    y = 197;
    itoa(starting_money, money_text, 10);
    settings = allocate_memory(18);
    acknowledgment = allocate_memory(18);
    memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_section(4, 0);
    draw_menu_box(x, y, 334, 65, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for remote player...",
                     (y + 13) * 640 + x + 40);
    {
        char prompt[48];
        format_press_action_prompt(prompt, sizeof(prompt), "Press ", INPUT_ACTION_BACK, "ESC", " to abort");
        draw_bitmap_text(small_font_white, notice_font_widths, prompt,
                         (y + 30) * 640 + x + 40);
    }
    present_menu_buffer();
    cursor = settings;
    for (item = 0; item < 7; ++item)
        *cursor++ = money_text[item];
    settings[7] = (unsigned char)selected_track_count;
    cursor = settings;
    for (item = 0; item < 9; ++item) {
        cursor[8] = selected_tracks[item];
        ++cursor;
    }
    settings[17] = (unsigned char)discounted_repairs;
    dst = menu_text[0];
    src = dst + 150;
    for (item = 0; item < 21; ++item) {
        strcpy(dst, src);
        menu_item_states[item] = menu_item_states[item + 1];
        dst = dst + 150;
        src = src + 150;
    }
    strcpy(menu_text[21], "-- ");
    strcat(menu_text[21], player_profiles[current_profile].name);
    strcat(menu_text[21], " has initialized a new netgame.");
    menu_item_states[21] = 0;
    write_network_message((const unsigned char *)menu_text[21], strlen(menu_text[21]) + 1, 6);
    draw_lower_menu_items();
    present_lower_banks();
    marker_x = x + 15;
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    marker_y = y + 19;
    key = 0;
    while (key != KEY_ESC && !menu_cancel_requested) {
        key = read_key();
        update_menu_frame();
        update_menu_frame();
        draw_confirmation_marker(marker_x, marker_y);
        write_network_message(settings, 18, 11);
        if (read_network_message(acknowledgment, 10)) {
            clear_menu_square(marker_x, marker_y);
            {
                char *d2 = menu_text[0];
                const char *s2 = d2 + 150;
                for (item = 0; item < 21; ++item) {
                    strcpy(d2, s2);
                    menu_item_states[item] = menu_item_states[item + 1];
                    d2 = d2 + 150;
                    s2 = s2 + 150;
                }
            }
            strcpy(menu_text[21], "-- ");
            strcat(menu_text[21], player_profiles[current_profile].name);
            strcat(menu_text[21], "'s game started with 2 players and ");
            itoa(selected_track_count, count_text, 10);
            strcat(menu_text[21], count_text);
            strcat(menu_text[21], " track(s).");
            menu_item_states[21] = 0;
            draw_lower_menu_items();
            present_lower_banks();
            write_network_message((const unsigned char *)menu_text[21], strlen(menu_text[21]) + 1, 6);
            free_memory(settings);
            free_memory(acknowledgment);
            memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
            multiplayer_enabled = 1;
            signup_player_count = 2;
            initialize_multiplayer_game(starting_money);
            enter_shop();
            racing_menu_reveal_pending = 1;
            return 1;
        }
    }
    {
        char *d3 = menu_text[0];
        const char *s3 = d3 + 150;
        for (item = 0; item < 21; ++item) {
            strcpy(d3, s3);
            menu_item_states[item] = menu_item_states[item + 1];
            d3 = d3 + 150;
            s3 = s3 + 150;
        }
    }
    strcpy(menu_text[21], "-- ");
    strcat(menu_text[21], player_profiles[current_profile].name);
    strcat(menu_text[21], " closed the netgame.");
    menu_item_states[21] = 0;
    draw_lower_menu_items();
    present_lower_banks();
    write_network_message((const unsigned char *)menu_text[21], strlen(menu_text[21]) + 1, 6);
    memset(network_receive_ring->data, 0, sizeof(network_receive_ring->data));
    free_memory(settings);
    free_memory(acknowledgment);
    return 0;
}
