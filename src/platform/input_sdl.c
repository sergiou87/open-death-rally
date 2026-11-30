#include "platform.h"
#include "controls.h"
#include "drally.h"
#include <SDL.h>
#include <string.h>

unsigned char keyboard_state[256];
unsigned char key_esc_pressed = 0;
unsigned char key_tab_pressed = 0;
unsigned char key_p_pressed = 0;
unsigned char key_f1_pressed = 0;
unsigned char key_f2_pressed = 0;
unsigned char key_f3_pressed = 0;
unsigned char key_f4_pressed = 0;
unsigned char key_f5_pressed = 0;
unsigned char key_f12_pressed = 0;
unsigned char joystick_state[9] = { 0 };

static void sync_special_keys(void)
{
    key_esc_pressed = keyboard_state[0x01];
    key_tab_pressed = keyboard_state[0x0f];
    key_p_pressed   = keyboard_state[0x19];
    key_f1_pressed  = keyboard_state[0x3b];
    key_f2_pressed  = keyboard_state[0x3c];
    key_f3_pressed  = keyboard_state[0x3d];
    key_f4_pressed  = keyboard_state[0x3e];
    key_f5_pressed  = keyboard_state[0x3f];
    key_f12_pressed = keyboard_state[0x58];
}

static SDL_GameController *g_controller = NULL;
static SDL_Joystick *g_joystick = NULL;

#define KEY_QUEUE_SIZE 32
struct KeyEventPair {
    unsigned char scan;
    unsigned char ascii;
};
static struct KeyEventPair g_key_queue[KEY_QUEUE_SIZE];
static int g_key_head = 0;
static int g_key_tail = 0;
static int g_key_count = 0;
static unsigned char pending_ascii_code = 0;

static void key_queue_clear(void)
{
    g_key_head = 0;
    g_key_tail = 0;
    g_key_count = 0;
    pending_ascii_code = 0;
}

static void key_queue_push(unsigned char scan, unsigned char ascii)
{
    if (g_key_count == KEY_QUEUE_SIZE) {
        g_key_head = (g_key_head + 1) % KEY_QUEUE_SIZE;
        --g_key_count;
    }
    g_key_queue[g_key_tail].scan = scan;
    g_key_queue[g_key_tail].ascii = ascii;
    g_key_tail = (g_key_tail + 1) % KEY_QUEUE_SIZE;
    ++g_key_count;
}

static int key_queue_pop(unsigned char *scan, unsigned char *ascii)
{
    if (g_key_count == 0)
        return 0;
    if (scan)
        *scan = g_key_queue[g_key_head].scan;
    if (ascii)
        *ascii = g_key_queue[g_key_head].ascii;
    g_key_head = (g_key_head + 1) % KEY_QUEUE_SIZE;
    --g_key_count;
    return 1;
}

static unsigned char sdl_scancode_to_dos(SDL_Scancode sc)
{
    switch (sc) {
    case SDL_SCANCODE_ESCAPE:       return 0x01;
    case SDL_SCANCODE_1:            return 0x02;
    case SDL_SCANCODE_2:            return 0x03;
    case SDL_SCANCODE_3:            return 0x04;
    case SDL_SCANCODE_4:            return 0x05;
    case SDL_SCANCODE_5:            return 0x06;
    case SDL_SCANCODE_6:            return 0x07;
    case SDL_SCANCODE_7:            return 0x08;
    case SDL_SCANCODE_8:            return 0x09;
    case SDL_SCANCODE_9:            return 0x0a;
    case SDL_SCANCODE_0:            return 0x0b;
    case SDL_SCANCODE_MINUS:        return 0x0c;
    case SDL_SCANCODE_EQUALS:       return 0x0d;
    case SDL_SCANCODE_BACKSPACE:    return 0x0e;
    case SDL_SCANCODE_TAB:          return 0x0f;
    case SDL_SCANCODE_Q:            return 0x10;
    case SDL_SCANCODE_W:            return 0x11;
    case SDL_SCANCODE_E:            return 0x12;
    case SDL_SCANCODE_R:            return 0x13;
    case SDL_SCANCODE_T:            return 0x14;
    case SDL_SCANCODE_Y:            return 0x15;
    case SDL_SCANCODE_U:            return 0x16;
    case SDL_SCANCODE_I:            return 0x17;
    case SDL_SCANCODE_O:            return 0x18;
    case SDL_SCANCODE_P:            return 0x19;
    case SDL_SCANCODE_LEFTBRACKET:  return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
    case SDL_SCANCODE_RETURN:       return 0x1c;
    case SDL_SCANCODE_LCTRL:        return 0x1d;
    case SDL_SCANCODE_A:            return 0x1e;
    case SDL_SCANCODE_S:            return 0x1f;
    case SDL_SCANCODE_D:            return 0x20;
    case SDL_SCANCODE_F:            return 0x21;
    case SDL_SCANCODE_G:            return 0x22;
    case SDL_SCANCODE_H:            return 0x23;
    case SDL_SCANCODE_J:            return 0x24;
    case SDL_SCANCODE_K:            return 0x25;
    case SDL_SCANCODE_L:            return 0x26;
    case SDL_SCANCODE_SEMICOLON:    return 0x27;
    case SDL_SCANCODE_APOSTROPHE:   return 0x28;
    case SDL_SCANCODE_GRAVE:        return 0x29;
    case SDL_SCANCODE_LSHIFT:       return 0x2a;
    case SDL_SCANCODE_BACKSLASH:    return 0x2b;
    case SDL_SCANCODE_Z:            return 0x2c;
    case SDL_SCANCODE_X:            return 0x2d;
    case SDL_SCANCODE_C:            return 0x2e;
    case SDL_SCANCODE_V:            return 0x2f;
    case SDL_SCANCODE_B:            return 0x30;
    case SDL_SCANCODE_N:            return 0x31;
    case SDL_SCANCODE_M:            return 0x32;
    case SDL_SCANCODE_COMMA:        return 0x33;
    case SDL_SCANCODE_PERIOD:       return 0x34;
    case SDL_SCANCODE_SLASH:        return 0x35;
    case SDL_SCANCODE_RSHIFT:       return 0x36;
    case SDL_SCANCODE_KP_MULTIPLY:  return 0x37;
    case SDL_SCANCODE_LALT:         return 0x38;
    case SDL_SCANCODE_SPACE:        return 0x39;
    case SDL_SCANCODE_CAPSLOCK:     return 0x3a;
    case SDL_SCANCODE_F1:           return 0x3b;
    case SDL_SCANCODE_F2:           return 0x3c;
    case SDL_SCANCODE_F3:           return 0x3d;
    case SDL_SCANCODE_F4:           return 0x3e;
    case SDL_SCANCODE_F5:           return 0x3f;
    case SDL_SCANCODE_F6:           return 0x40;
    case SDL_SCANCODE_F7:           return 0x41;
    case SDL_SCANCODE_F8:           return 0x42;
    case SDL_SCANCODE_F9:           return 0x43;
    case SDL_SCANCODE_F10:          return 0x44;
    case SDL_SCANCODE_NUMLOCKCLEAR: return 0x45;
    case SDL_SCANCODE_SCROLLLOCK:   return 0x46;
    case SDL_SCANCODE_KP_7:         return 0x47;
    case SDL_SCANCODE_KP_8:         return 0x48;
    case SDL_SCANCODE_KP_9:         return 0x49;
    case SDL_SCANCODE_KP_MINUS:     return 0x4a;
    case SDL_SCANCODE_KP_4:         return 0x4b;
    case SDL_SCANCODE_KP_5:         return 0x4c;
    case SDL_SCANCODE_KP_6:         return 0x4d;
    case SDL_SCANCODE_KP_PLUS:      return 0x4e;
    case SDL_SCANCODE_KP_1:         return 0x4f;
    case SDL_SCANCODE_KP_2:         return 0x50;
    case SDL_SCANCODE_KP_3:         return 0x51;
    case SDL_SCANCODE_KP_0:         return 0x52;
    case SDL_SCANCODE_KP_PERIOD:    return 0x53;
    case SDL_SCANCODE_F11:          return 0x57;
    case SDL_SCANCODE_F12:          return 0x58;

    /* Extended (0xE0-prefixed -> +0x80) scancodes matching controls.h */
    case SDL_SCANCODE_KP_ENTER:     return 0x9c;
    case SDL_SCANCODE_RCTRL:        return 0x9d;
    case SDL_SCANCODE_KP_DIVIDE:    return 0xb5;
    case SDL_SCANCODE_PRINTSCREEN:  return 0xb7;
    case SDL_SCANCODE_RALT:         return 0xb8;
    case SDL_SCANCODE_HOME:         return 0xc7;
    case SDL_SCANCODE_UP:           return 0xc8;
    case SDL_SCANCODE_PAGEUP:       return 0xc9;
    case SDL_SCANCODE_LEFT:         return 0xcb;
    case SDL_SCANCODE_RIGHT:        return 0xcd;
    case SDL_SCANCODE_END:          return 0xcf;
    case SDL_SCANCODE_DOWN:         return 0xd0;
    case SDL_SCANCODE_PAGEDOWN:     return 0xd1;
    case SDL_SCANCODE_INSERT:       return 0xd2;
    case SDL_SCANCODE_DELETE:       return 0xd3;
    default:                        return 0;
    }
}

static unsigned char sdl_key_to_ascii(const SDL_Keysym *ks)
{
    SDL_Keycode sym = ks->sym;
    int shift = (ks->mod & KMOD_SHIFT) != 0;
    int caps = (ks->mod & KMOD_CAPS) != 0;

    if (sym == SDLK_RETURN || sym == SDLK_KP_ENTER) return 0x0d;
    if (sym == SDLK_BACKSPACE) return 0x08;
    if (sym == SDLK_TAB) return 0x09;
    if (sym == SDLK_ESCAPE) return 0x1b;
    if (sym >= 'a' && sym <= 'z')
        return (unsigned char)((shift ^ caps) ? (sym - 'a' + 'A') : sym);
    if (shift) {
        switch (sym) {
        case '1':  return '!';
        case '2':  return '@';
        case '3':  return '#';
        case '4':  return '$';
        case '5':  return '%';
        case '6':  return '^';
        case '7':  return '&';
        case '8':  return '*';
        case '9':  return '(';
        case '0':  return ')';
        case '-':  return '_';
        case '=':  return '+';
        case '[':  return '{';
        case ']':  return '}';
        case '\\': return '|';
        case ';':  return ':';
        case '\'': return '"';
        case ',':  return '<';
        case '.':  return '>';
        case '/':  return '?';
        case '`':  return '~';
        default:   break;
        }
    }
    if (sym >= 0x20 && sym <= 0x7e)
        return (unsigned char)sym;
    switch (sym) {
    case SDLK_KP_0:        return '0';
    case SDLK_KP_1:        return '1';
    case SDLK_KP_2:        return '2';
    case SDLK_KP_3:        return '3';
    case SDLK_KP_4:        return '4';
    case SDLK_KP_5:        return '5';
    case SDLK_KP_6:        return '6';
    case SDLK_KP_7:        return '7';
    case SDLK_KP_8:        return '8';
    case SDLK_KP_9:        return '9';
    case SDLK_KP_PERIOD:   return '.';
    case SDLK_KP_PLUS:     return '+';
    case SDLK_KP_MINUS:    return '-';
    case SDLK_KP_MULTIPLY: return '*';
    case SDLK_KP_DIVIDE:   return '/';
    default:               return 0;
    }
}

static void sync_joystick_availability(void)
{
    joystick_enabled = (g_controller != NULL || g_joystick != NULL) ? 1 : 0;
    if (joystick_enabled) {
        joystick_center_x = 512;
        joystick_center_y = 512;
    }
}

int platform_input_init(void)
{
    int i, count = SDL_NumJoysticks();

    for (i = 0; i < count; ++i) {
        if (SDL_IsGameController(i)) {
            g_controller = SDL_GameControllerOpen(i);
            if (g_controller)
                break;
        }
    }
    if (!g_controller && count > 0) {
        g_joystick = SDL_JoystickOpen(0);
    }
    sync_joystick_availability();
    return 0;
}

void platform_input_shutdown(void)
{
    if (g_controller) {
        SDL_GameControllerClose(g_controller);
        g_controller = NULL;
    }
    if (g_joystick) {
        SDL_JoystickClose(g_joystick);
        g_joystick = NULL;
    }
    sync_joystick_availability();
}

void platform_input_handle_event(const void *sdl_event)
{
    const SDL_Event *ev = (const SDL_Event *)sdl_event;

    if (ev->type == SDL_KEYDOWN) {
        unsigned char dos = sdl_scancode_to_dos(ev->key.keysym.scancode);
        if (dos) {
            keyboard_state[dos] = 1;
            key_queue_push(dos, sdl_key_to_ascii(&ev->key.keysym));
            sync_special_keys();
        }
    } else if (ev->type == SDL_KEYUP) {
        unsigned char dos = sdl_scancode_to_dos(ev->key.keysym.scancode);
        if (dos) {
            keyboard_state[dos] = 0;
            sync_special_keys();
        }
    } else if (ev->type == SDL_WINDOWEVENT &&
               ev->window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        memset((void *)keyboard_state, 0, sizeof(keyboard_state));
        sync_special_keys();
    } else if (ev->type == SDL_CONTROLLERDEVICEADDED && !g_controller) {
        g_controller = SDL_GameControllerOpen(ev->cdevice.which);
        sync_joystick_availability();
    } else if (ev->type == SDL_CONTROLLERDEVICEREMOVED && g_controller) {
        if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_controller)) == ev->cdevice.which) {
            SDL_GameControllerClose(g_controller);
            g_controller = NULL;
            sync_joystick_availability();
        }
    } else if (ev->type == SDL_JOYDEVICEADDED && !g_controller && !g_joystick) {
        if (!SDL_IsGameController(ev->jdevice.which)) {
            g_joystick = SDL_JoystickOpen(ev->jdevice.which);
            sync_joystick_availability();
        }
    } else if (ev->type == SDL_JOYDEVICEREMOVED && g_joystick) {
        if (SDL_JoystickInstanceID(g_joystick) == ev->jdevice.which) {
            SDL_JoystickClose(g_joystick);
            g_joystick = NULL;
            sync_joystick_availability();
        }
    }
}

/* --- Game-facing keyboard & joystick functions --- */

void install_keyboard(void)
{
    memset((void *)keyboard_state, 0, sizeof(keyboard_state));
    sync_special_keys();
    key_queue_clear();
}

void restore_keyboard(void)
{
    memset((void *)keyboard_state, 0, sizeof(keyboard_state));
    sync_special_keys();
    key_queue_clear();
}

unsigned char get_buffered_scan_code(void)
{
    unsigned char scan = 0;
    unsigned char ascii = 0;

    platform_pump_events();
    if (key_queue_pop(&scan, &ascii)) {
        pending_ascii_code = ascii;
        return scan;
    }
    pending_ascii_code = 0;
    return 0;
}

unsigned char get_buffered_ascii_code(void)
{
    unsigned char code;

    platform_pump_events();
    code = pending_ascii_code;
    pending_ascii_code = 0;
    return code;
}

int platform_kbhit(void)
{
    platform_pump_events();
    return g_key_count > 0;
}

int platform_getch(void)
{
    unsigned char scan = 0;
    unsigned char ch = 0;

    while (g_key_count == 0 && !platform_should_quit()) {
        platform_pump_events();
        SDL_Delay(5);
    }
    if (key_queue_pop(&scan, &ch)) {
        pending_ascii_code = 0;
        return ch ? (int)ch : 0x0d;
    }
    return 0x0d;
}

void read_joystick(void)
{
    int x = 512, y = 512;

    platform_pump_events();
    if (g_controller) {
        int lx = SDL_GameControllerGetAxis(g_controller, SDL_CONTROLLER_AXIS_LEFTX);
        int ly = SDL_GameControllerGetAxis(g_controller, SDL_CONTROLLER_AXIS_LEFTY);
        if (lx > -4096 && lx < 4096) lx = 0;
        if (ly > -4096 && ly < 4096) ly = 0;
        x = 512 + (lx * 512) / 32768;
        y = 512 + (ly * 512) / 32768;
        if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_LEFT))
            x = 0;
        else if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
            x = 1024;
        if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_UP))
            y = 0;
        else if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_DPAD_DOWN))
            y = 1024;
    } else if (g_joystick) {
        int lx = SDL_JoystickGetAxis(g_joystick, 0);
        int ly = SDL_JoystickGetAxis(g_joystick, 1);
        if (lx > -4096 && lx < 4096) lx = 0;
        if (ly > -4096 && ly < 4096) ly = 0;
        x = 512 + (lx * 512) / 32768;
        y = 512 + (ly * 512) / 32768;
    }
    joystick_raw_x = x;
    joystick_raw_y = y;
}

void read_race_joystick(void)
{
    read_joystick();
}

int platform_read_gameport_buttons(void)
{
    /* Active-low button bits in bits 4..7 (0xF0 = no buttons pressed). */
    int bits = 0xf0;

    if (g_controller) {
        if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_A))
            bits &= ~GAMEPORT_BUTTON_1;
        if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_B))
            bits &= ~GAMEPORT_BUTTON_2;
        if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_X))
            bits &= ~GAMEPORT_BUTTON_3;
        if (SDL_GameControllerGetButton(g_controller, SDL_CONTROLLER_BUTTON_Y))
            bits &= ~GAMEPORT_BUTTON_4;
    } else if (g_joystick) {
        if (SDL_JoystickGetButton(g_joystick, 0)) bits &= ~GAMEPORT_BUTTON_1;
        if (SDL_JoystickGetButton(g_joystick, 1)) bits &= ~GAMEPORT_BUTTON_2;
        if (SDL_JoystickGetButton(g_joystick, 2)) bits &= ~GAMEPORT_BUTTON_3;
        if (SDL_JoystickGetButton(g_joystick, 3)) bits &= ~GAMEPORT_BUTTON_4;
    }
    return bits;
}
