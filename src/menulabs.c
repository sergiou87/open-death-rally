#include "drally.h"

/* Labels are edited in place; \xFA is the menu font's spacing glyph. */
char menu_labels[10][9][50] = {
    {
        "Start Racing",
        "Multiplayer Race",
        "Configure",
        "See Hall Of Fame",
        "Credits",
        "Show Preview",
        "Exit",
        "",
        ""
    },
    {
        "Start A New Game",
        "End Current Game",
        "See Current Statistics",
        "Load Game",
        "Save Game",
        "Previous Menu",
        "",
        "",
        ""
    },
    {
        "Local Game",
        "Host Game",
        "Join LAN Game",
        "Join By IP",
        "Previous Menu",
        "",
        "",
        "",
        ""
    },
    {
        "Music Volume",
        "Effect Volume",
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        "Define Keyboard",
#endif
        "Define Gamepad/Joystick",
        "Display",
        "Previous Menu",
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
        "",
#endif
        "",
        "",
        ""
    },
    {
        "Select Tracks",
        "Enter Money",
        "Violence On",
        "UPnP Off",
        "Initialize Game",
        "Previous Menu",
        "",
        "",
        ""
    },
    {
        "", "", "", "", "", "", "", "", ""
    },
    {
        "Accelerate    a",
        "Brake        z",
        "Steer Left    \xFA\xFAleft arrow",
        "Steer Right   \xFA\xFA\xFA\xFA\xFA\xFAright arrow",
        "Turbo Boost  \xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFAspace",
        "Machine Gun  \xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFAleft control",
        "Drop Mine    \xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFAleft alt",
        "Horn        \xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFAspace",
        "Previous Menu"
    },
    {
        "Standard COM1",
        "Standard COM2",
        "Standard COM3",
        "Standard COM4",
        "Custom COM-port",
        "Modem Init String",
        "Tone Dialing",
        "Previous Menu",
        ""
    },
    {
        "Accelerate    a",
        "Brake        z",
        "Steer Left    \xFA\xFAleft arrow",
        "Steer Right   \xFA\xFA\xFA\xFA\xFA\xFAright arrow",
        "Turbo Boost  \xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFAspace",
        "Machine Gun  \xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFAleft control",
        "Drop Mine    \xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFA\xFAleft alt",
        "Previous Menu",
        ""
    },
    {
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        "Window Mode: Fullscreen",
        "Resolution: 1280x960",
#endif
        "Scaling: Normal",
        "Show FPS: Off",
        "Shadows: On",
        "Track Details: On",
        "Status Bar: On",
        "Previous Menu",
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
        "",
        "",
#endif
        ""
    }
};

char difficulty_labels[3][24] = {
    "speed makes me dizzy",
    "i live to ride",
    "petrol in my veins"
};
