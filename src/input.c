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

#define STICK_BIT_LEFT  0x01
#define STICK_BIT_RIGHT 0x02
#define STICK_BIT_UP    0x04
#define STICK_BIT_DOWN  0x08
#define STICK_BIT_BTN1  0x10
#define STICK_BIT_BTN2  0x20
#define STICK_BIT_BTN3  0x40
#define STICK_BIT_BTN4  0x80

static unsigned char g_prev_stick_mask = 0;

/* Poll gamepad directions/buttons and return only newly pressed bits (rising edge).
 * Held inputs are ignored until physically released so menus never auto-repeat. */
static unsigned char poll_stick_rising_edge(void)
{
    unsigned char cur = 0;
    unsigned char rising;
    int buttons;

    read_joystick();
    if (joystick_center_x - 50 > joystick_raw_x) cur |= STICK_BIT_LEFT;
    if (joystick_center_x + 50 < joystick_raw_x) cur |= STICK_BIT_RIGHT;
    if (joystick_center_y - 50 > joystick_raw_y) cur |= STICK_BIT_UP;
    if (joystick_center_y + 50 < joystick_raw_y) cur |= STICK_BIT_DOWN;
    buttons = inp(GAMEPORT_IO);
    if (!(buttons & GAMEPORT_BUTTON_1)) cur |= STICK_BIT_BTN1;
    if (!(buttons & GAMEPORT_BUTTON_2)) cur |= STICK_BIT_BTN2;
    if (!(buttons & GAMEPORT_BUTTON_3)) cur |= STICK_BIT_BTN3;
    if (!(buttons & GAMEPORT_BUTTON_4)) cur |= STICK_BIT_BTN4;

    rising = (unsigned char)(cur & (unsigned char)~g_prev_stick_mask);
    g_prev_stick_mask = cur;
    return joystick_wait_active ? 0 : rising;
}

static unsigned char stick_rising_to_scan(unsigned char rising)
{
    if (rising & STICK_BIT_BTN2)  return 1;
    if (rising & STICK_BIT_BTN1)  return 0x1c;
    if (rising & STICK_BIT_DOWN)  return 0xd0;
    if (rising & STICK_BIT_UP)    return 0xc8;
    if (rising & STICK_BIT_RIGHT) return 0xcd;
    if (rising & STICK_BIT_LEFT)  return 0xcb;
    return 0;
}

int read_key_pair(void)
{
    unsigned char scan;
    unsigned char stick;
    unsigned char ascii;
    int pair;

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
        stick = stick_rising_to_scan(poll_stick_rising_edge());
        if (stick) {
            pair = (pair & 0xff00) + stick;
        }
    }
    return pair;
}

unsigned char read_key(void)
{
    unsigned char key, stick;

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
        stick = stick_rising_to_scan(poll_stick_rising_edge());
        if (stick) {
            key = stick;
        }
    }
    return key;
}


static unsigned char g_slider_held_dir = 0;
static unsigned g_slider_hold_start = 0;

/* Like read_key(), but allows Left/Right to repeat smoothly while held on
 * keyboard or gamepad (for volume and car-color UI sliders). */
unsigned char read_slider_key(void)
{
    unsigned char key = read_key();
    unsigned char held = 0;

    if (keyboard_state[KEY_LEFT] || keyboard_state[KEY_KP_LEFT])
        held = KEY_LEFT;
    else if (keyboard_state[KEY_RIGHT] || keyboard_state[KEY_KP_RIGHT])
        held = KEY_RIGHT;
    else if (joystick_enabled > 0 && !joystick_wait_active) {
        if (g_prev_stick_mask & STICK_BIT_LEFT)
            held = KEY_LEFT;
        else if (g_prev_stick_mask & STICK_BIT_RIGHT)
            held = KEY_RIGHT;
    }

    if (held != g_slider_held_dir) {
        g_slider_held_dir = held;
        g_slider_hold_start = timer_get_ticks();
    } else if (key == 0 && held != 0) {
        if (timer_get_ticks() - g_slider_hold_start >= 12)
            key = held;
    }
    return key;
}

unsigned char read_extended_key(void)
{
    unsigned char key, rising, stick;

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
        rising = poll_stick_rising_edge();
        stick = 0;
        if (rising & (STICK_BIT_BTN1 | STICK_BIT_BTN3))
            stick = 0x0d;
        else if (rising & (STICK_BIT_BTN2 | STICK_BIT_BTN4))
            stick = 0x1b;
        if (stick) {
            key = stick;
        }
    }
    return key;
}

void poll_joystick_keys(void)
{
    platform_pump_events();
}
