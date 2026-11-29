#include "drally.h"

int input_replay_position = 0;
int input_recording = 0;
int input_playback = 0;
int race_cheat_override = 0;
int joystick_repeat_until = 0;
int joystick_pair_key_time = 0;
int joystick_pair_poll_time = 0;
int joystick_raw_key_time = 0;
int joystick_raw_poll_time = 0;
int joystick_ascii_key_time = 0;
int joystick_ascii_poll_time = 0;
unsigned char *input_replay_data;
