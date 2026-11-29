#include "drally.h"

/* Labels are edited in place; \xFA is the menu font's spacing glyph. */
char menu_labels[9][9][50] = {
    {
        "Start Racing",
        "Multiplayer Race",
        "Configure",
        "See Hall Of Fame",
        "Credits",
        "Show Preview",
        "Exit To DOS",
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
        "Initialize A New Game",
        "Join An Existing Game",
        "Network Connection",
        "Serial Connection",
        "Dial Modem",
        "Answer Modem",
        "Serial/COM Options",
        "Previous Menu",
        ""
    },
    {
        "Music Volume",
        "Effect Volume",
        "Define Keyboard",
        "Define Gamepad/Joystick",
        "Gamepad Disabled",
        "Previous Menu",
        "",
        "",
        ""
    },
    {
        "Select Tracks",
        "Enter Money",
        "Violence On",
        "Initialize Game",
        "Previous Menu",
        "",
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
    }
};

char difficulty_labels[3][24] = {
    "speed makes me dizzy",
    "i live to ride",
    "petrol in my veins"
};
