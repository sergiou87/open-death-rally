#ifndef CONTROLS_H
#define CONTROLS_H

/* PC keyboard Set-1 scancodes (extended keys have bit 7 set by the ISR) */
#define KEY_ESC          0x01
#define KEY_BACKSPACE    0x0e
#define KEY_TAB          0x0f
#define KEY_Y            0x15
#define KEY_P            0x19
#define KEY_ENTER        0x1c
#define KEY_N            0x31
#define KEY_SPACE        0x39
#define KEY_F1           0x3b
#define KEY_F2           0x3c
#define KEY_F3           0x3d
#define KEY_F4           0x3e
#define KEY_F5           0x3f
#define KEY_F10          0x44
#define KEY_F12          0x58
#define KEY_KP_UP        0x48
#define KEY_KP_LEFT      0x4b
#define KEY_KP_RIGHT     0x4d
#define KEY_KP_DOWN      0x50
#define KEY_KP_ENTER     0x9c
#define KEY_UP           0xc8
#define KEY_LEFT         0xcb
#define KEY_RIGHT        0xcd
#define KEY_DOWN         0xd0

/* ASCII control characters for text-entry / chat input */
#define ASCII_BS         0x08
#define ASCII_CR         0x0d
#define ASCII_ESC        0x1b

extern unsigned char keyboard_state[256];
#define key_esc_pressed  (keyboard_state[KEY_ESC])
#define key_tab_pressed  (keyboard_state[KEY_TAB])
#define key_p_pressed    (keyboard_state[KEY_P])
#define key_f1_pressed   (keyboard_state[KEY_F1])
#define key_f2_pressed   (keyboard_state[KEY_F2])
#define key_f3_pressed   (keyboard_state[KEY_F3])
#define key_f4_pressed   (keyboard_state[KEY_F4])
#define key_f5_pressed   (keyboard_state[KEY_F5])
#define key_f12_pressed  (keyboard_state[KEY_F12])

/* PC gameport I/O address and button masks (active low) */
#define GAMEPORT_IO         0x201
#define GAMEPORT_BUTTON_1   0x10
#define GAMEPORT_BUTTON_2   0x20
#define GAMEPORT_BUTTON_3   0x40
#define GAMEPORT_BUTTON_4   0x80

extern char keyboard_names[256][15], joystick_names[13][15];
extern int keyboard_accelerate, keyboard_brake, keyboard_left, keyboard_right;
extern int keyboard_turbo, keyboard_gun, keyboard_mine, keyboard_horn;
extern int joystick_accelerate, joystick_brake, joystick_left, joystick_right;
extern int joystick_turbo, joystick_gun, joystick_mine;

void initialize_control_names(void);
int check_gamepad_controls(int unused);
void configure_gamepad(void);
int check_keyboard_controls(int unused);
void configure_keyboard(void);

#endif
