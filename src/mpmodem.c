#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "drally.h"
#include "controls.h"
#include "network.h"
#include "profile.h"
#include "netdos.h"
#include "palette.h"
#include "ipx.h"
#include "cfgdefs.h"
#include "fixed.h"
#include "soundcfg.h"

char *_mp_ecx0(char *p);
#pragma aux _mp_ecx0 = "" parm nomemory [ecx] value [ecx] modify nomemory exact [];
const char *_mp_ebx0(const char *p);
#pragma aux _mp_ebx0 = "" parm nomemory [ebx] value [ebx] modify nomemory exact [];

void configure_multiplayer_game(int choice)
{
    char money_text[10];

    while (choice != -1) {
        memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
        if (discounted_repairs)
            strcpy(menu_labels[4][2], "Weapons On");
        else
            strcpy(menu_labels[4][2], "Weapons Off");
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
            if (network_io_mode == 2) {
                if (host_network_game())
                    choice = -1;
            } else {
                if (host_serial_game())
                    choice = -1;
            }
            break;
        case 4:
            menu_layouts[4].selection = 0;
            choice = -1;
            while (!menu_item_enabled[4][menu_layouts[4].selection]) {
                if (menu_layouts[4].selection < menu_layouts[4].item_count - 1)
                    ++menu_layouts[4].selection;
                else
                    menu_layouts[4].selection = 0;
            }
            break;
        }
    }
}

void initialize_multiplayer_game(int money)
{
    unsigned char *destinations[4];
    int item, status;

    menu_item_enabled[0][0] = 0;
    menu_item_enabled[2][0] = 1;
    menu_item_enabled[2][1] = 1;
    menu_item_enabled[2][2] = 0;
    menu_item_enabled[2][3] = 0;
    menu_item_enabled[2][4] = 0;
    menu_item_enabled[2][5] = 0;
    menu_layouts[2].selection = 0;
    strcpy(menu_labels[2][0], "Continue Current Game");
    strcpy(menu_labels[2][1], "Abort Current Game");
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
    item = status = 0;
    do {
        update_menu_frame();
        update_menu_frame();
        if (item % 10 == 1)
            status = poll_network_sync_ex(1, signup_player_count,
                                         &player_profiles[current_profile], sizeof(struct PlayerProfile));
        ++item;
    } while (status != 255);
    status = configure_network_players(sizeof(struct PlayerProfile), destinations);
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

void show_connection_error(int mode)
{
    memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    if (mode) {
        draw_menu_section(7, 0);
    }
    draw_menu_box(70, 198, 495, 120, 1);
    draw_bitmap_text(big_font_white, help_font_widths, "COM-port not found", 0x20851);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "Please select a COM-port from Serial/COM Options", 0x25851);
    draw_bitmap_text(big_font_white, help_font_widths, "Press any key to continue.", 0x2a851);
    present_title_buffer();
    read_key();
    read_extended_key();
    while (!read_key()) {
    }
    read_key();
    read_extended_key();
}

int open_network_connection(void)
{
    char message[100];
    int item, failed = 0;
    const char *source;
    char *destination;

    if (network_io_mode == 2) {
        if (!detect_ipx_driver()) {
            failed = 1;
            memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
            draw_menu_section(0, 0);
            draw_menu_section(2, 0);
            draw_menu_box(28, 198, 595, 86, 1);
            draw_bitmap_text(big_font_white, help_font_widths,
                             "Netware IPX-protocol not loaded!", 0x20825);
            draw_bitmap_text(big_font_white, help_font_widths,
                             "Press any key to continue.", 0x25861);
            present_title_buffer();
            read_key();
            read_extended_key();
            while (!read_key()) {
            }
            read_key();
            read_extended_key();
        }
    }
    if (!failed) {
        if (network_io_mode == 2) {
            if (!initialize_network_driver())
                fatal_multiplayer_error();
        }
        multiplayer_enabled = 1;
        memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
        draw_menu_section(0, 0);
        draw_menu_section(2, 0);
        draw_menu_box(75, 198, 430, 56, 1);
        draw_bitmap_text(big_font_white, help_font_widths,
                         "Connection established!", 0x20856);
        present_title_buffer();
        destination = menu_text[0];
        source = destination + 150;
        for (item = 0; item < 21; ++item) {
            strcpy(destination, source);
            menu_item_states[item] = menu_item_states[item + 1];
            destination += 150;
            source += 150;
        }
        strcpy(menu_text[21], "");
        destination = menu_text[0];
        source = destination + 150;
        for (item = 0; item < 21; ++item) {
            strcpy(destination, source);
            menu_item_states[item] = menu_item_states[item + 1];
            destination += 150;
            source += 150;
        }
        strcpy(menu_text[21], "-- Connecting to Death Rally multiplayer.");
        menu_item_states[21] = 0;
        saved_game_buffer = allocate_memory(100);
        if (network_io_mode == 2)
            write_network_message(saved_game_buffer, 0, 7);
        for (item = 0; item < 30; ++item) {
            wait_for_tick();
            reset_network_driver();
            if (read_network_message(saved_game_buffer, 8)) {
                memcpy(message, saved_game_buffer, 100);
                destination = menu_text[0];
                source = destination + 150;
                {
                    int row;
                    for (row = 0; row < 21; ++row) {
                        strcpy(destination, source);
                        menu_item_states[row] = menu_item_states[row + 1];
                        destination += 150;
                        source += 150;
                    }
                }
                strcpy(menu_text[21], message);
                menu_item_states[21] = 0;
            }
        }
        free_memory(saved_game_buffer);
        destination = menu_text[0];
        source = destination + 150;
        for (item = 0; item < 21; ++item) {
            strcpy(destination, source);
            menu_item_states[item] = menu_item_states[item + 1];
            destination = _mp_ecx0(destination + 150);
            source = _mp_ebx0(source + 150);
        }
        strcpy(menu_text[21], "-- ");
        strcat(menu_text[21], player_profiles[current_profile].name);
        strcat(menu_text[21], " has joined to Death Rally.");
        menu_item_states[21] = 0;
        write_network_message((const unsigned char *)menu_text[21],
                              strlen(menu_text[21]) + 1, 6);
        draw_lower_menu_items();
        present_lower_banks();
        menu_item_enabled[0][0] = 0;
        menu_item_enabled[2][0] = 1;
        menu_item_enabled[2][1] = 1;
        menu_layouts[2].selection = menu_item_enabled[2][5] = menu_item_enabled[2][4] = menu_item_enabled[2][3] = menu_item_enabled[2][2] = 0;
        if (network_io_mode == 2)
            menu_item_enabled[2][2] = 1;
        if (network_io_mode == 1)
            menu_item_enabled[2][3] = 1;
        if (network_io_mode == 3)
            menu_item_enabled[2][4] = 1;
        if (network_io_mode == 4)
            menu_item_enabled[2][5] = 1;
        restore_menu_panel(0, 371, 639, 109);
        draw_bitmap_text(small_font_yellow, notice_font_widths,
                         "press   to enter chat mode", 0x390a3);
        draw_bitmap_text(small_font_white, notice_font_widths, "F1", 0x390d9);
        draw_lower_menu_items();
        present_title_buffer();
        read_extended_key();
        read_key();
        return 1;
    }
    return 0;
}

void toggle_network_connection(void)
{
    int item, state;
    const char *source;
    char *destination;
    char *next_destination;
    const char *next_source;

    if (multiplayer_enabled) {
        destination = menu_text[0];
        source = destination + 150;
        network_log_selection = 0;
        for (item = 0; item < 21; ++item) {
            strcpy(destination, source);
            menu_item_states[item] = menu_item_states[item + 1];
            destination += 150;
            source += 150;
        }
        strcpy(menu_text[21], "-- ");
        strcat(menu_text[21], player_profiles[current_profile].name);
        strcat(menu_text[21], " has left from Death Rally.");
        menu_item_states[21] = 0;
        write_network_message((const unsigned char *)menu_text[21], 100, 6);
        next_destination = menu_text[0];
        next_source = next_destination + 150;
        for (item = 0; item < 21; ++item) {
            strcpy(next_destination, next_source);
            menu_item_states[item] = menu_item_states[item + 1];
            next_destination += 150;
            next_source += 150;
        }
        strcpy(menu_text[21], "");
        restore_menu_panel(0, 371, 639, 109);
        draw_lower_menu_items();
        present_title_buffer();
        wait_network_drain();
        shutdown_multiplayer();
        strcpy(menu_labels[2][0], "Initialize A New Game");
        menu_multiplayer_enabled = 1;
        strcpy(menu_labels[2][1], "Join An Existing Game");
        menu_mp_init_enabled = 0;
        menu_mp_join_enabled = 0;
        network_mode_flags[0] = 1;
        network_mode_flags[1] = 1;
        network_mode_flags[2] = 1;
        multiplayer_enabled = 0;
        network_io_mode = 0;
        network_mode_flags[3] = 1;
        strcpy(menu_labels[2][2], "Network Connection");
        reset_menu_state();
        draw_menu_section(2, 1);
        present_menu_buffer();
        current_profile = 19;
    } else {
        draw_menu_section(2, 0);
        if (configure_new_game(0)) {
            network_io_mode = 2;
            network_port_latch = 0;
            state = player_profiles[current_profile].car_color;
            reset_menu_state();
            player_profiles[current_profile].car_color = state;
            apply_menu_palette();
            if (open_network_connection())
                strcpy(menu_labels[2][2], "Disconnect Network");
        }
    }
}

int hh_eax(void);
#pragma aux hh_eax = "" value [eax] modify exact [];
void dd_eax(int v);
#pragma aux dd_eax = "" parm nomemory [eax] modify exact [];
void toggle_serial_connection(void)
{
    int y, x;
    int hr_eax;
    int state, status, key, ticks;
    x = 151;
    y = 197;
    hr_eax = hh_eax();
    if (multiplayer_enabled) {
        dd_eax(hr_eax);
        leave_network_game();
        return;
    }
    dd_eax(hr_eax);
    if (!detect_uart(network_serial_port)) {
        show_connection_error(0);
        return;
    }
    draw_menu_section(2, 0);
    if (!configure_new_game(0))
        return;
    network_io_mode = 1;
    network_serial_baud = 19200;
    state = player_profiles[current_profile].car_color;
    reset_menu_state();
    player_profiles[current_profile].car_color = state;
    apply_menu_palette();
    if (!initialize_network_driver())
        fatal_multiplayer_error();
    memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(x, y, 334, 65, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for remote player...",
                     (y + 13) * 640 + x + 40);
    draw_bitmap_text(small_font_white, notice_font_widths, "Press ESC to abort",
                     (y + 30) * 640 + x + 40);
    present_menu_buffer();
    reset_network_buffers();
    status = 0;
    key = 0;
    ticks = 0;
    while (key != KEY_ESC && status != 255) {
        key = read_key();
        if (ticks % 10 == 1)
            status = poll_network_sync(ipx_socket_offset + 5, 2);
        update_menu_frame();
        update_menu_frame();
        draw_confirmation_marker(x + 15, y + 19);
        ++ticks;
    }
    if (key != KEY_ESC)
        configure_network_players(0, 0);
    wait_network_drain();
    if (key != KEY_ESC) {
        menu_mp_modem_enabled = 0;
        open_network_connection();
        strcpy(serial_connection_label, "Disconnect Serial");
    }
}

void leave_network_game(void)
{
    int item;
    char *destination = menu_text[0];
    const char *source = destination + 150;

    network_log_selection = 0;
    for (item = 0; item < 21; ++item) {
        strcpy(destination, source);
        menu_item_states[item] = menu_item_states[item + 1];
        destination += 150;
        source += 150;
    }
    strcpy(menu_text[21], "-- ");
    strcat(menu_text[21], player_profiles[current_profile].name);
    strcat(menu_text[21], " has left from Death Rally.");
    menu_item_states[21] = 0;
    write_network_message((const unsigned char *)menu_text[21], 100, 9);
    destination = menu_text[0];
    source = destination + 150;
    for (item = 0; item < 21; ++item) {
        strcpy(destination, source);
        menu_item_states[item] = menu_item_states[item + 1];
        destination += 150;
        source += 150;
    }
    strcpy(menu_text[21], "");
    leave_multiplayer_menu(0);
    network_menu_ready = 0;
    restore_menu_panel(0, 371, 639, 109);
    draw_lower_menu_items();
    present_title_buffer();
    multiplayer_enabled = 0;
    network_io_mode = 0;
    reset_menu_state();
    draw_menu_section(2, 1);
    present_menu_buffer();
}

int reset_modem_with_dialog(void)
{
    char *zero;
    char command[24];
    int x = 180, y = 197, result, tries;
    char terminator[2];

    terminator[1] = 0;
    terminator[0] = 13;
    strcpy(command, modem_reset_command);
    strcat(command, terminator);
    memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(x, y, 275, 65, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, "Resetting modem...", (y + 13) * 640 + x + 40);
    present_menu_buffer();
    zero = "0";
    send_modem_command(command);
    result = 0;
    reset_modem_response();
    tries = 0;
    while (tries < 150) {
        if (result || key_esc_pressed)
            break;
        result = match_modem_response("OK");
        if (!result)
            result = match_modem_response(zero);
        update_menu_frame();
        update_menu_frame();
        draw_confirmation_marker(x + 15, y + 19);
        ++tries;
    }
    read_extended_key();
    read_key();
    if (!result) {
        int clear_y = y + 19;
        int text_y = y + 30;
        int offset;
        clear_menu_square(x + 15, clear_y);
        offset = x;
        offset = text_y * 640 + offset;
        offset += 40;
        draw_bitmap_text(small_font_white, notice_font_widths, "No modem detected.", offset);
        present_menu_buffer();
        { int k; for (k = 0; k < 60; ++k) update_menu_frame(); }
    }
    return result;
}

void show_modem_connection_notice(void)
{
    memcpy(menu_saved_screen, menu_screen_buffer, 640 * 480);
    memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(10, 163, 620, 200, 1);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "Please note:  Due to the inefficiencies and inherent latencies", 185 * 640 + 27);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "of modem-to-modem connections, and due to some modems not", 201 * 640 + 27);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "being as good as others, you may experience jerky movements", 217 * 640 + 27);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "for your opponent's car.  Depending on your circumstances and", 233 * 640 + 27);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "the quality of your phone connection, there may not be", 249 * 640 + 27);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "a solution to fix this problem.  A possible solution is to use", 265 * 640 + 27);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "a custom modem string that seems to work with another game", 281 * 640 + 27);
    draw_bitmap_text(small_font_white, notice_font_widths,
                     "you've played via modem, such as Duke Nukem 3D or DOOM.", 297 * 640 + 27);
    draw_bitmap_text(big_font_white, help_font_widths, "Press any key to continue.", 323 * 640 + 97);
    present_title_buffer();
    read_key();
    read_extended_key();
    while (!read_key()) {}
    read_key();
    read_extended_key();
    memcpy(menu_screen_buffer, menu_saved_screen, 640 * 480);
    present_title_buffer();
}

void dial_modem(void)
{
    int response_marker_x;
    int handshake_marker_y;
    int retry_text_offset;
    int response_marker_y;
    int rows;
    int countdown;
    int x = 146;
    int state;
    char command[24];
    char terminator[2];
    unsigned char key;
    int status;
    char text[40];
    int connected;
    int y = 190;
    int ticks;

    if (multiplayer_enabled) {
        leave_network_game();
        return;
    }
    show_modem_connection_notice();
    if (!detect_uart(network_serial_port)) {
        show_connection_error(0);
        return;
    }
    draw_menu_section(2, 0);
    if (!configure_new_game(0))
        return;
    memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
    draw_menu_section(0, 0);
    draw_menu_section(2, 0);
    draw_menu_box(80, 250, 473, 79, 1);
    draw_bitmap_text(small_font_white, notice_font_widths, "Enter the number to dial?",
                     262 * 640 + 100);
    present_title_buffer();
    if (!edit_save_label(modem_initial_string, 100, 278,
                         input_comma_decimal_characters, 20, 400, 0, 1, 0))
        return;
    network_io_mode = 3;
    network_serial_baud = 19200;
    state = player_profiles[current_profile].car_color;
    reset_menu_state();
    player_profiles[current_profile].car_color = state;
    apply_menu_palette();
    if (!initialize_network_driver())
        fatal_multiplayer_error();
    if (reset_modem_with_dialog()) {
        memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
        draw_menu_section(0, 0);
        draw_menu_section(2, 0);
        draw_menu_box(x, y, 345, 82, 1);
        strcpy(text, "Dialing: ");
        strcat(text, modem_initial_string);
        draw_bitmap_text(small_font_white, notice_font_widths, text,
                         (y + 13) * 640 + x + 40);
        draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for answer...",
                         (y + 30) * 640 + x + 40);
        draw_bitmap_text(small_font_white, notice_font_widths, "Press ESC to abort",
                         (y + 47) * 640 + x + 40);
        draw_confirmation_marker(x + 15, y + 26);
        present_menu_buffer();
        strcpy(command, "ATE1X1V1D");
        terminator[1] = 0;
        terminator[0] = 13;
        if (modem_tone_dialing)
            strcat(command, "T");
        else
            strcat(command, "P");
        strcat(command, modem_initial_string);
        strcat(command, terminator);
        send_modem_command(command);
        reset_modem_response();
        connected = 0;
        countdown = -1;
        while (!key_esc_pressed && !connected) {
            if (countdown == 0) {
                for (rows = 0; rows != 10240; rows += 640)
                    memset(menu_screen_buffer + (y + 30) * 640 + x + 40 + rows, 196, 216);
                draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for answer...",
                                 (y + 30) * 640 + x + 40);
                present_menu_buffer();
                countdown = -1;
            }
            if (countdown > 0)
                --countdown;
            if (match_modem_response("BUSY")) {
                for (rows = 0; rows < 16; ++rows)
                    memset(menu_screen_buffer + (y + 30) * 640 + x + 40 + rows * 640, 196, 216);
                draw_bitmap_text(small_font_white, notice_font_widths, "Busy! Re-dialing...",
                                 (retry_text_offset = (y + 30) * 640 + x + 40));
                present_menu_buffer();
                strcpy(command, "A/");
                strcat(command, terminator);
                countdown = 45;
                send_modem_command(command);
                reset_modem_response();
            }
            if (match_modem_response("NO CARRIER")) {
                for (rows = 0; rows != 10240; rows += 640)
                    memset(menu_screen_buffer + (y + 30) * 640 + x + 40 + rows, 196, 216);
                draw_bitmap_text(small_font_white, notice_font_widths, "No carrier! Re-dialing...",
                                 (y + 30) * 640 + x + 40);
                present_menu_buffer();
                strcpy(command, "A/");
                strcat(command, terminator);
                countdown = 45;
                send_modem_command(command);
                reset_modem_response();
            }
            connected = match_modem_response("CONNECT");
            if (!connected)
                connected = match_modem_response("CARRIER");
            update_menu_frame();
            update_menu_frame();
            draw_confirmation_marker(response_marker_x = x + 15, response_marker_y = y + 26);
        }
        reset_network_buffers();
        status = 0;
        ticks = 0;
        if (key_esc_pressed == 1)
            key = key_esc_pressed;
        else
            key = 0;
        while (key != KEY_ESC && status != 255 && connected == 1) {
            key = read_key();
            if (ticks % 10 == 1)
                status = poll_network_sync(ipx_socket_offset + 6, 2);
            update_menu_frame();
            update_menu_frame();
            draw_confirmation_marker(x + 15, handshake_marker_y = y + 26);
            ++ticks;
        }
        if (key != KEY_ESC)
            configure_network_players(0, 0);
        wait_network_drain();
        if (key != KEY_ESC) {
            menu_mp_modem_enabled = 0;
            open_network_connection();
            strcpy(dial_modem_label, "Disconnect Modem");
        } else {
            shutdown_multiplayer();
        }
        read_key();
        read_extended_key();
    } else {
        shutdown_multiplayer();
    }
}

unsigned char gen_u1(void);
#pragma aux gen_u1 = "" value [cl] modify exact [cl];
void use_u1(unsigned char x);
#pragma aux use_u1 = "" parm nomemory [cl] modify exact [cl];
unsigned short gen_u2(void);
#pragma aux gen_u2 = "" value [cx] modify exact [cx];
void use_u2(unsigned short x);
#pragma aux use_u2 = "" parm nomemory [cx] modify exact [cx];
unsigned gen_u4(void);
#pragma aux gen_u4 = "" value [ecx] modify exact [ecx];
void use_u4(unsigned x);
#pragma aux use_u4 = "" parm nomemory [ecx] modify exact [ecx];
double gen_u8(void);
#pragma aux gen_u8 = "" value [8087] modify exact [8087];
void use_u8(double x);
#pragma aux use_u8 = "" parm nomemory [8087] modify exact [8087];
void answer_modem(void)
{
    int ticks;
    char terminator[2];
    unsigned char key;
    int status;
    int y = 197;
    int connected;
    int x = 180;
    int handshake_marker_y;
    int rows;
    int state;
    char command[24];
    use_u2(gen_u2());
    strcpy(command, "ATE1X1V1S0=0");
    terminator[1] = 0;
    terminator[0] = 13;
    strcat(command, terminator);
    if (multiplayer_enabled) {
        leave_network_game();
        return;
    }
    show_modem_connection_notice();
    if (!detect_uart(network_serial_port)) {
        show_connection_error(0);
        return;
    }
    draw_menu_section(2, 0);
    if (!configure_new_game(0))
        return;
    network_io_mode = 4;
    network_serial_baud = 19200;
    state = player_profiles[current_profile].car_color;
    reset_menu_state();
    player_profiles[current_profile].car_color = state;
    apply_menu_palette();
    if (!initialize_network_driver())
        fatal_multiplayer_error();
    if (reset_modem_with_dialog()) {
        memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
        draw_menu_section(0, 0);
        draw_menu_section(2, 0);
        draw_menu_box(x, y, 275, 65, 1);
        draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for call...",
                         (y + 13) * 640 + x + 40);
        use_u4(gen_u4());
        draw_bitmap_text(small_font_white, notice_font_widths, "Press ESC to abort",
                         (y + 30) * 640 + x + 40);
        draw_confirmation_marker(x + 15, y + 19);
        present_menu_buffer();
        send_modem_command(command);
        reset_modem_response();
        connected = 0;
        while (!key_esc_pressed && !connected) {
            if (match_modem_response("RING")) {
                for (rows = 0; rows != 10240; rows += 640)
                    memset(menu_screen_buffer + (y + 13) * 640 + x + 40 + rows, 196, 216);
                use_u1(gen_u1());
                draw_bitmap_text(small_font_white, notice_font_widths, "Establishing connection",
                                 (y + 13) * 640 + x + 40);
                present_menu_buffer();
                strcpy(command, "ATA");
                strcat(command, terminator);
                send_modem_command(command);
                reset_modem_response();
                use_u2(gen_u2()); use_u8(gen_u8()); use_u1(gen_u1());
            }
            if (match_modem_response("NO CARRIER")) {
                for (rows = 0; rows != 10240; rows += 640)
                    memset(menu_screen_buffer + (y + 13) * 640 + x + 40 + rows, 196, 216);
                use_u8(gen_u8()); use_u8(gen_u8());
                draw_bitmap_text(small_font_white, notice_font_widths, "Waiting for call...",
                                 (y + 13) * 640 + x + 40);
                present_menu_buffer();
                reset_modem_response();
            }
            connected = match_modem_response("CONNECT");
            if (!connected)
                connected = match_modem_response("CARRIER");
            update_menu_frame();
            update_menu_frame();
            draw_confirmation_marker(x + 15, y + 19);
        }
        use_u8(gen_u8()); use_u8(gen_u8());
        reset_network_buffers();
        status = 0;
        ticks = 0;
        if (key_esc_pressed == 1)
            key = key_esc_pressed;
        else
            key = 0;
        while (key != KEY_ESC && status != 255 && connected == 1) {
            key = read_key();
            if (ticks % 10 == 1)
                status = poll_network_sync(ipx_socket_offset + 6, 2);
            update_menu_frame();
            update_menu_frame();
            draw_confirmation_marker(x + 15, handshake_marker_y = y + 19);
            ++ticks;
        }
        if (key != KEY_ESC)
            configure_network_players(0, 0);
        wait_network_drain();
        if (key != KEY_ESC) {
            menu_mp_modem_enabled = 0;
            open_network_connection();
            strcpy(answer_modem_label, "Disconnect Modem");
        } else {
            shutdown_multiplayer();
        }
        read_key();
        read_extended_key();
    } else {
        shutdown_multiplayer();
    }
}

void initialize_multiplayer_menu(void)
{
    int old_port;

    network_menu_ready = 1;
    network_mode_flags[0] = 0;
    network_mode_flags[1] = 0;
    network_mode_flags[2] = 0;
    strcpy(network_init_label, "Initialize A New Game");
    network_mode_flags[3] = 0;
    network_menu_selection = 0;
    strcpy(network_join_label, "Join An Existing Game");
    if (network_io_mode == 2) {
        network_mode_flags[0] = 1;
    }
    if (network_io_mode == 1) {
        network_mode_flags[1] = 1;
    }
    if (network_io_mode == 3) {
        network_mode_flags[2] = 1;
    }
    if (network_io_mode == 4) {
        network_mode_flags[3] = 1;
    }
    if (network_connected) {
        draw_menu_section(2, 1);
        network_menu_ready = 0;
        reset_menu_state();
        present_menu_buffer();
    }
    if (network_io_mode == 2) {
        shutdown_multiplayer();
        old_port = network_port_latch;
        network_port_latch = 0;
        if (!initialize_network_driver()) {
            fatal_multiplayer_error();
        }
        if (multiplayer_enabled && network_io_mode == 2) {
            disable_network_timer();
        }
        if (multiplayer_enabled && network_io_mode == 2) {
            reset_network_message_counter(0, old_port);
        }
    }
    multiplayer_enabled = 1;
}

void leave_multiplayer_menu(int announce)
{
    int item;
    char *destination;
    const char *source;
    char *dest2;
    const char *src2;

    strcpy(network_init_label, "Initialize A New Game");
    strcpy(network_join_label, "Join An Existing Game");
    network_menu_ready = 1;
    network_join_ready = 1;
    menu_multiplayer_enabled = 1;
    menu_mp_init_enabled = 0;
    strcpy(serial_connection_label, "Serial Connection");
    network_mode_flags[0] = 1;
    network_mode_flags[1] = 1;
    network_mode_flags[2] = 1;
    strcpy(dial_modem_label, "Dial Modem");
    network_mode_flags[3] = 1;
    menu_mp_modem_enabled = 1;
    strcpy(answer_modem_label, "Answer Modem");
    menu_mp_join_enabled = 0;
    network_menu_selection = 2;
    wait_network_drain();
    shutdown_multiplayer();
    if (announce == 1) {
        destination = menu_text[0];
        source = destination + 150;
        network_log_selection = 0;
        for (item = 0; item < 21; ++item) {
            strcpy(destination, source);
            menu_item_states[item] = menu_item_states[item + 1];
            destination += 150;
            source += 150;
        }
        strcpy(menu_text[21], "-- ");
        strcat(menu_text[21], player_profiles[current_profile].name);
        strcat(menu_text[21], " has left from Death Rally.");
        menu_item_states[21] = 0;
        dest2 = menu_text[0];
        src2 = dest2 + 150;
        for (item = 0; item < 21; ++item) {
            strcpy(dest2, src2);
            menu_item_states[item] = menu_item_states[item + 1];
            dest2 += 150;
            src2 += 150;
        }
        strcpy(menu_text[21], "");
    }
    if (network_connected) {
        draw_menu_section(2, 1);
        network_menu_ready = 0;
        network_join_ready = 0;
        multiplayer_enabled = 0;
        network_io_mode = 0;
        restore_menu_panel(0, 371, 639, 109);
        draw_lower_menu_items();
        present_menu_buffer();
    }
}

void run_multiplayer_menu(int choice)
{
    int color, level, scale, volume, key, answer, item;

    while (choice != -1) {
        network_connected = 1;
        if (multiplayer_enabled && network_menu_ready) {
            multiplayer_menu_fade_active = 1;
            menu_screen_buffer = menu_primary_buffer;
            prepare_profile_menu_palette();
            volume = 65500;
            for (level = 100; level >= 0; level -= 2) {
                wait_for_tick();
                if (multiplayer_menu_audio_active)
                    set_master_gain(volume);
                scale = level << 16;
                for (color = 0; color < 96; ++color) {
                    scale = level << 16;
                    set_palette_bgr(
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 2], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 1], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 0], scale) + 32768) >> 16),
                        (unsigned char)color);
                }
                scale = level << 16;
                for (color = 128; color < 256; ++color) {
                    scale = level << 16;
                    set_palette_bgr(
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 2], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 1], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 0], scale) + 32768) >> 16),
                        (unsigned char)color);
                }
                volume -= 1310;
            }
            memcpy(menu_screen_buffer, menu_background, 480 * 640);
            restore_menu_panel(0, 371, 639, 109);
            if (!network_join_ready) {
                draw_bitmap_text(small_font_yellow, notice_font_widths,
                                 "press   to enter chat mode", 0x390a3);
                draw_bitmap_text(small_font_white, notice_font_widths, "F1", 0x390d9);
            }
            draw_lower_menu_items();
        } else {
            memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
        }
        draw_menu_section(0, 0);
        draw_menu_section(2, 1);
        if (multiplayer_enabled && network_menu_ready) {
            if (multiplayer_results_pending)
                draw_multiplayer_results();
            current_profile = 19;
            present_title_buffer();
            prepare_profile_menu_palette();
            if (multiplayer_menu_audio_active)
                set_music_position(saved_menu_music_position);
            for (level = 0; level < 100; level += 2) {
                wait_for_tick();
                if (multiplayer_menu_audio_active)
                    set_master_gain(level * 655);
                scale = level << 16;
                for (color = 0; color < 96; ++color) {
                    scale = level << 16;
                    set_palette_bgr(
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 2], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 1], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 0], scale) + 32768) >> 16),
                        (unsigned char)color);
                }
                scale = level << 16;
                for (color = 128; color < 256; ++color) {
                    scale = level << 16;
                    set_palette_bgr(
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 2], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 1], scale) + 32768) >> 16),
                        (unsigned char)((fixed_multiply_rounded(((int *)normalized_menu_palette)[color * 3 + 0], scale) + 32768) >> 16),
                        (unsigned char)color);
                }
            }
            if (network_join_ready == 1 && network_io_mode != 2) {
                network_io_mode = 0;
                multiplayer_enabled = 0;
            }
            network_menu_ready = 0;
            network_join_ready = 0;
            racing_menu_reveal_pending = 0;
            multiplayer_menu_audio_active = 0;
            multiplayer_menu_idle = 1;
            if (multiplayer_results_pending) {
                read_key();
                read_extended_key();
                key = 0;
                while (key != KEY_ESC && key != KEY_ENTER && key != KEY_KP_ENTER) {
                    key = read_key();
                    update_menu_frame();
                    update_menu_frame();
                }
                read_key();
                read_extended_key();
                multiplayer_results_pending = 0;
                network_track_index = 0;
                memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 283 * 640);
                draw_menu_section(0, 0);
                draw_menu_section(2, 1);
                present_menu_buffer();
            }
        }
        if (!racing_menu_reveal_pending)
            present_menu_buffer();
        else {
            menu_screen_buffer = menu_primary_buffer;
            wipe_menu_background();
            present_title_buffer();
            racing_menu_reveal_pending = 0;
        }
        choice = select_menu_item(2);
        switch (choice) {
        case 0:
            network_connected = 0;
            answer = strcmp(network_init_label, "Continue Current Game");
            if (!answer) {
                enter_shop();
                racing_menu_reveal_pending = 1;
            } else
                configure_multiplayer_game(answer);
            break;
        case 1:
            network_connected = 0;
            if (!strcmp(network_join_label, "Abort Current Game")) {
                draw_menu_section(2, 0);
                draw_menu_box(170, 220, 300, 80, 1);
                draw_bitmap_text(small_font_white, notice_font_widths, "Abort current game?", 0x23ada);
                color = 1;
                answer = confirm_menu_action(180, 258, 1, &color);
                if (color && answer) {
                    for (item = 0; item < 21; ++item) {
                        strcpy(menu_text[item], menu_text[item + 1]);
                        menu_item_states[item] = menu_item_states[item + 1];
                    }
                    strcpy(menu_text[21], "-- ");
                    strcat(menu_text[21], player_profiles[current_profile].name);
                    strcat(menu_text[21], " aborted current netgame.");
                    menu_item_states[21] = 0;
                    write_network_message((const unsigned char *)menu_text[21], 100, 20);
                    draw_lower_menu_items();
                    initialize_multiplayer_menu();
                    network_menu_ready = 0;
                    reset_menu_state();
                }
            } else {
                if (network_io_mode == 2)
                    join_network_game();
                else
                    wait_serial_game();
            }
            break;
        case 2:
            network_connected = 0;
            toggle_network_connection();
            break;
        case 3:
            network_connected = 0;
            toggle_serial_connection();
            break;
        case 4:
            network_connected = 0;
            dial_modem();
            break;
        case 5:
            network_connected = 0;
            answer_modem();
            break;
        case 6:
            configure_serial_port(choice);
            break;
        case 7:
            choice = -1;
            menu_layouts[2].selection = 0;
            while (!menu_item_enabled[2][menu_layouts[2].selection]) {
                if (menu_layouts[2].selection < menu_layouts[2].item_count - 1)
                    ++menu_layouts[2].selection;
                else
                    menu_layouts[2].selection = 0;
            }
            network_connected = 0;
            break;
        }
    }
    network_connected = 0;
}
