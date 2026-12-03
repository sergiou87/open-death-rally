#include "platform.h"
#include "controls.h"
#include "drally.h"
#include <SDL.h>
#include <string.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
#ifdef __vita__
#include <psp2/apputil.h>
#include <psp2/common_dialog.h>
#include <psp2/ime_dialog.h>
#endif
#ifdef __PSP__
#include <pspdisplay.h>
#include <pspgu.h>
#include <psputility.h>
#endif

unsigned char keyboard_state[256];
unsigned char joystick_state[13] = { 0 };

static SDL_GameController *g_controllers[PLATFORM_MAX_GAMEPADS] = { NULL };
static SDL_Joystick *g_joysticks[PLATFORM_MAX_GAMEPADS] = { NULL };

static SDL_GameController *primary_controller(void)
{
    int i;
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (g_controllers[i])
            return g_controllers[i];
    }
    return NULL;
}

static SDL_Joystick *primary_joystick(void)
{
    int i;
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (g_joysticks[i])
            return g_joysticks[i];
    }
    return NULL;
}

static PlatformInputMethod g_last_input_method =
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    PLATFORM_INPUT_GAMEPAD;
#else
    PLATFORM_INPUT_KEYBOARD;
#endif

static PlatformGamepadType g_gamepad_type =
#if defined(__SWITCH__)
    PLATFORM_GAMEPAD_NINTENDO;
#elif defined(__vita__) || defined(__PSP__)
    PLATFORM_GAMEPAD_PLAYSTATION;
#else
    PLATFORM_GAMEPAD_XBOX;
#endif

static unsigned char g_btn_down[PLATFORM_BTN_COUNT];
static unsigned char g_btn_pressed[PLATFORM_BTN_COUNT];
static PlatformMenuOwner g_menu_owner = PLATFORM_MENU_OWNER_ANY;

static int menu_owner_pad_slot(void)
{
    if (g_menu_owner >= PLATFORM_MENU_OWNER_GAMEPAD_0 &&
        g_menu_owner <= PLATFORM_MENU_OWNER_GAMEPAD_3) {
        return (int)(g_menu_owner - PLATFORM_MENU_OWNER_GAMEPAD_0);
    }
    return -1;
}

static SDL_GameController *active_menu_controller(void)
{
    int slot = menu_owner_pad_slot();
    if (g_menu_owner == PLATFORM_MENU_OWNER_KEYBOARD)
        return NULL;
    if (slot >= 0)
        return g_controllers[slot];
    return primary_controller();
}

static SDL_Joystick *active_menu_joystick(void)
{
    int slot = menu_owner_pad_slot();
    if (g_menu_owner == PLATFORM_MENU_OWNER_KEYBOARD)
        return NULL;
    if (slot >= 0)
        return g_joysticks[slot];
    return primary_joystick();
}

static int controller_event_allowed_for_menu(SDL_JoystickID which)
{
    int slot = menu_owner_pad_slot();
    if (g_menu_owner == PLATFORM_MENU_OWNER_KEYBOARD)
        return 0;
    if (slot >= 0) {
        if (!g_controllers[slot])
            return 0;
        return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_controllers[slot])) == which;
    }
    return 1;
}

static int joystick_event_allowed_for_menu(SDL_JoystickID which)
{
    int slot = menu_owner_pad_slot();
    if (g_menu_owner == PLATFORM_MENU_OWNER_KEYBOARD)
        return 0;
    if (slot >= 0) {
        if (!g_joysticks[slot])
            return 0;
        return SDL_JoystickInstanceID(g_joysticks[slot]) == which;
    }
    return 1;
}

static unsigned char filter_menu_keydown_dos(SDL_Scancode sc, unsigned char dos)
{
    (void)sc;
    if (g_menu_owner == PLATFORM_MENU_OWNER_ANY ||
        g_menu_owner == PLATFORM_MENU_OWNER_KEYBOARD)
        return dos;
    /* Gamepad owner: ignore all keyboard input */
    return 0;
}

/* Single-byte latches matching the original DOS keyboard ISR (kbdirq.s / kbdlow.s). */
static unsigned char pending_scan_code = 0;
static unsigned char pending_ascii_code = 0;
static int g_scan_pressed_this_pump = 0;
static SDL_Scancode g_dos_to_sdl[256];
static unsigned char g_sdl_key_down[256];

static void key_latch_clear(void)
{
    pending_scan_code = 0;
    pending_ascii_code = 0;
    g_scan_pressed_this_pump = 0;
}

void platform_input_begin_pump(void)
{
    g_scan_pressed_this_pump = 0;
}

void platform_input_end_pump(void)
{
    int num_keys = 0;
    const Uint8 *sdl_keys = SDL_GetKeyboardState(&num_keys);
    int dos;

    if (!sdl_keys)
        return;

    for (dos = 1; dos < 256; ++dos) {
        if (g_sdl_key_down[dos]) {
            SDL_Scancode sc = g_dos_to_sdl[dos];
            if (sc > 0 && (int)sc < num_keys && !sdl_keys[sc]) {
                g_sdl_key_down[dos] = 0;
                keyboard_state[dos] = 0;
            }
        }
    }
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

static PlatformGamepadType detect_gamepad_type(SDL_GameController *ctrl)
{
#if defined(__SWITCH__)
    (void)ctrl;
    return PLATFORM_GAMEPAD_NINTENDO;
#elif defined(__vita__) || defined(__PSP__)
    (void)ctrl;
    return PLATFORM_GAMEPAD_PLAYSTATION;
#else
    if (!ctrl)
        return PLATFORM_GAMEPAD_XBOX;
    switch (SDL_GameControllerGetType(ctrl)) {
    case SDL_CONTROLLER_TYPE_PS3:
    case SDL_CONTROLLER_TYPE_PS4:
    case SDL_CONTROLLER_TYPE_PS5:
        return PLATFORM_GAMEPAD_PLAYSTATION;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:
#if SDL_VERSION_ATLEAST(2, 24, 0)
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:
#endif
        return PLATFORM_GAMEPAD_NINTENDO;
    default:
        return PLATFORM_GAMEPAD_XBOX;
    }
#endif
}

static SDL_GameControllerButton normalize_face_button(SDL_GameControllerButton btn)
{
#ifdef __SWITCH__
    /* devkitPro switch-sdl2 maps Switch Controller by Xbox position
     * (a:b1, b:b0, x:b3, y:b2). Swap face buttons so physical A/B/X/Y
     * match Nintendo button labels and on-screen glyphs. */
    switch (btn) {
    case SDL_CONTROLLER_BUTTON_A: return SDL_CONTROLLER_BUTTON_B;
    case SDL_CONTROLLER_BUTTON_B: return SDL_CONTROLLER_BUTTON_A;
    case SDL_CONTROLLER_BUTTON_X: return SDL_CONTROLLER_BUTTON_Y;
    case SDL_CONTROLLER_BUTTON_Y: return SDL_CONTROLLER_BUTTON_X;
    default: break;
    }
#endif
    return btn;
}

static int sdl_controller_btn_to_platform(Uint8 btn)
{
    switch (normalize_face_button((SDL_GameControllerButton)btn)) {
    case SDL_CONTROLLER_BUTTON_A:             return PLATFORM_BTN_A;
    case SDL_CONTROLLER_BUTTON_B:             return PLATFORM_BTN_B;
    case SDL_CONTROLLER_BUTTON_X:             return PLATFORM_BTN_X;
    case SDL_CONTROLLER_BUTTON_Y:             return PLATFORM_BTN_Y;
    case SDL_CONTROLLER_BUTTON_START:         return PLATFORM_BTN_START;
    case SDL_CONTROLLER_BUTTON_BACK:          return PLATFORM_BTN_BACK;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  return PLATFORM_BTN_LB;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return PLATFORM_BTN_RB;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:       return PLATFORM_BTN_DPAD_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:     return PLATFORM_BTN_DPAD_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:     return PLATFORM_BTN_DPAD_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:    return PLATFORM_BTN_DPAD_RIGHT;
    default:                                  return -1;
    }
}

static void sync_joystick_availability(void)
{
    SDL_GameController *primary = primary_controller();
    joystick_enabled = (primary != NULL || primary_joystick() != NULL) ? 1 : 0;
    if (primary) {
        g_gamepad_type = detect_gamepad_type(primary);
    }
    if (joystick_enabled) {
        joystick_center_x = 512;
        joystick_center_y = 512;
    }
}

static int find_free_pad_slot(void)
{
    int i;
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (!g_controllers[i] && !g_joysticks[i])
            return i;
    }
    return -1;
}

static int is_device_already_open(SDL_JoystickID id)
{
    int i;
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (g_controllers[i] &&
            SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_controllers[i])) == id)
            return 1;
        if (g_joysticks[i] && SDL_JoystickInstanceID(g_joysticks[i]) == id)
            return 1;
    }
    return 0;
}

int platform_input_init(void)
{
    int i, count = SDL_NumJoysticks();

    /* Disable SDL text input so macOS Press-and-Hold accent popups (e.g. holding 'E')
     * do not intercept arrow keys or swallow SDL_KEYUP events during races. */
    SDL_StopTextInput();

    memset(g_dos_to_sdl, 0, sizeof(g_dos_to_sdl));
    memset(g_sdl_key_down, 0, sizeof(g_sdl_key_down));
    for (i = 0; i < SDL_NUM_SCANCODES; ++i) {
        unsigned char dos = sdl_scancode_to_dos((SDL_Scancode)i);
        if (dos) {
            g_dos_to_sdl[dos] = (SDL_Scancode)i;
        }
    }

    for (i = 0; i < count; ++i) {
        int slot = find_free_pad_slot();
        if (slot < 0)
            break;
        if (SDL_IsGameController(i)) {
            g_controllers[slot] = SDL_GameControllerOpen(i);
        } else {
            g_joysticks[slot] = SDL_JoystickOpen(i);
        }
    }
    sync_joystick_availability();
    return 0;
}

void platform_input_shutdown(void)
{
    int i;
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (g_controllers[i]) {
            SDL_GameControllerClose(g_controllers[i]);
            g_controllers[i] = NULL;
        }
        if (g_joysticks[i]) {
            SDL_JoystickClose(g_joysticks[i]);
            g_joysticks[i] = NULL;
        }
    }
    sync_joystick_availability();
}

void platform_input_handle_event(const void *sdl_event)
{
    const SDL_Event *ev = (const SDL_Event *)sdl_event;

    if (ev->type == SDL_KEYDOWN) {
        if (ev->key.repeat)
            return;
        unsigned char dos = sdl_scancode_to_dos(ev->key.keysym.scancode);
        unsigned char menu_dos = filter_menu_keydown_dos(ev->key.keysym.scancode, dos);
        if (dos) {
            keyboard_state[dos] = 1;
            g_sdl_key_down[dos] = 1;
        }
        if (menu_dos) {
            g_last_input_method = PLATFORM_INPUT_KEYBOARD;
            pending_scan_code = menu_dos;
            pending_ascii_code = sdl_key_to_ascii(&ev->key.keysym);
            g_scan_pressed_this_pump = 1;
        }
    } else if (ev->type == SDL_KEYUP) {
        unsigned char dos = sdl_scancode_to_dos(ev->key.keysym.scancode);
        if (dos) {
            keyboard_state[dos] = 0;
            g_sdl_key_down[dos] = 0;
            /* Match DOS kbdirq.s .Lbreak: release clears the scan latch but leaves ASCII intact. */
            if (!g_scan_pressed_this_pump) {
                pending_scan_code = 0;
            }
        }
    } else if (ev->type == SDL_CONTROLLERBUTTONDOWN) {
        if (controller_event_allowed_for_menu(ev->cbutton.which)) {
            int btn = sdl_controller_btn_to_platform(ev->cbutton.button);
            g_last_input_method = PLATFORM_INPUT_GAMEPAD;
            if (btn >= 0 && btn < PLATFORM_BTN_COUNT) {
                g_btn_down[btn] = 1;
                g_btn_pressed[btn] = 1;
            }
        }
    } else if (ev->type == SDL_CONTROLLERBUTTONUP) {
        if (controller_event_allowed_for_menu(ev->cbutton.which)) {
            int btn = sdl_controller_btn_to_platform(ev->cbutton.button);
            if (btn >= 0 && btn < PLATFORM_BTN_COUNT) {
                g_btn_down[btn] = 0;
            }
        }
    } else if (ev->type == SDL_CONTROLLERAXISMOTION) {
        if (controller_event_allowed_for_menu(ev->caxis.which)) {
            if (ev->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ||
                ev->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT) {
                int btn = (ev->caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT)
                          ? PLATFORM_BTN_LT : PLATFORM_BTN_RT;
                if (ev->caxis.value > 10000) {
                    g_last_input_method = PLATFORM_INPUT_GAMEPAD;
                    if (!g_btn_down[btn])
                        g_btn_pressed[btn] = 1;
                    g_btn_down[btn] = 1;
                } else if (ev->caxis.value < 6000) {
                    g_btn_down[btn] = 0;
                }
            } else if (ev->caxis.value > 16000 || ev->caxis.value < -16000) {
                g_last_input_method = PLATFORM_INPUT_GAMEPAD;
            }
        }
    } else if (ev->type == SDL_JOYBUTTONDOWN && !active_menu_controller()) {
        if (joystick_event_allowed_for_menu(ev->jbutton.which)) {
            g_last_input_method = PLATFORM_INPUT_GAMEPAD;
            if (ev->jbutton.button < 4) {
                g_btn_down[ev->jbutton.button] = 1;
                g_btn_pressed[ev->jbutton.button] = 1;
            } else if (ev->jbutton.button < 8) {
                int btn = PLATFORM_BTN_LB + (ev->jbutton.button - 4);
                g_btn_down[btn] = 1;
                g_btn_pressed[btn] = 1;
            }
        }
    } else if (ev->type == SDL_JOYBUTTONUP && !active_menu_controller()) {
        if (joystick_event_allowed_for_menu(ev->jbutton.which)) {
            if (ev->jbutton.button < 4) {
                g_btn_down[ev->jbutton.button] = 0;
            } else if (ev->jbutton.button < 8) {
                int btn = PLATFORM_BTN_LB + (ev->jbutton.button - 4);
                g_btn_down[btn] = 0;
            }
        }
    } else if (ev->type == SDL_WINDOWEVENT &&
               ev->window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
        memset((void *)keyboard_state, 0, sizeof(keyboard_state));
        memset(g_sdl_key_down, 0, sizeof(g_sdl_key_down));
        memset(g_btn_down, 0, sizeof(g_btn_down));
        memset(g_btn_pressed, 0, sizeof(g_btn_pressed));
        key_latch_clear();
    } else if (ev->type == SDL_CONTROLLERDEVICEADDED) {
        int slot = find_free_pad_slot();
        if (slot >= 0) {
            SDL_GameController *gc = SDL_GameControllerOpen(ev->cdevice.which);
            if (gc) {
                SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gc));
                if (is_device_already_open(id)) {
                    SDL_GameControllerClose(gc);
                } else {
                    g_controllers[slot] = gc;
                    sync_joystick_availability();
                }
            }
        }
    } else if (ev->type == SDL_CONTROLLERDEVICEREMOVED) {
        int i;
        for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
            if (g_controllers[i] &&
                SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_controllers[i])) == ev->cdevice.which) {
                SDL_GameControllerClose(g_controllers[i]);
                g_controllers[i] = NULL;
                sync_joystick_availability();
                break;
            }
        }
    } else if (ev->type == SDL_JOYDEVICEADDED) {
        if (!SDL_IsGameController(ev->jdevice.which)) {
            int slot = find_free_pad_slot();
            if (slot >= 0) {
                SDL_Joystick *js = SDL_JoystickOpen(ev->jdevice.which);
                if (js) {
                    if (is_device_already_open(SDL_JoystickInstanceID(js))) {
                        SDL_JoystickClose(js);
                    } else {
                        g_joysticks[slot] = js;
                        sync_joystick_availability();
                    }
                }
            }
        }
    } else if (ev->type == SDL_JOYDEVICEREMOVED) {
        int i;
        for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
            if (g_joysticks[i] && SDL_JoystickInstanceID(g_joysticks[i]) == ev->jdevice.which) {
                SDL_JoystickClose(g_joysticks[i]);
                g_joysticks[i] = NULL;
                sync_joystick_availability();
                break;
            }
        }
    }
}

/* --- Game-facing keyboard & joystick functions --- */

void install_keyboard(void)
{
    memset((void *)keyboard_state, 0, sizeof(keyboard_state));
    memset(g_sdl_key_down, 0, sizeof(g_sdl_key_down));
    key_latch_clear();
}

void restore_keyboard(void)
{
    memset((void *)keyboard_state, 0, sizeof(keyboard_state));
    memset(g_sdl_key_down, 0, sizeof(g_sdl_key_down));
    key_latch_clear();
}

unsigned char get_buffered_scan_code(void)
{
    unsigned char scan;

    platform_pump_events();
    scan = pending_scan_code;
    pending_scan_code = 0;
    return scan;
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
    return pending_scan_code != 0 || pending_ascii_code != 0;
}

int platform_getch(void)
{
    unsigned char ch;

    while (pending_scan_code == 0 && pending_ascii_code == 0 && !platform_should_quit()) {
        platform_pump_events();
        SDL_Delay(5);
    }
    ch = pending_ascii_code;
    pending_scan_code = 0;
    pending_ascii_code = 0;
    return ch ? (int)ch : 0x0d;
}

void platform_input_set_menu_owner(PlatformMenuOwner owner)
{
    int slot;

    g_menu_owner = owner;
    key_latch_clear();
    memset(g_btn_down, 0, sizeof(g_btn_down));
    memset(g_btn_pressed, 0, sizeof(g_btn_pressed));

    slot = menu_owner_pad_slot();
    if (slot >= 0) {
        g_last_input_method = PLATFORM_INPUT_GAMEPAD;
        if (g_controllers[slot])
            g_gamepad_type = detect_gamepad_type(g_controllers[slot]);
    } else if (owner == PLATFORM_MENU_OWNER_KEYBOARD) {
        g_last_input_method = PLATFORM_INPUT_KEYBOARD;
    } else {
        SDL_GameController *primary = primary_controller();
        if (primary)
            g_gamepad_type = detect_gamepad_type(primary);
    }
}

void read_joystick(void)
{
    int x = 512, y = 512;
    SDL_GameController *ctrl = active_menu_controller();
    SDL_Joystick *joy = active_menu_joystick();

    platform_pump_events();
    if (ctrl) {
        int lx = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTX);
        int ly = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTY);
        if (lx > -4096 && lx < 4096) lx = 0;
        if (ly > -4096 && ly < 4096) ly = 0;
        x = 512 + (lx * 512) / 32768;
        y = 512 + (ly * 512) / 32768;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_LEFT))
            x = 0;
        else if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
            x = 1024;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_UP))
            y = 0;
        else if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_DOWN))
            y = 1024;
    } else if (joy) {
        int lx = SDL_JoystickGetAxis(joy, 0);
        int ly = SDL_JoystickGetAxis(joy, 1);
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
    SDL_GameController *ctrl = active_menu_controller();
    SDL_Joystick *joy = active_menu_joystick();

    if (ctrl) {
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_A)))
            bits &= ~GAMEPORT_BUTTON_1;
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_B)))
            bits &= ~GAMEPORT_BUTTON_2;
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_X)))
            bits &= ~GAMEPORT_BUTTON_3;
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_Y)))
            bits &= ~GAMEPORT_BUTTON_4;
    } else if (joy) {
        if (SDL_JoystickGetButton(joy, 0)) bits &= ~GAMEPORT_BUTTON_1;
        if (SDL_JoystickGetButton(joy, 1)) bits &= ~GAMEPORT_BUTTON_2;
        if (SDL_JoystickGetButton(joy, 2)) bits &= ~GAMEPORT_BUTTON_3;
        if (SDL_JoystickGetButton(joy, 3)) bits &= ~GAMEPORT_BUTTON_4;
    }
    return bits;
}

PlatformInputMethod platform_input_get_last_method(void)
{
    return g_last_input_method;
}

PlatformGamepadType platform_input_get_gamepad_type(void)
{
    return g_gamepad_type;
}

int platform_input_has_gamepad(void)
{
    return (primary_controller() != NULL || primary_joystick() != NULL) ? 1 : 0;
}

int platform_input_gamepad_count(void)
{
    int i, count = 0;
    for (i = 0; i < PLATFORM_MAX_GAMEPADS; ++i) {
        if (g_controllers[i] || g_joysticks[i])
            ++count;
    }
    return count;
}

int platform_input_gamepad_is_connected(int pad_index)
{
    if (pad_index < 0 || pad_index >= PLATFORM_MAX_GAMEPADS)
        return 0;
    return (g_controllers[pad_index] != NULL || g_joysticks[pad_index] != NULL) ? 1 : 0;
}

int platform_input_read_gamepad_controls(int pad_index)
{
    int controls = 0;
    unsigned char state[13] = { 0 };
    SDL_GameController *ctrl;
    SDL_Joystick *joy;
    int x = 512, y = 512;
    int cx = joystick_center_x ? joystick_center_x : 512;
    int cy = joystick_center_y ? joystick_center_y : 512;

    if (pad_index < 0 || pad_index >= PLATFORM_MAX_GAMEPADS)
        return 0;

    ctrl = g_controllers[pad_index];
    joy = g_joysticks[pad_index];

    if (ctrl) {
        int lx = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTX);
        int ly = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTY);
        int lt = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_TRIGGERLEFT);
        int rt = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);

        if (lx > -4096 && lx < 4096) lx = 0;
        if (ly > -4096 && ly < 4096) ly = 0;
        x = 512 + (lx * 512) / 32768;
        y = 512 + (ly * 512) / 32768;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_LEFT))
            x = 0;
        else if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
            x = 1024;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_UP))
            y = 0;
        else if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_DOWN))
            y = 1024;

        if (cx - 50 > x) state[joystick_actions[0]] = 1;
        if (cx + 50 < x) state[joystick_actions[1]] = 1;
        if (cy - 50 > y) state[joystick_actions[2]] = 1;
        if (cy + 50 < y) state[joystick_actions[3]] = 1;
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_A)))
            state[joystick_actions[4]] = 1;
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_B)))
            state[joystick_actions[5]] = 1;
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_X)))
            state[joystick_actions[6]] = 1;
        if (SDL_GameControllerGetButton(ctrl, normalize_face_button(SDL_CONTROLLER_BUTTON_Y)))
            state[joystick_actions[7]] = 1;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_LEFTSHOULDER))
            state[joystick_actions[8]] = 1;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))
            state[joystick_actions[9]] = 1;
        if (lt > 10000)
            state[joystick_actions[10]] = 1;
        if (rt > 10000)
            state[joystick_actions[11]] = 1;
    } else if (joy) {
        int lx = SDL_JoystickGetAxis(joy, 0);
        int ly = SDL_JoystickGetAxis(joy, 1);

        if (lx > -4096 && lx < 4096) lx = 0;
        if (ly > -4096 && ly < 4096) ly = 0;
        x = 512 + (lx * 512) / 32768;
        y = 512 + (ly * 512) / 32768;

        if (cx - 50 > x) state[joystick_actions[0]] = 1;
        if (cx + 50 < x) state[joystick_actions[1]] = 1;
        if (cy - 50 > y) state[joystick_actions[2]] = 1;
        if (cy + 50 < y) state[joystick_actions[3]] = 1;
        if (SDL_JoystickGetButton(joy, 0)) state[joystick_actions[4]] = 1;
        if (SDL_JoystickGetButton(joy, 1)) state[joystick_actions[5]] = 1;
        if (SDL_JoystickGetButton(joy, 2)) state[joystick_actions[6]] = 1;
        if (SDL_JoystickGetButton(joy, 3)) state[joystick_actions[7]] = 1;
        if (SDL_JoystickGetButton(joy, 4)) state[joystick_actions[8]] = 1;
        if (SDL_JoystickGetButton(joy, 5)) state[joystick_actions[9]] = 1;
        if (SDL_JoystickGetButton(joy, 6)) state[joystick_actions[10]] = 1;
        if (SDL_JoystickGetButton(joy, 7)) state[joystick_actions[11]] = 1;
    }

    if (joystick_accelerate >= 0 && joystick_accelerate < 13 && state[joystick_accelerate])
        controls |= 1;
    if (joystick_brake >= 0 && joystick_brake < 13 && state[joystick_brake])
        controls |= 2;
    if (joystick_left >= 0 && joystick_left < 13 && state[joystick_left])
        controls |= 4;
    if (joystick_right >= 0 && joystick_right < 13 && state[joystick_right])
        controls |= 8;
    if (joystick_turbo >= 0 && joystick_turbo < 13 && state[joystick_turbo])
        controls |= 0x10;
    if (joystick_gun >= 0 && joystick_gun < 13 && state[joystick_gun])
        controls |= 0x20;
    if (joystick_mine >= 0 && joystick_mine < 13 && state[joystick_mine])
        controls |= 0x40;

    return controls;
}

int platform_input_read_keyboard_p2_controls(void)
{
    int controls = 0;

    /* WASD + Left Shift (turbo), Q/Tab (gun), E (mine) */
    if (keyboard_state[0x11]) controls |= 1;    /* W: accelerate */
    if (keyboard_state[0x1f]) controls |= 2;    /* S: brake */
    if (keyboard_state[0x1e]) controls |= 4;    /* A: left */
    if (keyboard_state[0x20]) controls |= 8;    /* D: right */
    if (keyboard_state[0x2a]) controls |= 0x10; /* LShift: turbo */
    if (keyboard_state[0x10] || keyboard_state[0x0f]) controls |= 0x20; /* Q / Tab: gun */
    if (keyboard_state[0x12]) controls |= 0x40; /* E: mine */
    return controls;
}

int platform_input_consume_button(PlatformGamepadButton btn)
{
    int pressed;

    platform_pump_events();
    if (btn < 0 || btn >= PLATFORM_BTN_COUNT)
        return 0;
    pressed = g_btn_pressed[btn];
    g_btn_pressed[btn] = 0;
    return pressed;
}

int platform_input_is_button_down(PlatformGamepadButton btn)
{
    platform_pump_events();
    if (btn < 0 || btn >= PLATFORM_BTN_COUNT)
        return 0;
    return g_btn_down[btn];
}

void platform_input_clear_buttons(void)
{
    memset(g_btn_pressed, 0, sizeof(g_btn_pressed));
}

int platform_prompt_text(const char *title, char *out_buf, int max_len,
                         const unsigned char *allowed)
{
#ifdef __SWITCH__
    SwkbdConfig kbd;
    Result rc;
    AppletType applet_type;
    char initial_utf8[64];
    char result_buf[256];
    const char *prompt_title = (title && title[0]) ? title : "Enter text";
    u32 disable_mask = 0;
    int i, out_pos;

    if (!out_buf || max_len <= 0)
        return -1;
    if (max_len > 63)
        max_len = 63;

    /* Native swkbd is unreliable / crashes when launched from Applet Mode
     * (Album) alongside an active SDL2/OpenGL context; fall back to the
     * built-in OSK unless running as a full Application. */
    applet_type = appletGetAppletType();
    if (applet_type != AppletType_Application &&
        applet_type != AppletType_SystemApplication)
        return -1;

    rc = swkbdCreate(&kbd, 0);
    if (R_FAILED(rc))
        return -1;

    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetType(&kbd, SwkbdType_QWERTY);
    swkbdConfigSetTextDrawType(&kbd, SwkbdTextDrawType_Line);
    swkbdConfigSetReturnButtonFlag(&kbd, 0);
    swkbdConfigSetHeaderText(&kbd, prompt_title);
    swkbdConfigSetGuideText(&kbd, prompt_title);
    swkbdConfigSetStringLenMax(&kbd, (u32)max_len);
    swkbdConfigSetInitialCursorPos(&kbd, 1);
    swkbdConfigSetBlurBackground(&kbd, 1);

    if (allowed && !allowed[' '])
        disable_mask |= SwkbdKeyDisableBitmask_Space;
    if (disable_mask)
        swkbdConfigSetKeySetDisableBitmask(&kbd, disable_mask);

    for (i = 0; out_buf[i] && i < max_len; ++i) {
        unsigned char c = (unsigned char)out_buf[i];
        if (c >= 'a' && c <= 'z')
            c = (unsigned char)(c - 32);
        initial_utf8[i] = (char)c;
    }
    initial_utf8[i] = '\0';
    if (initial_utf8[0])
        swkbdConfigSetInitialText(&kbd, initial_utf8);

    memset(result_buf, 0, sizeof(result_buf));
    rc = swkbdShow(&kbd, result_buf, sizeof(result_buf));
    swkbdClose(&kbd);

    /* Drain any button/key presses from closing the applet. */
    platform_pump_events();
    memset((void *)keyboard_state, 0, sizeof(keyboard_state));
    memset(g_sdl_key_down, 0, sizeof(g_sdl_key_down));
    memset(g_btn_down, 0, sizeof(g_btn_down));
    memset(g_btn_pressed, 0, sizeof(g_btn_pressed));
    key_latch_clear();
    platform_video_present();

    if (R_SUCCEEDED(rc)) {
        out_pos = 0;
        for (i = 0; result_buf[i] && out_pos < max_len; ++i) {
            unsigned char c = (unsigned char)result_buf[i];
            if (c >= 0x20 && c <= 0x7E)
                out_buf[out_pos++] = (char)c;
        }
        out_buf[out_pos] = '\0';
        return 1;
    }
    if (rc == MAKERESULT(Module_Libnx, LibnxError_LibAppletBadExit))
        return 0;
    return -1;
#elif defined(__vita__)
    (void)allowed;
    static int g_vita_common_dialog_configured = 0;
    static SceWChar16 title_utf16[SCE_IME_DIALOG_MAX_TITLE_LENGTH + 1];
    static SceWChar16 initial_utf16[SCE_IME_DIALOG_MAX_TEXT_LENGTH + 1];
    static SceWChar16 input_utf16[SCE_IME_DIALOG_MAX_TEXT_LENGTH + 1];
    SceImeDialogParam param;
    SceImeDialogResult result;
    const char *prompt_title = (title && title[0]) ? title : "Enter text";
    int i, out_pos;

    if (!out_buf || max_len <= 0)
        return -1;
    if (max_len > SCE_IME_DIALOG_MAX_TEXT_LENGTH)
        max_len = SCE_IME_DIALOG_MAX_TEXT_LENGTH;

    if (!g_vita_common_dialog_configured) {
        SceCommonDialogConfigParam cfg;
        int lang = SCE_SYSTEM_PARAM_LANG_ENGLISH_US;
        int enter = SCE_SYSTEM_PARAM_ENTER_BUTTON_CROSS;
        sceCommonDialogConfigParamInit(&cfg);
        if (sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_LANG, &lang) >= 0)
            cfg.language = (SceSystemParamLang)lang;
        if (sceAppUtilSystemParamGetInt(SCE_SYSTEM_PARAM_ID_ENTER_BUTTON, &enter) >= 0)
            cfg.enterButtonAssign = (SceSystemParamEnterButtonAssign)enter;
        sceCommonDialogSetConfigParam(&cfg);
        g_vita_common_dialog_configured = 1;
    }

    for (i = 0; prompt_title[i] && i < SCE_IME_DIALOG_MAX_TITLE_LENGTH; ++i)
        title_utf16[i] = (SceWChar16)(unsigned char)prompt_title[i];
    title_utf16[i] = 0;

    for (i = 0; out_buf[i] && i < max_len; ++i) {
        unsigned char c = (unsigned char)out_buf[i];
        if (c >= 'a' && c <= 'z')
            c = (unsigned char)(c - 32);
        initial_utf16[i] = (SceWChar16)c;
    }
    initial_utf16[i] = 0;
    memset(input_utf16, 0, sizeof(input_utf16));

    sceImeDialogParamInit(&param);
    param.supportedLanguages = 0;
    param.languagesForced = SCE_FALSE;
    param.type = SCE_IME_TYPE_BASIC_LATIN;
    param.option = 0;
    param.dialogMode = SCE_IME_DIALOG_DIALOG_MODE_WITH_CANCEL;
    param.textBoxMode = SCE_IME_DIALOG_TEXTBOX_MODE_WITH_CLEAR;
    param.title = title_utf16;
    param.maxTextLength = (SceUInt32)max_len;
    param.initialText = initial_utf16;
    param.inputTextBuffer = input_utf16;

    if (sceImeDialogInit(&param) < 0)
        return -1;

    while (sceImeDialogGetStatus() != SCE_COMMON_DIALOG_STATUS_FINISHED) {
        if (platform_should_quit())
            sceImeDialogAbort();
        platform_pump_events();
        /* SDL2's VITA gxm RenderPresent runs sceCommonDialogUpdate + VSync. */
        platform_video_present();
    }

    memset(&result, 0, sizeof(result));
    sceImeDialogGetResult(&result);
    sceImeDialogTerm();

    /* Drain any button/key presses from closing the dialog. */
    platform_pump_events();
    memset((void *)keyboard_state, 0, sizeof(keyboard_state));
    memset(g_sdl_key_down, 0, sizeof(g_sdl_key_down));
    memset(g_btn_down, 0, sizeof(g_btn_down));
    memset(g_btn_pressed, 0, sizeof(g_btn_pressed));
    key_latch_clear();
    platform_video_present();

    if (result.result == SCE_COMMON_DIALOG_RESULT_OK &&
        result.button == SCE_IME_DIALOG_BUTTON_ENTER) {
        out_pos = 0;
        for (i = 0; input_utf16[i] && out_pos < max_len; ++i) {
            SceWChar16 wc = input_utf16[i];
            if (wc >= 0x20 && wc <= 0x7E)
                out_buf[out_pos++] = (char)wc;
        }
        out_buf[out_pos] = '\0';
        return 1;
    }
    return 0;
#elif defined(__PSP__)
    (void)allowed;
    static unsigned int __attribute__((aligned(16))) osk_gu_list[256];
    static unsigned short desc_utf16[64];
    static unsigned short intext_utf16[64];
    static unsigned short outtext_utf16[64];
    SceUtilityOskData data;
    SceUtilityOskParams params;
    const char *prompt_title = (title && title[0]) ? title : "Enter text";
    int i, out_pos, done = 0;

    if (!out_buf || max_len <= 0)
        return -1;
    if (max_len > 63)
        max_len = 63;

    memset(desc_utf16, 0, sizeof(desc_utf16));
    memset(intext_utf16, 0, sizeof(intext_utf16));
    memset(outtext_utf16, 0, sizeof(outtext_utf16));

    for (i = 0; prompt_title[i] && i < 63; ++i)
        desc_utf16[i] = (unsigned short)(unsigned char)prompt_title[i];

    for (i = 0; out_buf[i] && i < max_len; ++i) {
        unsigned char c = (unsigned char)out_buf[i];
        if (c >= 'a' && c <= 'z')
            c = (unsigned char)(c - 32);
        intext_utf16[i] = (unsigned short)c;
    }

    memset(&data, 0, sizeof(data));
    data.language = PSP_UTILITY_OSK_LANGUAGE_DEFAULT;
    data.lines = 1;
    data.unk_24 = 1;
    data.inputtype = PSP_UTILITY_OSK_INPUTTYPE_LATIN_UPPERCASE |
                     PSP_UTILITY_OSK_INPUTTYPE_LATIN_LOWERCASE |
                     PSP_UTILITY_OSK_INPUTTYPE_LATIN_DIGIT |
                     PSP_UTILITY_OSK_INPUTTYPE_LATIN_SYMBOL;
    data.desc = desc_utf16;
    data.intext = intext_utf16;
    data.outtextlength = max_len + 1;
    data.outtextlimit = max_len;
    data.outtext = outtext_utf16;

    memset(&params, 0, sizeof(params));
    params.base.size = sizeof(params);
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &params.base.language);
    sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_BUTTON_SWAP, &params.base.buttonSwap);
    params.base.graphicsThread = 17;
    params.base.accessThread = 19;
    params.base.fontThread = 18;
    params.base.soundThread = 16;
    params.datacount = 1;
    params.data = &data;

    if (sceUtilityOskInitStart(&params) < 0)
        return -1;

    while (!done) {
        sceGuStart(GU_DIRECT, osk_gu_list);
        sceGuClearColor(0xff000000);
        sceGuClear(GU_COLOR_BUFFER_BIT);
        sceGuFinish();
        sceGuSync(0, 0);

        switch (sceUtilityOskGetStatus()) {
        case PSP_UTILITY_DIALOG_VISIBLE:
            sceUtilityOskUpdate(1);
            break;
        case PSP_UTILITY_DIALOG_QUIT:
            sceUtilityOskShutdownStart();
            break;
        case PSP_UTILITY_DIALOG_NONE:
            done = 1;
            break;
        default:
            break;
        }

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    /* Restore GU state expected by SDL2's PSP renderer after utility dialog. */
    sceGuStart(GU_DIRECT, osk_gu_list);
    sceGuOffset(2048 - (480 / 2), 2048 - (272 / 2));
    sceGuViewport(2048, 2048, 480, 272);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuDisable(GU_LIGHTING);
    sceGuDisable(GU_ALPHA_TEST);
    sceGuDisable(GU_BLEND);
    sceGuDisable(GU_STENCIL_TEST);
    sceGuDisable(GU_FOG);
    sceGuScissor(0, 0, 480, 272);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuColor(0xffffffff);
    sceGuShadeModel(GU_SMOOTH);
    sceGuFinish();
    sceGuSync(0, 0);

    /* Drain any button/key presses from closing the dialog. */
    platform_pump_events();
    memset((void *)keyboard_state, 0, sizeof(keyboard_state));
    memset(g_sdl_key_down, 0, sizeof(g_sdl_key_down));
    memset(g_btn_down, 0, sizeof(g_btn_down));
    memset(g_btn_pressed, 0, sizeof(g_btn_pressed));
    key_latch_clear();
    platform_video_present();

    if (data.result == PSP_UTILITY_OSK_RESULT_CHANGED) {
        out_pos = 0;
        for (i = 0; outtext_utf16[i] && out_pos < max_len; ++i) {
            unsigned short wc = outtext_utf16[i];
            if (wc >= 0x20 && wc <= 0x7E)
                out_buf[out_pos++] = (char)wc;
        }
        out_buf[out_pos] = '\0';
        return 1;
    }
    if (data.result == PSP_UTILITY_OSK_RESULT_UNCHANGED)
        return 1;
    return 0;
#else
    (void)title;
    (void)out_buf;
    (void)max_len;
    (void)allowed;
    /* Native platform on-screen keyboards (e.g. mobile/Steam Deck native IME)
     * can be wired here and return 1 (confirmed) or 0 (cancelled).
     * Return -1 to use the built-in OSK. */
    return -1;
#endif
}
