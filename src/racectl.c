#include <math.h>
#include "race.h"
#include "controls.h"
#include "drally.h"
#include "network.h"
#include "splitscreen.h"
#include "platform/platform.h"

void initialize_race_states(void)
{
    int index;

    for (index = 0; index < 4; ++index) {
        race_states[index].health =
            (int)(100.0 - ceil(race_cars[index].damage * (1.0 / 1024.0)));
        race_states[index].finish_position = race_cars[index].finish_position;
        race_states[index].money_pickups = race_cars[index].money_pickups;
    }
}

#pragma pack(push, 1)
struct RaceInputCar {
    unsigned char reserved_00[0x60];
    int input_history[16];
    int input_history_index;
    unsigned char reserved_a4[0x2ba];
};
#pragma pack(pop)

#define rc_network_race_cars ((struct RaceInputCar *)network_race_cars)
extern int current_racer;
extern int race_input_suspended;
extern volatile int race_control_pending;
#define race_input_missed_ticks race_control_pending
extern int race_network_output_active;
extern int race_network_input_active;
extern unsigned char joystick_state[13];
void read_race_joystick(void);

void poll_race_controls(void)
{
    unsigned char controls = 0;

    if (multiplayer_enabled && network_io_mode == 2)
        reset_network_message_counter(1, network_port_latch);
    if (race_input_suspended == 0) {
        if (split_screen_active) {
            int p;
            for (p = 0; p < split_screen_player_count; ++p) {
                unsigned char pctl;
                if (!split_screen_is_human(p))
                    continue;
                pctl = split_screen_read_player_controls(p);
                rc_network_race_cars[p].input_history[
                    rc_network_race_cars[p].input_history_index++] = pctl;
                if (rc_network_race_cars[p].input_history_index > 15)
                    rc_network_race_cars[p].input_history_index = 0;
            }
            ++race_frame_ticks;
            if (race_frame_ticks >= 15)
                race_frame_ticks = 0;
            ++race_total_ticks;
            return;
        }
        if (keyboard_accelerate == KEY_UP && keyboard_state[KEY_KP_UP])
            controls |= 1;
        if (keyboard_brake == KEY_DOWN && keyboard_state[KEY_KP_DOWN])
            controls |= 2;
        if (keyboard_left == KEY_LEFT && keyboard_state[KEY_KP_LEFT])
            controls |= 4;
        if (keyboard_right == KEY_RIGHT && keyboard_state[KEY_KP_RIGHT])
            controls |= 8;
        if (keyboard_state[KEY_UP])
            controls |= 1;
        if (keyboard_state[KEY_KP_UP])
            controls |= 1;
        if (keyboard_state[keyboard_accelerate])
            controls |= 1;
        if (keyboard_state[KEY_DOWN])
            controls |= 2;
        if (keyboard_state[KEY_KP_DOWN])
            controls |= 2;
        if (keyboard_state[keyboard_brake])
            controls |= 2;
        if (keyboard_state[keyboard_left])
            controls |= 4;
        if (keyboard_state[keyboard_right])
            controls |= 8;
        if (keyboard_state[keyboard_turbo])
            controls |= 0x10;
        if (keyboard_state[keyboard_gun])
            controls |= 0x20;
        if (keyboard_state[keyboard_mine]) {
            controls |= 0x40;
            keyboard_state[keyboard_mine] = 0;
        }
        if ((controls & 2) && (controls & 0x40))
            controls &= 0xfd;
        if (keyboard_state[keyboard_horn])
            controls |= 0x42;
        if (joystick_enabled > 0) {
            int j;
            for (j = 0; j < 13; ++j)
                joystick_state[j] = 0;
            read_race_joystick();
            if (joystick_center_x - 50 > joystick_raw_x)
                joystick_state[joystick_actions[0]] = 1;
            if (joystick_center_x + 50 < joystick_raw_x)
                joystick_state[joystick_actions[1]] = 1;
            if (joystick_center_y - 50 > joystick_raw_y)
                joystick_state[joystick_actions[2]] = 1;
            if (joystick_center_y + 50 < joystick_raw_y)
                joystick_state[joystick_actions[3]] = 1;
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_1))
                joystick_state[joystick_actions[4]] = 1;
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_2))
                joystick_state[joystick_actions[5]] = 1;
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_3))
                joystick_state[joystick_actions[6]] = 1;
            if (!(inp(GAMEPORT_IO) & GAMEPORT_BUTTON_4))
                joystick_state[joystick_actions[7]] = 1;
            if (platform_input_is_button_down(PLATFORM_BTN_LB))
                joystick_state[joystick_actions[8]] = 1;
            if (platform_input_is_button_down(PLATFORM_BTN_RB))
                joystick_state[joystick_actions[9]] = 1;
            if (platform_input_is_button_down(PLATFORM_BTN_LT))
                joystick_state[joystick_actions[10]] = 1;
            if (platform_input_is_button_down(PLATFORM_BTN_RT))
                joystick_state[joystick_actions[11]] = 1;
            if (joystick_state[joystick_accelerate])
                controls |= 1;
            if (joystick_state[joystick_brake])
                controls |= 2;
            if (joystick_state[joystick_left])
                controls |= 4;
            if (joystick_state[joystick_right])
                controls |= 8;
            if (joystick_state[joystick_turbo])
                controls |= 0x10;
            if (joystick_state[joystick_gun])
                controls |= 0x20;
            if (joystick_state[joystick_mine]) {
                controls |= 0x40;
                { int _m = keyboard_mine;  keyboard_state[_m] = 0; }
            }
        }
        if (controls & 0x10)
            controls |= 1;
        rc_network_race_cars[current_racer].input_history[
            rc_network_race_cars[current_racer].input_history_index++] = controls;
        if (rc_network_race_cars[current_racer].input_history_index > 15)
            rc_network_race_cars[current_racer].input_history_index = 0;
        if (multiplayer_enabled && race_network_output_active) {
            send_network_byte(controls);
            if (race_network_input_active)
                poll_network_input();
        }
        ++race_frame_ticks;
        if (race_frame_ticks >= 15)
            race_frame_ticks = 0;
        ++race_total_ticks;
    } else {
        race_input_missed_ticks++;
    }
}
