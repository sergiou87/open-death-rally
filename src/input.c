#include "drally.h"
#include "controls.h"
#include "platform/platform.h"
void calibrate_joystick(void)
{
    if (joystick_enabled > 0) {
        read_joystick();
        joystick_center_x = joystick_raw_x;
        joystick_center_y = joystick_raw_y;
    }
}

int read_key_pair(void)
{
    unsigned char scan;
    unsigned char stick;
    unsigned char ascii;
    int pair;
    int now;

    scan = get_buffered_scan_code();
    ascii = get_buffered_ascii_code();
    if (input_recording) {
        input_replay_data[input_replay_position++] = scan;
        input_replay_data[input_replay_position++] = ascii;
    }
    if (input_playback) {
        if (*(input_replay_data + input_replay_position) == 'E'
            && *(input_replay_data + input_replay_position + 1) == 'N'
            && *(input_replay_data + input_replay_position + 2) == 'D') {
            input_playback = 0;
        }
        scan = input_replay_data[input_replay_position++];
        ascii = input_replay_data[input_replay_position++];
    }
    if (race_cheat_override) {
        scan = 0x1c;
        ascii = 0x0d;
    }
    pair = (ascii << 8) + scan;
    if (joystick_enabled > 0) {
        read_joystick();
    }
    if (joystick_enabled > 0) {
        now = (int)platform_bios_ticks();
        if (!joystick_pair_key_time) {
            joystick_pair_key_time = now - 10;
        }
        if (!joystick_pair_poll_time) {
            joystick_pair_poll_time = now - 10;
        }
        stick = 0;
        if (!joystick_wait_active) {
            if (joystick_center_x - 50 > joystick_raw_x) {
                stick = 0xcb;
            }
            if (joystick_center_x + 50 < joystick_raw_x) {
                stick = 0xcd;
            }
            if (joystick_center_y - 50 > joystick_raw_y) {
                stick = 0xc8;
            }
            if (joystick_center_y + 50 < joystick_raw_y) {
                stick = 0xd0;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_1)) {
                stick = 0x1c;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_2)) {
                stick = 1;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_3)) {
                stick = 0x1c;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_4)) {
                stick = 1;
            }
        }
        if (now >= joystick_repeat_until) {
            if (stick) {
                if (now - joystick_pair_key_time >= 4 && now - joystick_pair_poll_time < 4) {
                    joystick_repeat_until = now + 7;
                }
                pair &= 0xff00;
                joystick_pair_key_time = now;
                pair += stick;
            } else {
                joystick_pair_key_time = now - 4;
            }
        } else {
            if (stick) {
                joystick_pair_key_time = now;
                pair &= 0xff00;
            } else {
                joystick_repeat_until = now;
                joystick_pair_key_time = now - 4;
            }
        }
        joystick_pair_poll_time = now;
    }
    return pair;
}

unsigned char read_key(void)
{
    unsigned char key, stick;
    int now;

    key = get_buffered_scan_code();
    if (input_recording) {
        input_replay_data[input_replay_position++] = key;
    }
    if (input_playback) {
        if (*(input_replay_data + input_replay_position) == 'E'
            && *(input_replay_data + input_replay_position + 1) == 'N'
            && *(input_replay_data + input_replay_position + 2) == 'D') {
            input_playback = 0;
        }
        key = input_replay_data[input_replay_position++];
    }
    if (race_cheat_override) {
        key = 0x1c;
    }
    if (joystick_enabled > 0) {
        read_joystick();
    }
    if (joystick_enabled > 0) {
        now = (int)platform_bios_ticks();
        if (!joystick_raw_key_time) {
            joystick_raw_key_time = now - 10;
        }
        if (!joystick_raw_poll_time) {
            joystick_raw_poll_time = now - 10;
        }
        stick = 0;
        if (!joystick_wait_active) {
            if (joystick_center_x - 50 > joystick_raw_x) {
                stick = 0xcb;
            }
            if (joystick_center_x + 50 < joystick_raw_x) {
                stick = 0xcd;
            }
            if (joystick_center_y - 50 > joystick_raw_y) {
                stick = 0xc8;
            }
            if (joystick_center_y + 50 < joystick_raw_y) {
                stick = 0xd0;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_1)) {
                stick = 0x1c;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_2)) {
                stick = 1;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_3)) {
                stick = 0x1c;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_4)) {
                stick = 1;
            }
        }
        if (now >= joystick_repeat_until) {
            if (stick) {
                if (now - joystick_raw_key_time >= 4 && now - joystick_raw_poll_time < 4) {
                    joystick_repeat_until = now + 7;
                }
                joystick_raw_key_time = now;
                key = stick;
            } else {
                joystick_raw_key_time = now - 4;
            }
            joystick_raw_poll_time = now;
        } else {
            if (stick) {
                joystick_raw_key_time = now;
                key = 0;
            } else {
                joystick_repeat_until = now;
                joystick_raw_key_time = now - 4;
            }
            joystick_raw_poll_time = now;
        }
    }
    return key;
}


unsigned char read_extended_key(void)
{
    unsigned char key, stick;
    int now;

    key = get_buffered_ascii_code();
    if (input_recording) {
        input_replay_data[input_replay_position++] = key;
    }
    if (input_playback) {
        if (*(input_replay_data + input_replay_position) == 'E'
            && *(input_replay_data + input_replay_position + 1) == 'N'
            && *(input_replay_data + input_replay_position + 2) == 'D') {
            input_playback = 0;
        }
        key = input_replay_data[input_replay_position++];
    }
    if (race_cheat_override) {
        key = 0x0d;
    }
    if (joystick_enabled > 0) {
        read_joystick();
    }
    if (joystick_enabled > 0) {
        now = (int)platform_bios_ticks();
        if (!joystick_ascii_key_time) {
            joystick_ascii_key_time = now - 10;
        }
        if (!joystick_ascii_poll_time) {
            joystick_ascii_poll_time = now - 10;
        }
        stick = 0;
        if (!joystick_wait_active) {
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_1)) {
                stick = 0x0d;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_2)) {
                stick = 0x1b;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_3)) {
                stick = 0x0d;
            }
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_4)) {
                stick = 0x1b;
            }
        }
        if (now >= joystick_repeat_until) {
            if (stick) {
                if (now - joystick_ascii_key_time >= 4 && now - joystick_ascii_poll_time < 4) {
                    joystick_repeat_until = now + 7;
                }
                joystick_ascii_key_time = now;
                key = stick;
            } else {
                joystick_ascii_key_time = now - 4;
            }
            joystick_ascii_poll_time = now;
        } else {
            if (stick) {
                joystick_ascii_key_time = now;
                key = 0;
            } else {
                joystick_repeat_until = now;
                joystick_ascii_key_time = now - 4;
            }
            joystick_ascii_poll_time = now;
        }
    }
    return key;
}

void poll_joystick_keys(void)
{
    platform_pump_events();
    if (joystick_enabled > 0) {
        read_joystick();
        if (joystick_center_x - 50 > joystick_raw_x) {
            keyboard_state[KEY_LEFT] = 1;
        }
        if (joystick_center_x + 50 < joystick_raw_x) {
            keyboard_state[KEY_RIGHT] = 1;
        }
        if (joystick_center_y - 50 > joystick_raw_y) {
            keyboard_state[KEY_UP] = 1;
        }
        if (joystick_center_y + 50 < joystick_raw_y) {
            keyboard_state[KEY_DOWN] = 1;
        }
        if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_1)) {
            keyboard_state[KEY_ENTER] = 1;
        }
        if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_2)) {
            keyboard_state[KEY_ENTER] = 1;
        }
        if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_3)) {
            keyboard_state[KEY_ENTER] = 1;
        }
        if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_4)) {
            keyboard_state[KEY_ENTER] = 1;
        }
    }
}
