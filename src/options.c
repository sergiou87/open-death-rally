#include <string.h>
#include "drally.h"
#include "glyphs.h"
#include "platform/platform.h"
#include <stdio.h>
#include <stdlib.h>
#include "assets.h"
#include "cfgdefs.h"
#include "network.h"
#include "controls.h"
#include "blit.h"
#include "profile.h"
#include "palette.h"
#include "fixed.h"
#include "soundcfg.h"
#include "platform/platform.h"
#include "splitscreen.h"

#pragma function(inp)
#include "blit.h"
#include "soundcfg.h"

static int measure_big_text(const char *text)
{
    int index;
    int width = 0;

    for (index = 0; index < (int)strlen(text); ++index)
        width += (unsigned char)help_font_widths[(unsigned char)text[index] - 30];
    return width;
}

int check_serial_port(int port)
{
    if (!probe_serial_port(port)) {
        show_connection_error(1);
        return 0;
    }
    return 1;
}

void configure_serial_port(int choice)
{
    char text[80];
    int port, count;

    while (choice != -1) {
        memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
        draw_menu_section(0, 0);
        draw_menu_section(2, 0);
        draw_menu_section(7, 1);
        present_menu_buffer();
        choice = select_menu_item(7);
        switch (choice) {
        case 0:
            if (check_serial_port(0x3f8)) {
                draw_menu_section(7, 0);
                draw_menu_box(76, 222, 506, 50, 1);
                draw_bitmap_text(big_font_white, help_font_widths,
                                 "Standard COM1 activated.", 0x23cd6);
                present_title_buffer();
                for (count = 0; count < 50; ++count)
                    wait_for_tick();
                selected_com_port = 0;
                network_serial_port = 0x3f8;
                network_serial_irq = 4;
                read_extended_key();
                read_key();
                choice = -1;
            }
            break;
        case 1:
            if (check_serial_port(0x2f8)) {
                count = 0;
                draw_menu_section(7, 0);
                draw_menu_box(76, 222, 506, 50, 1);
                draw_bitmap_text(big_font_white, help_font_widths,
                                 "Standard COM2 activated.", 0x23cd6);
                present_title_buffer();
                for (; count < 50; ++count)
                    wait_for_tick();
                selected_com_port = 1;
                network_serial_port = 0x2f8;
                network_serial_irq = 3;
                read_extended_key();
                read_key();
                choice = -1;
            }
            break;
        case 2:
            if (check_serial_port(0x3e8)) {
                draw_menu_section(7, 0);
                draw_menu_box(76, 222, 506, 50, 1);
                draw_bitmap_text(big_font_white, help_font_widths,
                                 "Standard COM3 activated.", 0x23cd6);
                present_title_buffer();
                for (count = 0; count < 50; ++count)
                    wait_for_tick();
                selected_com_port = 2;
                network_serial_port = 0x3e8;
                network_serial_irq = 4;
                read_extended_key();
                read_key();
                choice = -1;
            }
            break;
        case 3:
            if (check_serial_port(0x2e8)) {
                draw_menu_section(7, 0);
                draw_menu_box(76, 222, 506, 50, 1);
                draw_bitmap_text(big_font_white, help_font_widths,
                                 "Standard COM4 activated.", 0x23cd6);
                present_title_buffer();
                for (count = 0; count < 50; ++count)
                    wait_for_tick();
                selected_com_port = 3;
                network_serial_port = 0x2e8;
                network_serial_irq = 3;
                read_extended_key();
                read_key();
                choice = -1;
            }
            break;
        case 4:
            draw_menu_section(7, 0);
            draw_menu_box(82, 225, 484, 66, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Enter the Custom COM-port base address (in hex)?", 0x2445c);
            present_title_buffer();
            itoa(network_serial_port, text, 16);
            strupr(text);
            if (edit_save_label(text, 92, 248, input_hex_characters, 3, 320, 1, 1, 0)) {
                sscanf(text, "%x", &port);
                network_serial_port = port;
                read_extended_key();
                read_key();
                if (check_serial_port(network_serial_port)) {
                    draw_menu_box(82, 225, 484, 66, 1);
                    draw_bitmap_text(small_font_white, notice_font_widths,
                                     "Enter the Custom COM-port IRQ (in decimal)?", 0x2445c);
                    present_title_buffer();
                    itoa(network_serial_irq, text, 10);
                    strupr(text);
                    if (edit_save_label(text, 92, 248, input_decimal_characters, 2, 320, 1, 1, 0)) {
                        sscanf(text, "%i", &network_serial_irq);
                        selected_com_port = 4;
                        read_extended_key();
                        read_key();
                        memcpy(menu_screen_buffer + 105 * 640, menu_background + 105 * 640, 262 * 640);
                        draw_menu_section(0, 0);
                        draw_menu_section(2, 0);
                        draw_menu_section(7, 0);
                        draw_menu_box(76, 222, 506, 50, 1);
                        draw_bitmap_text(big_font_white, help_font_widths,
                                         "Custom COM-port activated.", 0x23cd6);
                        present_title_buffer();
                        for (count = 0; count < 50; ++count)
                            wait_for_tick();
                        read_extended_key();
                        read_key();
                        choice = -1;
                    }
                }
            }
            break;
        case 5:
            draw_menu_section(7, 0);
            draw_menu_box(46, 250, 544, 79, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Enter modem initial string?", 0x28f42);
            present_menu_buffer();
            edit_modem_string(modem_reset_command, 66, 278, input_modem_characters,
                              20, 475, 1, 1);
            break;
        case 6:
            modem_tone_dialing = !modem_tone_dialing;
            if (modem_tone_dialing)
                strcpy(menu_labels[7][6], "Tone Dialing");
            else
                strcpy(menu_labels[7][6], "Pulse Dialing");
            break;
        case 7:
            choice = -1;
            break;
        }
    }
    configuration_serial_port = selected_com_port;
}

void initialize_control_names(void)
{
    int key;

    strcpy(joystick_names[joystick_cancel_action], "-           ");
    strcpy(joystick_names[joystick_actions[0]], GLYPH_TOK_DPAD_LEFT "           ");
    strcpy(joystick_names[joystick_actions[1]], GLYPH_TOK_DPAD_RIGHT "           ");
    strcpy(joystick_names[joystick_actions[2]], GLYPH_TOK_DPAD_UP "           ");
    strcpy(joystick_names[joystick_actions[3]], GLYPH_TOK_DPAD_DOWN "           ");
    strcpy(joystick_names[joystick_actions[4]], GLYPH_TOK_CONFIRM "           ");
    strcpy(joystick_names[joystick_actions[5]], GLYPH_TOK_BACK "           ");
    strcpy(joystick_names[joystick_actions[6]], GLYPH_TOK_EDIT "           ");
    strcpy(joystick_names[joystick_actions[7]], GLYPH_TOK_ALT "           ");
    strcpy(joystick_names[joystick_actions[8]], GLYPH_TOK_LB "           ");
    strcpy(joystick_names[joystick_actions[9]], GLYPH_TOK_RB "           ");
    strcpy(joystick_names[joystick_actions[10]], GLYPH_TOK_LT "           ");
    strcpy(joystick_names[joystick_actions[11]], GLYPH_TOK_RT "           ");
    for (key = 0; key < 256; ++key)
        strcpy(keyboard_names[key], "UNAVAILABLE ");
    strcpy(keyboard_names[1], "esc         ");
    strcpy(keyboard_names[2], "1           ");
    strcpy(keyboard_names[3], "2           ");
    strcpy(keyboard_names[4], "3           ");
    strcpy(keyboard_names[5], "4           ");
    strcpy(keyboard_names[6], "5           ");
    strcpy(keyboard_names[7], "6           ");
    strcpy(keyboard_names[8], "7           ");
    strcpy(keyboard_names[9], "8           ");
    strcpy(keyboard_names[10], "9           ");
    strcpy(keyboard_names[11], "0           ");
    strcpy(keyboard_names[12], "minus       ");
    strcpy(keyboard_names[13], "equal       ");
    strcpy(keyboard_names[14], "backspace   ");
    strcpy(keyboard_names[15], "tab         ");
    strcpy(keyboard_names[16], "q           ");
    strcpy(keyboard_names[17], "w           ");
    strcpy(keyboard_names[18], "e           ");
    strcpy(keyboard_names[19], "r           ");
    strcpy(keyboard_names[20], "t           ");
    strcpy(keyboard_names[21], "y           ");
    strcpy(keyboard_names[22], "u           ");
    strcpy(keyboard_names[23], "i           ");
    strcpy(keyboard_names[24], "o           ");
    strcpy(keyboard_names[25], "p           ");
    strcpy(keyboard_names[26], "left bracket");
    strcpy(keyboard_names[27], "right bracket");
    strcpy(keyboard_names[28], "enter       ");
    strcpy(keyboard_names[29], "left control");
    strcpy(keyboard_names[30], "a           ");
    strcpy(keyboard_names[31], "s           ");
    strcpy(keyboard_names[32], "d           ");
    strcpy(keyboard_names[33], "f           ");
    strcpy(keyboard_names[34], "g           ");
    strcpy(keyboard_names[35], "h           ");
    strcpy(keyboard_names[36], "j           ");
    strcpy(keyboard_names[37], "k           ");
    strcpy(keyboard_names[38], "l           ");
    strcpy(keyboard_names[39], "semicolon   ");
    strcpy(keyboard_names[40], "tick        ");
    strcpy(keyboard_names[41], "apostrophe  ");
    strcpy(keyboard_names[42], "left shift  ");
    strcpy(keyboard_names[43], "backslash   ");
    strcpy(keyboard_names[44], "z           ");
    strcpy(keyboard_names[45], "x           ");
    strcpy(keyboard_names[46], "c           ");
    strcpy(keyboard_names[47], "v           ");
    strcpy(keyboard_names[48], "b           ");
    strcpy(keyboard_names[49], "n           ");
    strcpy(keyboard_names[50], "m           ");
    strcpy(keyboard_names[51], "comma       ");
    strcpy(keyboard_names[52], "period      ");
    strcpy(keyboard_names[53], "slash       ");
    strcpy(keyboard_names[54], "right shift ");
    strcpy(keyboard_names[55], "keypad-star ");
    strcpy(keyboard_names[56], "left alt    ");
    strcpy(keyboard_names[57], "space       ");
    strcpy(keyboard_names[58], "capslock    ");
    strcpy(keyboard_names[59], "f1          ");
    strcpy(keyboard_names[60], "f2          ");
    strcpy(keyboard_names[61], "f3          ");
    strcpy(keyboard_names[62], "f4          ");
    strcpy(keyboard_names[63], "f5          ");
    strcpy(keyboard_names[64], "f6          ");
    strcpy(keyboard_names[65], "f7          ");
    strcpy(keyboard_names[66], "f8          ");
    strcpy(keyboard_names[67], "f9          ");
    strcpy(keyboard_names[68], "f10         ");
    strcpy(keyboard_names[69], "numlock     ");
    strcpy(keyboard_names[70], "scrolllock  ");
    strcpy(keyboard_names[71], "keypad-7    ");
    strcpy(keyboard_names[72], "keypad-8    ");
    strcpy(keyboard_names[73], "keypad-9    ");
    strcpy(keyboard_names[74], "keypad-minus");
    strcpy(keyboard_names[75], "keypad-4    ");
    strcpy(keyboard_names[76], "keypad-5    ");
    strcpy(keyboard_names[77], "keypad-6    ");
    strcpy(keyboard_names[78], "keypad-plus ");
    strcpy(keyboard_names[79], "keypad-1    ");
    strcpy(keyboard_names[80], "keypad-2    ");
    strcpy(keyboard_names[81], "keypad-3    ");
    strcpy(keyboard_names[82], "keypad-0    ");
    strcpy(keyboard_names[83], "keypad-del  ");
    strcpy(keyboard_names[84], "sysreq      ");
    strcpy(keyboard_names[87], "f11         ");
    strcpy(keyboard_names[88], "f12         ");
    strcpy(keyboard_names[156], "keypad-enter");
    strcpy(keyboard_names[157], "right control");
    strcpy(keyboard_names[181], "keypad-slash");
    strcpy(keyboard_names[183], "prtsc       ");
    strcpy(keyboard_names[183], "printscr    ");
    strcpy(keyboard_names[184], "right alt   ");
    strcpy(keyboard_names[199], "home        ");
    strcpy(keyboard_names[200], "up arrow    ");
    strcpy(keyboard_names[201], "page up     ");
    strcpy(keyboard_names[203], "left arrow  ");
    strcpy(keyboard_names[205], "right arrow ");
    strcpy(keyboard_names[207], "end         ");
    strcpy(keyboard_names[208], "down arrow  ");
    strcpy(keyboard_names[209], "page down   ");
    strcpy(keyboard_names[210], "ins         ");
    strcpy(keyboard_names[211], "del         ");
    strcpy(menu_labels[6][0], "Accelerate    ");
    strcpy(menu_labels[6][1], "Brake        ");
    strcpy(menu_labels[6][2], "Steer Left    \xfa\xfa");
    strcpy(menu_labels[6][3], "Steer Right   \xfa\xfa\xfa\xfa\xfa\xfa");
    strcpy(menu_labels[6][4], "Turbo Boost  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
    strcpy(menu_labels[6][5], "Machine Gun  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
    strcpy(menu_labels[6][6], "Drop Mine    \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
    strcpy(menu_labels[6][7], "Horn        \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
    strcat(menu_labels[6][0], keyboard_names[keyboard_accelerate]);
    strcat(menu_labels[6][1], keyboard_names[keyboard_brake]);
    strcat(menu_labels[6][2], keyboard_names[keyboard_left]);
    strcat(menu_labels[6][3], keyboard_names[keyboard_right]);
    strcat(menu_labels[6][4], keyboard_names[keyboard_turbo]);
    strcat(menu_labels[6][5], keyboard_names[keyboard_gun]);
    strcat(menu_labels[6][6], keyboard_names[keyboard_mine]);
    strcat(menu_labels[6][7], keyboard_names[keyboard_horn]);
    strcpy(menu_labels[8][0], "Accelerate    ");
    strcpy(menu_labels[8][1], "Brake        ");
    strcpy(menu_labels[8][2], "Steer Left    \xfa\xfa");
    strcpy(menu_labels[8][3], "Steer Right   \xfa\xfa\xfa\xfa\xfa\xfa");
    strcpy(menu_labels[8][4], "Turbo Boost  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
    strcpy(menu_labels[8][5], "Machine Gun  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
    strcpy(menu_labels[8][6], "Drop Mine    \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
    strcat(menu_labels[8][0], joystick_names[joystick_accelerate]);
    strcat(menu_labels[8][1], joystick_names[joystick_brake]);
    strcat(menu_labels[8][2], joystick_names[joystick_left]);
    strcat(menu_labels[8][3], joystick_names[joystick_right]);
    strcat(menu_labels[8][4], joystick_names[joystick_turbo]);
    strcat(menu_labels[8][5], joystick_names[joystick_gun]);
    strcat(menu_labels[8][6], joystick_names[joystick_mine]);
}

int check_keyboard_controls(int unused)
{
    struct ReservedKeys { unsigned char codes[15]; };
    extern struct ReservedKeys reserved_keyboard_keys;
    struct ReservedKeys reserved = reserved_keyboard_keys;
    unsigned char invalid = 0, item;
    char text[40];

    keyboard_brake = keyboard_brake;
    for (item = 0; item < 15; ++item) {
        if (reserved.codes[item] == keyboard_accelerate
                || keyboard_brake == reserved.codes[item]
                || reserved.codes[item] == keyboard_left
                || reserved.codes[item] == keyboard_right
                || reserved.codes[item] == keyboard_turbo
                || reserved.codes[item] == keyboard_gun
                || reserved.codes[item] == keyboard_mine
                || reserved.codes[item] == keyboard_horn)
            invalid = 1;
    }
    if (keyboard_accelerate == keyboard_brake
            || keyboard_accelerate == keyboard_left
            || keyboard_accelerate == keyboard_right
            || keyboard_accelerate == keyboard_turbo
            || keyboard_accelerate == keyboard_gun
            || keyboard_accelerate == keyboard_mine
            || keyboard_accelerate == keyboard_horn
            || keyboard_brake == keyboard_left
            || keyboard_brake == keyboard_right
            || keyboard_brake == keyboard_turbo
            || keyboard_brake == keyboard_gun
            || keyboard_brake == keyboard_mine
            || keyboard_brake == keyboard_horn
            || keyboard_left == keyboard_right
            || keyboard_left == keyboard_turbo
            || keyboard_left == keyboard_gun
            || keyboard_left == keyboard_mine
            || keyboard_left == keyboard_horn
            || keyboard_right == keyboard_turbo
            || keyboard_right == keyboard_gun
            || keyboard_right == keyboard_mine
            || keyboard_right == keyboard_horn
            || keyboard_turbo == keyboard_gun
            || keyboard_turbo == keyboard_mine
            || keyboard_turbo == keyboard_horn
            || keyboard_gun == keyboard_mine
            || keyboard_gun == keyboard_horn
            || keyboard_mine == keyboard_horn
            || invalid == 1) {
        memcpy(menu_saved_screen, menu_screen_buffer, 640 * 480);
        draw_menu_box(26, 194, 595, 86, 1);
        strcpy(text, "Invalid key configuration!");
        draw_bitmap_text(big_font_white, help_font_widths, text,
                         0x1fcc2 - measure_half_text(text));
        {
            char prompt[48];
            format_press_any_prompt_with_widths(prompt, sizeof(prompt), " to re-enter.",
                                                help_font_widths);
            draw_bitmap_text(big_font_white, help_font_widths, prompt,
                             0x24bdf);
        }
        present_menu_buffer();
        play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
        read_key();
        read_extended_key();
        while (!read_continue_input()) {
        }
        read_key();
        read_extended_key();
        memcpy(menu_screen_buffer, menu_saved_screen, 640 * 480);
        present_menu_buffer();
        return 1;
    }
    return 0;
}

void configure_keyboard(void)
{
    int choice;
    int x = 295, y = 121;

    initialize_control_names();
    while (choice != -1) {
        memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
        draw_menu_section(0, 0);
        draw_menu_section(3, 0);
        draw_menu_section(6, 1);
        present_menu_buffer();
        choice = select_menu_item(6);
        switch (choice) {
        case 0:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for accelerate...", (y + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_accelerate = read_key();
            } while (keyboard_accelerate == 0 || keyboard_accelerate == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][0], "Accelerate    ");
            strcat(menu_labels[6][0], keyboard_names[keyboard_accelerate]);
            break;
        case 1:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y + 28, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for brake...", (y + 28 + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_brake = read_key();
            } while (keyboard_brake == 0 || keyboard_brake == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][1], "Brake        ");
            strcat(menu_labels[6][1], keyboard_names[keyboard_brake]);
            break;
        case 2:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y + 56, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for left steer...", (y + 56 + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_left = read_key();
            } while (keyboard_left == 0 || keyboard_left == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][2], "Steer Left    \xfa\xfa");
            strcat(menu_labels[6][2], keyboard_names[keyboard_left]);
            break;
        case 3:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y + 84, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for right steer...", (y + 84 + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_right = read_key();
            } while (keyboard_right == 0 || keyboard_right == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][3], "Steer Right   \xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[6][3], keyboard_names[keyboard_right]);
            break;
        case 4:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y + 112, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for turbo boost...", (y + 112 + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_turbo = read_key();
            } while (keyboard_turbo == 0 || keyboard_turbo == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][4], "Turbo Boost  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[6][4], keyboard_names[keyboard_turbo]);
            break;
        case 5:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y + 140, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for machine gun...", (y + 140 + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_gun = read_key();
            } while (keyboard_gun == 0 || keyboard_gun == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][5], "Machine Gun  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[6][5], keyboard_names[keyboard_gun]);
            break;
        case 6:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y + 168, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for drop mine...", (y + 168 + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_mine = read_key();
            } while (keyboard_mine == 0 || keyboard_mine == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][6], "Drop Mine    \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[6][6], keyboard_names[keyboard_mine]);
            break;
        case 7:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(6, 0);
            draw_menu_box(x, y + 196, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Press a key for horn...", (y + 196 + 13) * 640 + x + 10);
            present_menu_buffer();
            do {
                keyboard_horn = read_key();
            } while (keyboard_horn == 0 || keyboard_horn == 0xaa);
            read_extended_key();
            read_key();
            strcpy(menu_labels[6][7], "Horn        \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[6][7], keyboard_names[keyboard_horn]);
            break;
        case -1:
        case 8:
            if (check_keyboard_controls(0) == 1) {
                choice = -2;
            } else if (choice == 8) {
                menu_layouts[6].selection = 0;
                choice = -1;
                while (!menu_item_enabled[6][menu_layouts[6].selection]) {
                    if (menu_layouts[6].selection < menu_layouts[6].item_count - 1)
                        ++menu_layouts[6].selection;
                    else
                        menu_layouts[6].selection = 0;
                }
            }
            break;
        }
    }
}

int check_gamepad_controls(int unused)
{
    unsigned char invalid = 0;
    char text[40];

    if (joystick_accelerate != joystick_cancel_action
            && (joystick_accelerate == joystick_brake
                || joystick_accelerate == joystick_left
                || joystick_accelerate == joystick_right
                || joystick_accelerate == joystick_turbo
                || joystick_accelerate == joystick_gun
                || joystick_accelerate == joystick_mine))
        invalid = 1;
    if (joystick_brake != joystick_cancel_action
            && (joystick_brake == joystick_left
                || joystick_brake == joystick_right
                || joystick_brake == joystick_turbo
                || joystick_brake == joystick_gun
                || joystick_brake == joystick_mine))
        invalid = 1;
    if (joystick_left != joystick_cancel_action
            && (joystick_left == joystick_right
                || joystick_left == joystick_turbo
                || joystick_left == joystick_gun
                || joystick_left == joystick_mine))
        invalid = 1;
    if (joystick_right != joystick_cancel_action
            && (joystick_right == joystick_turbo
                || joystick_right == joystick_gun
                || joystick_right == joystick_mine))
        invalid = 1;
    if (joystick_turbo != joystick_cancel_action
            && (joystick_turbo == joystick_gun
                || joystick_turbo == joystick_mine))
        invalid = 1;
    if (joystick_gun != joystick_cancel_action && joystick_gun == joystick_mine)
        invalid = 1;
    if (invalid == 1) {
        memcpy(menu_saved_screen, menu_screen_buffer, 640 * 480);
        draw_menu_box(26, 194, 595, 86, 1);
        strcpy(text, "Invalid gamepad configuration!");
        draw_bitmap_text(big_font_white, help_font_widths, text,
                         0x1fcc2 - measure_half_text(text));
        {
            char prompt[48];
            format_press_any_prompt_with_widths(prompt, sizeof(prompt), " to re-enter.",
                                                help_font_widths);
            draw_bitmap_text(big_font_white, help_font_widths, prompt,
                             0x24bdf);
        }
        present_menu_buffer();
        play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
        read_key();
        read_extended_key();
        while (!read_continue_input()) {
        }
        read_key();
        read_extended_key();
        memcpy(menu_screen_buffer, menu_saved_screen, 640 * 480);
        present_menu_buffer();
        return 1;
    }
    return 0;
}

unsigned char wait_joystick_action(void)
{
    unsigned char action, key;
    int frame;

    joystick_wait_active = 1;
    action = 0xff;
    frame = 0;
    do {
        update_menu_frame();
        if (joystick_enabled > 0) {
            read_joystick();
            if (frame > 15) {
                if (joystick_center_x - 50 > joystick_raw_x) {
                    action = joystick_actions[0];
                }
                if (joystick_center_x + 50 < joystick_raw_x) {
                    action = joystick_actions[1];
                }
                if (joystick_center_y - 50 > joystick_raw_y) {
                    action = joystick_actions[2];
                }
                if (joystick_center_y + 50 < joystick_raw_y) {
                    action = joystick_actions[3];
                }
                if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_1)) {
                    action = joystick_actions[4];
                }
                if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_2)) {
                    action = joystick_actions[5];
                }
                if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_3)) {
                    action = joystick_actions[6];
                }
                if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_4)) {
                    action = joystick_actions[7];
                }
                if (platform_input_is_button_down(PLATFORM_BTN_LB)) {
                    action = joystick_actions[8];
                }
                if (platform_input_is_button_down(PLATFORM_BTN_RB)) {
                    action = joystick_actions[9];
                }
                if (platform_input_is_button_down(PLATFORM_BTN_LT)) {
                    action = joystick_actions[10];
                }
                if (platform_input_is_button_down(PLATFORM_BTN_RT)) {
                    action = joystick_actions[11];
                }
            }
        }
        key = read_key();
        if (key == KEY_ENTER || key == KEY_KP_ENTER || key == KEY_ESC) {
            action = joystick_cancel_action;
        }
        ++frame;
    } while (action == 0xff);
    joystick_wait_active = 0;
    return action;
}

void configure_gamepad(void)
{
    int choice;
    int x = 295, y = 121;

    initialize_control_names();
    while (choice != -1) {
        memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
        draw_menu_section(0, 0);
        draw_menu_section(3, 0);
        draw_menu_section(8, 1);
        present_menu_buffer();
        choice = select_menu_item(8);
        switch (choice) {
        case 0:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(8, 0);
            draw_menu_box(x, y, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Move gamepad for accelerate...", (y + 13) * 640 + x + 10);
            present_menu_buffer();
            joystick_accelerate = wait_joystick_action();
            read_extended_key();
            read_key();
            strcpy(menu_labels[8][0], "Accelerate    ");
            strcat(menu_labels[8][0], joystick_names[joystick_accelerate]);
            break;
        case 1:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(8, 0);
            draw_menu_box(x, y + 28, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Move gamepad for brake...", (y + 28 + 13) * 640 + x + 10);
            present_menu_buffer();
            joystick_brake = wait_joystick_action();
            read_extended_key();
            read_key();
            strcpy(menu_labels[8][1], "Brake        ");
            strcat(menu_labels[8][1], joystick_names[joystick_brake]);
            break;
        case 2:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(8, 0);
            draw_menu_box(x, y + 56, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Move gamepad for left steer...", (y + 56 + 13) * 640 + x + 10);
            present_menu_buffer();
            joystick_left = wait_joystick_action();
            read_extended_key();
            read_key();
            strcpy(menu_labels[8][2], "Steer Left    \xfa\xfa");
            strcat(menu_labels[8][2], joystick_names[joystick_left]);
            break;
        case 3:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(8, 0);
            draw_menu_box(x, y + 84, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Move gamepad for right steer...", (y + 84 + 13) * 640 + x + 10);
            present_menu_buffer();
            joystick_right = wait_joystick_action();
            read_extended_key();
            read_key();
            strcpy(menu_labels[8][3], "Steer Right   \xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[8][3], joystick_names[joystick_right]);
            break;
        case 4:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(8, 0);
            draw_menu_box(x, y + 112, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Move gamepad for turbo boost...", (y + 112 + 13) * 640 + x + 10);
            present_menu_buffer();
            joystick_turbo = wait_joystick_action();
            read_extended_key();
            read_key();
            strcpy(menu_labels[8][4], "Turbo Boost  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[8][4], joystick_names[joystick_turbo]);
            break;
        case 5:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(8, 0);
            draw_menu_box(x, y + 140, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Move gamepad  for machine gun...", (y + 140 + 13) * 640 + x + 10);
            present_menu_buffer();
            joystick_gun = wait_joystick_action();
            read_extended_key();
            read_key();
            strcpy(menu_labels[8][5], "Machine Gun  \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[8][5], joystick_names[joystick_gun]);
            break;
        case 6:
            draw_menu_section(0, 0);
            draw_menu_section(3, 0);
            draw_menu_section(8, 0);
            draw_menu_box(x, y + 168, 323, 48, 1);
            draw_bitmap_text(small_font_white, notice_font_widths,
                             "Move gamepad for drop mine...", (y + 168 + 13) * 640 + x + 10);
            present_menu_buffer();
            joystick_mine = wait_joystick_action();
            read_extended_key();
            read_key();
            strcpy(menu_labels[8][6], "Drop Mine    \xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa\xfa");
            strcat(menu_labels[8][6], joystick_names[joystick_mine]);
            break;
        case -1:
        case 7:
            if (check_gamepad_controls(0) == 1) {
                choice = -2;
            } else if (choice == 7) {
                menu_layouts[8].selection = 0;
                choice = -1;
                while (!menu_item_enabled[8][menu_layouts[8].selection]) {
                    if (menu_layouts[8].selection < menu_layouts[8].item_count - 1)
                        ++menu_layouts[8].selection;
                    else
                        menu_layouts[8].selection = 0;
                }
            }
            break;
        }
    }
}

void show_gamepad_error(void)
{
    play_sound_effect(1, 29, 0, menu_sound_volume, gamepad_error_pitch, MIXER_PAN_CENTER);
    memcpy(menu_screen_buffer + 0x10680, menu_background + 0x10680, 0x28f00);
    draw_menu_section(0, 0);
    draw_menu_section(3, 0);
    draw_menu_box(28, 198, 595, 86, 1);
    draw_bitmap_text(big_font_white, help_font_widths, "Gamepad not detected!", 0x2088c);
    {
        char prompt[48];
        format_press_any_prompt_with_widths(prompt, sizeof(prompt), " to continue.",
                                            help_font_widths);
        draw_bitmap_text(big_font_white, help_font_widths, prompt, 0x25861);
    }
    present_title_buffer();
    read_key();
    read_extended_key();
    while (!read_continue_input()) {
    }
    read_key();
    read_extended_key();
}

extern int race_shadows_enabled;
extern int track_decorations_enabled;
extern int race_hud_minimized;

static void run_display_menu(void)
{
    enum {
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        DISP_WINDOW_MODE = 0,
        DISP_RESOLUTION,
        DISP_SCALING,
#else
        DISP_SCALING = 0,
#endif
        DISP_SHOW_FPS,
        DISP_SHADOWS,
        DISP_TRACK_DETAILS,
        DISP_STATUS_BAR,
        DISP_PREV
    };
    int choice = 0;

    while (choice != -1 && !menu_cancel_requested) {
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        PlatformWindowMode wmode = platform_video_get_window_mode();
        int is_exclusive = (wmode == PLATFORM_WINDOW_FULLSCREEN);
        int win_w = 0, win_h = 0;
        platform_video_get_resolution(&win_w, &win_h);
        menu_item_enabled[9][DISP_RESOLUTION] = is_exclusive ? 1 : 0;
        snprintf(menu_labels[9][DISP_WINDOW_MODE], 50, "Window Mode: %s",
                 platform_video_window_mode_name(wmode));
        if (is_exclusive) {
            snprintf(menu_labels[9][DISP_RESOLUTION], 50, "Resolution: %dx%d",
                     win_w, win_h);
        } else if (wmode == PLATFORM_WINDOW_BORDERLESS) {
            snprintf(menu_labels[9][DISP_RESOLUTION], 50, "Resolution: Native");
        } else {
            snprintf(menu_labels[9][DISP_RESOLUTION], 50, "Resolution: Window");
        }
#endif
        snprintf(menu_labels[9][DISP_SCALING], 50, "Scaling: %s",
                 platform_video_scaling_mode_name(platform_video_get_scaling_mode()));
        snprintf(menu_labels[9][DISP_SHOW_FPS], 50, "Show FPS: %s",
                 platform_video_get_show_fps() ? "On" : "Off");
        snprintf(menu_labels[9][DISP_SHADOWS], 50, "Shadows: %s",
                 race_shadows_enabled ? "On" : "Off");
        snprintf(menu_labels[9][DISP_TRACK_DETAILS], 50, "Track Details: %s",
                 track_decorations_enabled ? "On" : "Off");
        snprintf(menu_labels[9][DISP_STATUS_BAR], 50, "Status Bar: %s",
                 race_hud_minimized ? "On" : "Off");
        memcpy(menu_screen_buffer + 0xd200, menu_background + 0xd200, 0x2c380);
        draw_menu_section(0, 0);
        draw_menu_section(3, 0);
        draw_menu_section(9, 1);
        present_title_buffer();
        choice = select_menu_item(9);
        switch (choice) {
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        case DISP_WINDOW_MODE: {
            int next_wmode = ((int)platform_video_get_window_mode() + 1) % PLATFORM_WINDOW_MODE_COUNT;
            platform_video_set_window_mode((PlatformWindowMode)next_wmode);
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        }
        case DISP_RESOLUTION: {
            int count = platform_video_get_resolution_count();
            if (platform_video_get_window_mode() == PLATFORM_WINDOW_FULLSCREEN && count > 0) {
                int next = (platform_video_get_resolution_index() + 1) % count;
                platform_video_set_resolution_index(next);
            }
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        }
#endif
        case DISP_SCALING: {
            int next_mode = ((int)platform_video_get_scaling_mode() + 1) % PLATFORM_SCALING_COUNT;
            platform_video_set_scaling_mode((PlatformScalingMode)next_mode);
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        }
        case DISP_SHOW_FPS:
            platform_video_set_show_fps(!platform_video_get_show_fps());
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        case DISP_SHADOWS:
            race_shadows_enabled = !race_shadows_enabled;
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        case DISP_TRACK_DETAILS:
            track_decorations_enabled = !track_decorations_enabled;
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        case DISP_STATUS_BAR:
            race_hud_minimized = !race_hud_minimized;
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        case DISP_PREV:
            choice = -1;
            menu_layouts[9].selection = 0;
            while (!menu_item_enabled[9][menu_layouts[9].selection]) {
                if (menu_layouts[9].selection < menu_layouts[9].item_count - 1)
                    ++menu_layouts[9].selection;
                else
                    menu_layouts[9].selection = 0;
            }
            break;
        }
    }
    save_configuration();
}

void run_options_menu(void)
{
    enum {
        OPT_MUSIC = 0,
        OPT_EFFECT = 1,
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        OPT_KEYBOARD,
#endif
        OPT_GAMEPAD,
        OPT_DISPLAY,
        OPT_PREV
    };
    int effect_vol, music_vol, choice, row;
    unsigned char key[2];
    char text[10];

    music_vol = music_volume / 512;
    effect_vol = menu_sound_volume / 512;
    choice = 0;
    while (choice != -1 && !menu_cancel_requested) {
        memcpy(menu_screen_buffer + 0xd200, menu_background + 0xd200, 0x2c380);
        draw_menu_section(0, 0);
        draw_menu_section(3, 1);
        present_title_buffer();
        choice = select_menu_item(3);
        switch (choice) {
        case 0:
            draw_menu_section(3, 0);
            draw_menu_box(214, 218, 330, 70, 1);
            draw_bitmap_text(small_font_white, notice_font_widths, "Adjust music volume:", 0x235e0);
            copy_menu_frame_pixels(menu_screen_buffer + 0x2723a, music_slider_graphic, 172, 24);
            present_title_buffer();
            key[0] = 0;
            while (key[0] != 0x1c && key[0] != 0x9c && key[0] != 1 && !menu_cancel_requested) {
                key[0] = read_slider_key();
                if (key[0] == 0xcb && music_vol > 0)
                    music_vol -= 2;
                if (key[0] == 0x4b && music_vol > 0)
                    music_vol -= 2;
                if (key[0] == 0xcd && music_vol < 128)
                    music_vol += 2;
                if (key[0] == 0x4d && music_vol < 128)
                    music_vol += 2;
                if (key[0] == 0x3b && multiplayer_enabled)
                    show_menu_chat();
                for (row = 0; row < 30; ++row)
                    memset(menu_screen_buffer + (row + 246) * 640 + 220, 196, 275);
                copy_menu_frame_pixels(menu_screen_buffer + 0x2723a, music_slider_graphic, 172, 24);
                copy_menu_frame_pixels(menu_screen_buffer + 0x2723a + music_vol + 15, volume_cursor_graphic, 10, 24);
                present_menu_rectangle(0x27247 + music_vol, menu_screen_buffer + 0x2723a + music_vol + 13, 14, 24);
                itoa((int)(music_vol * 0.78125), text, 10);
                strcat(text, "%");
                draw_bitmap_text(big_font_white, help_font_widths, text, 0x265b5 - measure_big_text(text));
                present_menu_rectangle(0x26560, menu_screen_buffer + 0x26560, 120, 32);
                set_music_gain(music_vol * 512);
                update_menu_frame();
            }
            music_volume = music_vol * 512;
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
        case 1:
            draw_menu_section(3, 0);
            draw_menu_box(214, 218, 330, 70, 1);
            draw_bitmap_text(small_font_white, notice_font_widths, "Adjust effect volume:", 0x235e0);
            copy_menu_frame_pixels(menu_screen_buffer + 0x2723a, music_slider_graphic, 172, 24);
            present_title_buffer();
            key[0] = 0;
            while (key[0] != 0x1c && key[0] != 0x9c && key[0] != 1 && !menu_cancel_requested) {
                key[0] = read_slider_key();
                if (key[0] == 0xcb && effect_vol > 0)
                    effect_vol -= 2;
                if (key[0] == 0x4b && effect_vol > 0)
                    effect_vol -= 2;
                if (key[0] == 0xcd && effect_vol < 128)
                    effect_vol += 2;
                if (key[0] == 0x4d && effect_vol < 128)
                    effect_vol += 2;
                if (key[0] == 0x3b && multiplayer_enabled)
                    show_menu_chat();
                for (row = 0; row < 30; ++row)
                    memset(menu_screen_buffer + (row + 246) * 640 + 220, 196, 275);
                copy_menu_frame_pixels(menu_screen_buffer + 0x2723a, music_slider_graphic, 172, 24);
                copy_menu_frame_pixels(menu_screen_buffer + 0x2723a + effect_vol + 15, volume_cursor_graphic, 10, 24);
                present_menu_rectangle(0x27247 + effect_vol, menu_screen_buffer + 0x2723a + effect_vol + 13, 14, 24);
                itoa((int)(effect_vol * 0.78125), text, 10);
                strcat(text, "%");
                draw_bitmap_text(big_font_white, help_font_widths, text, 0x265b5 - measure_big_text(text));
                present_menu_rectangle(0x26560, menu_screen_buffer + 0x26560, 120, 32);
                set_effects_gain(effect_vol * 512);
                update_menu_frame();
            }
            menu_sound_volume = effect_vol * 512;
            play_sound_effect(1, 22, 0, menu_sound_volume, sound_effect_pitches[29], MIXER_PAN_CENTER);
            break;
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        case OPT_KEYBOARD:
            configure_keyboard();
            break;
#endif
        case OPT_GAMEPAD:
            if (!joystick_enabled)
                show_gamepad_error();
            else
                configure_gamepad();
            break;
        case OPT_DISPLAY:
            run_display_menu();
            break;
        case OPT_PREV:
            choice = -1;
            menu_layouts[3].selection = 0;
            while (!menu_item_enabled[3][menu_layouts[3].selection]) {
                if (menu_layouts[3].selection < menu_layouts[3].item_count - 1)
                    ++menu_layouts[3].selection;
                else
                    menu_layouts[3].selection = 0;
            }
            break;
        }
    }
    save_configuration();
}

void draw_track_records(int track)
{
    char minutes[20], seconds[20], hundredths[20], text[20];
    int row, car;
    for (row = 133; row < 162; ++row)
        memcpy(menu_screen_buffer + row * 640 + 225,
               menu_background + row * 640 + 225, 381);
    for (row = 206; row < 336; ++row)
        memcpy(menu_screen_buffer + row * 640 + 224,
               menu_background + row * 640 + 224, 368);
    copy_menu_frame_pixels(menu_screen_buffer + 132 * 640, records_bar_graphic, 640, 68);
    strcpy(text, track_names[track]);
    draw_bitmap_text(big_font_white, help_font_widths, text,
                     136 * 640 + 413 - (measure_big_text(text) >> 1));
    for (car = 5; car >= 0; --car) {
        strcpy(text, car_specifications[car].name);
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (208 + (5 - car) * 22) * 640 + 228);
        strcpy(text, default_lap_records[car][track].name);
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (208 + (5 - car) * 22) * 640 + 360);
        itoa(default_lap_records[car][track].minutes, minutes, 10);
        itoa(default_lap_records[car][track].seconds, seconds, 10);
        itoa(default_lap_records[car][track].hundredths, hundredths, 10);
        if (strlen(minutes) == 1) {
            minutes[1] = minutes[0];
            minutes[0] = '0';
            minutes[2] = 0;
        }
        if (strlen(seconds) == 1) {
            seconds[1] = seconds[0];
            seconds[0] = '0';
            seconds[2] = 0;
        }
        if (strlen(hundredths) == 1) {
            hundredths[1] = hundredths[0];
            hundredths[0] = '0';
            hundredths[2] = 0;
        }
        strcpy(text, minutes);
        strcat(text, ":");
        strcat(text, seconds);
        strcat(text, ".");
        strcat(text, hundredths);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text,
                         (208 + (5 - car) * 22) * 640 + 514);
    }
}
extern char difficulty_labels[3][24];
void show_game_completion(void)
{
    char text[40];
    int slot;
    int i;
    unsigned char key;
    memcpy(menu_screen_buffer, menu_background, 0x4b000);
    restore_menu_panel(0, 0x173, 0x27f, 0x6d);
    queue_victory_messages();
    draw_lower_menu_items();
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640, hall_of_fame_header, 640, 54);
    {
        int races = player_profiles[current_profile].races;
        slot = -1;
        for (i = 0; i < 10; ++i) {
            if (races < default_opponents[i].races) {
                slot = i;
                break;
            }
        }
    }
    if (slot >= 0) {
        if (slot != 9) {
            for (i = 9; i > slot; --i)
                memcpy(&default_opponents[i], &default_opponents[i - 1], 20);
        }
        strcpy(default_opponents[slot].name, player_profiles[current_profile].name);
        strupr(default_opponents[slot].name);
        default_opponents[slot].races = player_profiles[current_profile].races;
        default_opponents[slot].difficulty = game_difficulty;
        draw_compact_menu_border(17, slot * 22 + 138, 603, 24);
        save_configuration();
    }
    for (i = 0; i < 10; ++i) {
        itoa(i + 1, text, 10);
        strcat(text, ".");
        if (i == 9)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 28);
        else
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 36);
        strcpy(text, default_opponents[i].name);
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 137);
        itoa(default_opponents[i].races, text, 10);
        if (default_opponents[i].races >= 0 && default_opponents[i].races < 10)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 344);
        if (default_opponents[i].races >= 10 && default_opponents[i].races < 100)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 336);
        if (default_opponents[i].races >= 100)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 328);
        strcpy(text, difficulty_labels[default_opponents[i].difficulty]);
        draw_bitmap_text(medium_font_graphic, record_font_widths, strupr(text), (i * 22 + 144) * 640 + 429);
    }
    present_title_buffer();
    prepare_profile_menu_palette();
    fade_screen_in();
    read_key();
    read_extended_key();
    do {
        update_menu_frame();
        key = read_key();
        if (key == KEY_F1 && multiplayer_enabled) {
            show_menu_chat();
            key = 0;
        }
    } while (!key);
    read_key();
    read_extended_key();
}
void program_pit(int rate, int vsync);
#pragma aux program_pit parm [eax] [ebx];
void adjust_pit_period(void);
void show_game_completion(void);
void set_vesa_640x480(void);
#pragma aux set_vesa_640x480 = "mov ax,4F02h" "mov bx,101h" "int 10h" modify [eax ebx];
void play_ending_sequence(void)
{
    char filename[100];
    unsigned char *rgb;
    int level, color;
    strcpy(filename, "");
    if (data_source_kind == 2)
        strcat(filename, archive_directory);
    strcat(filename, "endani.haf");
    if (get_file_length(filename) > 0)
        play_animation("endani.haf", 1, "tr0-mus.cmf", 2, "endani-e.cmf", 1, 120);
    adjust_pit_period();
    set_vesa_640x480();
    program_pit(70, 0);
    show_startup_screen();
    load_ui_graphics();
    load_shop_graphics();
    load_race_menu_graphics();
    fade_screen_out();
    load_default_menu_palette();
    rgb = copper_palette + player_profiles[current_profile].car_color * 3;
    build_menu_palette_ramp(rgb[0], rgb[1], rgb[2]);
    show_game_completion();
    prepare_profile_menu_palette();
    for (level = 100; level >= 0; level -= 2) {
        wait_for_tick();
        set_master_gain(level * 655);
        for (color = 0; color < 256; ++color)
            set_palette_bgr(
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][2], level << 16) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][1], level << 16) + 32768) >> 16),
                (unsigned char)((fixed_multiply_rounded(normalized_menu_palette[color][0], level << 16) + 32768) >> 16),
                (unsigned char)color);
    }
    stop_music();
    close_sound_driver();
    load_mixer_context(1, "MEN-MUS.CMF", 2, "MEN-SAM.CMF", 5);
    set_music_gain(music_volume);
    set_sound_rate(0x5622);
    start_sound_playback();
    set_sound_toggle(1);
}
static void copy_menu_words_sd(const unsigned char *source, unsigned char *destination,
                               unsigned width, unsigned height)
{
    copy_menu_frame_words(destination, source, width, height);
}
void show_hall_of_fame(void)
{
    int done;
    int i;
    char text[40];
    unsigned char key;
    int track;
    memcpy(menu_transition_buffer, menu_screen_buffer, 0x4b000);
    menu_screen_buffer = menu_transition_buffer;
    memcpy(menu_transition_buffer + 105 * 640, menu_background + 105 * 640, 0x28f00);
    copy_menu_frame_pixels(menu_screen_buffer + 84 * 640, hall_of_fame_header, 640, 54);
    for (i = 0; i < 10; ++i) {
        itoa(i + 1, text, 10);
        strcat(text, ".");
        if (i == 9)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 28);
        else
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 36);
        strcpy(text, default_opponents[i].name);
        strupr(text);
        draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 137);
        itoa(default_opponents[i].races, text, 10);
        if (default_opponents[i].races >= 0 && default_opponents[i].races < 10)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 344);
        if (default_opponents[i].races >= 10 && default_opponents[i].races < 100)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 336);
        if (default_opponents[i].races >= 100)
            draw_bitmap_text(medium_font_graphic, record_font_widths, text, (i * 22 + 144) * 640 + 328);
        strcpy(text, difficulty_labels[default_opponents[i].difficulty]);
        draw_bitmap_text(medium_font_graphic, record_font_widths, strupr(text), (i * 22 + 144) * 640 + 429);
    }
    menu_screen_buffer = menu_primary_buffer;
    reveal_menu_background(-1);
    saved_menu_music_position = get_music_position() & 0xff00;
    set_music_position(0x5100);
    set_master_gain(0x10000);
    read_key();
    read_extended_key();
    do {
        update_menu_frame();
        key = read_key();
        if (key == KEY_F1 && multiplayer_enabled) {
            show_menu_chat();
            key = 0;
        }
    } while (!key);
    read_key();
    read_extended_key();
    memcpy(menu_transition_buffer, menu_screen_buffer, 0x4b000);
    menu_screen_buffer = menu_transition_buffer;
    memcpy(menu_transition_buffer + 84 * 640, menu_background + 84 * 640, 0x2c380);
    copy_menu_frame_pixels(menu_screen_buffer + 92 * 640, records_header_graphic, 640, 16);
    draw_track_records(track_selection_order[0]);
    copy_menu_words_sd((track_snapshots[track_selection_order[0]]), (menu_screen_buffer + 214 * 640 + 40), (128), (98));
    copy_menu_words_sd((track_arrows_graphic), (menu_screen_buffer + 228 * 640 + 24), (16), (84));
    copy_menu_words_sd((track_arrows_graphic + 1344), (menu_screen_buffer + 228 * 640 + 168), (16), (84));
    track = 0;
    draw_menu_border(15, 204, 178, 117);
    menu_screen_buffer = menu_primary_buffer;
    done = 0;
    wipe_menu_background();
    do {
        update_menu_frame();
        switch (read_key()) {
        case KEY_F1:
            if (multiplayer_enabled)
                show_menu_chat();
            break;
        case KEY_KP_LEFT:
        case KEY_LEFT:
            if (track > 0)
                --track;
            else
                track = 17;
            play_sound_effect(1, 0x1a, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            copy_menu_words_sd((track_arrows_graphic + 2688), (menu_screen_buffer + 228 * 640 + 24), (16), (84));
            copy_menu_words_sd((track_snapshots[track_selection_order[track]]), (menu_screen_buffer + 214 * 640 + 40), (128), (98));
            draw_track_records(track_selection_order[track]);
            present_menu_buffer();
            for (i = 0; i < 8; ++i)
                update_menu_frame();
            copy_menu_words_sd((track_arrows_graphic), (menu_screen_buffer + 228 * 640 + 24), (16), (84));
            present_menu_buffer();
            break;
        case KEY_KP_RIGHT:
        case KEY_RIGHT:
            if (track < 17)
                ++track;
            else
                track = 0;
            play_sound_effect(1, 0x1a, 0, menu_sound_volume, menu_sound_pitch, MIXER_PAN_CENTER);
            copy_menu_words_sd((track_arrows_graphic + 4032), (menu_screen_buffer + 228 * 640 + 168), (16), (84));
            copy_menu_words_sd((track_snapshots[track_selection_order[track]]), (menu_screen_buffer + 214 * 640 + 40), (128), (98));
            draw_track_records(track_selection_order[track]);
            present_menu_buffer();
            for (i = 0; i < 8; ++i)
                update_menu_frame();
            copy_menu_words_sd((track_arrows_graphic + 1344), (menu_screen_buffer + 228 * 640 + 168), (16), (84));
            present_menu_buffer();
            break;
        case KEY_ESC:
        case KEY_ENTER:
        case KEY_KP_ENTER:
            done = -1;
            break;
        }
    } while (!done);
    memcpy(menu_transition_buffer, menu_screen_buffer, 0x4b000);
    menu_screen_buffer = menu_transition_buffer;
}

void draw_lower_menu_items(void)
{
    int row, item, offset;
    const char *text;
    sync_menu_nav_hints();
    for (row = 380; row < 469; ++row) {
        memcpy(menu_screen_buffer + row * 640 + 0,
               menu_background + row * 640 + 0, 640);
    }
    for (item = 0, text = menu_text[16 + item], offset = 378 * 640 + 12;
         item < 6; ++item, offset += 9600, text += 150) {
        if (menu_item_states[16 + item] == 0) {
            draw_bitmap_text(small_font_white, notice_font_widths, text, offset);
        }
        if (menu_item_states[16 + item] == 1) {
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, offset);
        }
        if (menu_item_states[16 + item] == 2) {
            draw_bitmap_text(small_font_gray, notice_font_widths, text, offset);
        }
    }
}
void draw_menu_items(void)
{
    int row, item, offset;
    const char *text;
    sync_menu_nav_hints();
    for (row = 120; row < 470; ++row) {
        memcpy(menu_screen_buffer + row * 640 + 12,
               menu_background + row * 640 + 12, 630);
    }
    for (item = 0, text = menu_text[0 + item], offset = 119 * 640 + 12;
         item < 22; ++item, offset += 9600, text += 150) {
        if (menu_item_states[0 + item] == 0) {
            draw_bitmap_text(small_font_white, notice_font_widths, text, offset);
        }
        if (menu_item_states[0 + item] == 1) {
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, offset);
        }
        if (menu_item_states[0 + item] == 2) {
            draw_bitmap_text(small_font_gray, notice_font_widths, text, offset);
        }
    }
}
void draw_short_menu_items(void)
{
    int row, item, offset;
    const char *text;
    sync_menu_nav_hints();
    for (row = 120; row < 452; ++row) {
        memcpy(menu_screen_buffer + row * 640 + 12,
               menu_background + row * 640 + 12, 630);
    }
    for (item = 0, text = menu_text[0 + item], offset = 119 * 640 + 12;
         item < 22; ++item, offset += 9600, text += 150) {
        if (menu_item_states[0 + item] == 0) {
            draw_bitmap_text(small_font_white, notice_font_widths, text, offset);
        }
        if (menu_item_states[0 + item] == 1) {
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, offset);
        }
        if (menu_item_states[0 + item] == 2) {
            draw_bitmap_text(small_font_gray, notice_font_widths, text, offset);
        }
    }
}
void write_network_message(const unsigned char *data, int size, int kind)
{
    int index;
    if (multiplayer_enabled && !split_screen_active && outgoing_ring != NULL) {
        outgoing_ring->data[outgoing_ring->write_index & 4095] = kind * 10;
        ++outgoing_ring->write_index;
        outgoing_ring->data[outgoing_ring->write_index & 4095] = kind * 10 + 1;
        ++outgoing_ring->write_index;
        for (index = 0; index < size; ++index) {
            outgoing_ring->data[outgoing_ring->write_index & 4095] = data[index];
            ++outgoing_ring->write_index;
        }
        outgoing_ring->data[outgoing_ring->write_index & 4095] = size;
        ++outgoing_ring->write_index;
        outgoing_ring->data[outgoing_ring->write_index & 4095] = kind * 10 + 2;
        ++outgoing_ring->write_index;
        outgoing_ring->data[outgoing_ring->write_index & 4095] = kind * 10 + 3;
        ++outgoing_ring->write_index;
        reset_network_driver();
    }
}
int read_network_message(unsigned char *data, int kind)
{
    int distance, index, length;
    if (multiplayer_enabled && !split_screen_active && network_receive_ring != NULL) {
        reset_network_driver();
        for (distance = 0; distance < 1000; ++distance) {
            length = network_receive_ring->data[(network_receive_ring->write_index - distance - 3) & 4095];
            if (network_receive_ring->data[(network_receive_ring->write_index - distance - 1) & 4095] == kind * 10 + 3 &&
                network_receive_ring->data[(network_receive_ring->write_index - distance - 2) & 4095] == kind * 10 + 2 &&
                network_receive_ring->data[(network_receive_ring->write_index - distance - length - 4) & 4095] == kind * 10 + 1 &&
                network_receive_ring->data[(network_receive_ring->write_index - distance - length - 5) & 4095] == kind * 10) {
                for (index = 0; index < length; ++index)
                    data[index] = network_receive_ring->data[
                        (network_receive_ring->write_index - distance - length + index - 3) & 4095];
                network_receive_ring->data[(network_receive_ring->write_index - distance - 1) & 4095] = 0;
                network_receive_ring->data[(network_receive_ring->write_index - distance - 2) & 4095] = 0;
                network_receive_ring->data[(network_receive_ring->write_index - distance - 3) & 4095] = 0;
                network_receive_ring->data[(network_receive_ring->write_index - distance - length - 4) & 4095] = 0;
                network_receive_ring->data[(network_receive_ring->write_index - distance - length - 5) & 4095] = 0;
                for (index = 0; index < length; ++index)
                    network_receive_ring->data[
                        (network_receive_ring->write_index - distance - length + index - 3) & 4095] = 0;
                return 1;
            }
        }
    }
    return 0;
}
extern int menu_chat_active;
extern int chat_prefix_width;
void show_menu_chat(void)
{
    char input[152];
    char temp[152];
    unsigned offset;
    int i;
    const char *text;
    int blink;
    int done;
    int row;
    int x;
    int saved_connected;
    char ch[2];
    if (split_screen_active)
        return;
    ch[1] = 0;
    menu_chat_active = 1;
    saved_connected = (network_connected != 0);
    network_connected = 0;
    memcpy(menu_saved_screen, menu_screen_buffer, 0x4b000);
    memcpy(menu_screen_buffer + 84 * 640, menu_background + 84 * 640, 0x3c500);
    restore_menu_panel(0, 111, 639, 369);
    draw_bitmap_text(small_font_yellow, notice_font_widths, "press   to minimize chat window", 106 * 640 + 35);
    draw_bitmap_text(small_font_white, notice_font_widths, "F1", 106 * 640 + 89);
    text = menu_text[0];
    offset = 119 * 640 + 12;
    for (i = 0; i < 22; ++i, offset += 9600, text += 150) {
        if (menu_item_states[i] == 0)
            draw_bitmap_text(small_font_white, notice_font_widths, text, offset);
        if (menu_item_states[i] == 1)
            draw_bitmap_text(small_font_yellow, notice_font_widths, text, offset);
        if (menu_item_states[i] == 2)
            draw_bitmap_text(small_font_gray, notice_font_widths, text, offset);
    }
    present_menu_buffer();
    x = 0;
    input[0] = 0;
    done = 0;
    blink = 0;
    do {
        update_menu_frame();
        ++blink;
        if (blink > 10) {
            for (row = 450; row < 466; ++row)
                memcpy(menu_screen_buffer + row * 640 + 12 + x,
                       menu_background + row * 640 + 12 + x, 16);
        } else {
            draw_bitmap_text(small_font_gray, notice_font_widths, "\x7f", 450 * 640 + 12 + x);
        }
        if (blink > 20)
            blink = 0;
        present_menu_rectangle(450 * 640 + 12 + x,
                               menu_screen_buffer + 450 * 640 + 12 + x,
                               notice_font_widths[0x61], 15);
        ch[0] = read_extended_key();
        switch (ch[0]) {
        case ASCII_ESC:
            done = -1;
            break;
        case ASCII_CR:
            if (strlen(input) > 0) {
                x = 0;
                for (row = 450; row < 466; ++row) {
                    unsigned char *s = menu_background;
                    unsigned char *d;
                    d = menu_screen_buffer + row * 640;
                    memcpy(d + 12, s + row * 640 + 12, 610);
                }
                for (i = 0; i < 21; ++i) {
                    strcpy(menu_text[i], menu_text[i + 1]);
                    menu_item_states[i] = menu_item_states[i + 1];
                }
                if (strcmp(input, "/memavail") == 0) {
                    strcpy(menu_text[21], "-- Memory available: ");
                    itoa(get_free_memory(), temp, 10);
                    strcat(menu_text[21], temp);
                    menu_item_states[21] = 0;
                    draw_menu_items();
                    input[0] = 0;
                    present_menu_buffer();
                } else {
                    strcpy(menu_text[21], "<");
                    strcat(menu_text[21], player_profiles[current_profile].name);
                    strcat(menu_text[21], "> ");
                    strcat(menu_text[21], input);
                    menu_item_states[21] = 2;
                    write_network_message((const unsigned char *)menu_text[21],
                                          strlen(menu_text[21]) + 1, 1);
                    draw_menu_items();
                    input[0] = 0;
                    present_menu_buffer();
                }
            }
            break;
        case ASCII_BS:
            if (strlen(input) > 0) {
                x -= notice_font_widths[(unsigned char)input[strlen(input) - 1] - 30];
                for (row = 450; row < 466; ++row) {
                    unsigned char *s = menu_background + row * 640 + 12;
                    unsigned char *s2, *d;
                    s2 = s + x;
                    d = menu_screen_buffer + row * 640 + 12;
                    memcpy(d + x, s2, 32);
                }
                {
                    unsigned char *p = menu_screen_buffer + 450 * 640 + 12;
                    present_menu_rectangle(450 * 640 + 12 + x, p + x, 32, 16);
                }
                input[strlen(input) - 1] = 0;
            }
            break;
        default:
            if (x < 579 - chat_prefix_width) {
                if ((unsigned char)ch[0] >= 0x20 && (unsigned char)ch[0] <= 0x7e) {
                    strcat(input, ch);
                    for (row = 450; row < 466; ++row) {
                        unsigned char *s = menu_background + row * 640 + 12 + x;
                        unsigned char *d;
                        d = menu_screen_buffer + row * 640 + 12;
                        memcpy(d + x, s, 16);
                    }
                    draw_bitmap_text(small_font_gray, notice_font_widths, ch, 450 * 640 + 12 + x);
                    {
                        unsigned char w = notice_font_widths[(unsigned char)ch[0] - 30];
                        unsigned char *p;
                        p = menu_screen_buffer + 450 * 640 + 12;
                        present_menu_rectangle(450 * 640 + 12 + x, p + x, w, 15);
                    }
                    x += notice_font_widths[(unsigned char)ch[0] - 30];
                }
            } else {
                x = strlen(input);
                for (i = strlen(input); i >= 0; --i) {
                    if (input[i] == ' ') {
                        x = i;
                        break;
                    }
                }
                strcpy(temp, input);
                input[x] = 0;
                for (row = 450; row < 466; ++row) {
                    unsigned char *s = menu_background;
                    memcpy(menu_screen_buffer + row * 640 + 12, s + row * 640 + 12, 610);
                }
                for (i = 0; i < 21; ++i) {
                    strcpy(menu_text[i], menu_text[i + 1]);
                    menu_item_states[i] = menu_item_states[i + 1];
                }
                strcpy(menu_text[21], "<");
                strcat(menu_text[21], player_profiles[current_profile].name);
                strcat(menu_text[21], "> ");
                strcat(menu_text[21], input);
                menu_item_states[21] = 2;
                write_network_message((const unsigned char *)menu_text[21],
                                      strlen(menu_text[21]) + 1, 1);
                draw_menu_items();
                strcpy(input, "");
                if (x != (int)strlen(temp))
                    strcpy(input, temp + x + 1);
                strcat(input, ch);
                draw_bitmap_text(small_font_gray, notice_font_widths, input, 450 * 640 + 12);
                x = 0;
                for (i = 0; (unsigned)i < strlen(input); ++i)
                    x += notice_font_widths[(unsigned char)input[i] - 30];
                present_menu_buffer();
            }
            break;
        }
        if (read_key() == 0x3b)
            done = -1;
        if (multiplayer_enabled && network_menu_ready)
            done = -1;
    } while (!done);
    menu_chat_active = 0;
    memcpy(menu_screen_buffer, menu_saved_screen, 0x4b000);
    if (multiplayer_enabled && !network_menu_ready) {
        draw_lower_menu_items();
        present_menu_buffer();
    }
    network_connected = saved_connected;
}

void build_shop_palette_ramp(float red, float green, float blue)
{
    float red_step, green_step, blue_step;
    int color, red_value, green_value, blue_value;
    red_step = red / 7.0f;
    green_step = green / 7.0f;
    blue_step = blue / 7.0f;
    for (color = 0; color < 7; ++color) {
        red_value = color * red_step + red / 6.0;
        if (red_value > 63)
            red_value = 63;
        green_value = color * green_step + green / 6.0;
        if (green_value > 63)
            green_value = 63;
        blue_value = color * blue_step + blue / 6.0;
        if (blue_value > 63)
            blue_value = 63;
        normalized_menu_palette[color + 176][0] = fixed_divide((unsigned)red_value << 16, 100 << 16);
        normalized_menu_palette[color + 176][1] = fixed_divide((unsigned)green_value << 16, 100 << 16);
        normalized_menu_palette[color + 176][2] = fixed_divide((unsigned)blue_value << 16, 100 << 16);
    }
}
