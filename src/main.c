#include <i86.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "drally.h"

int find_argument(const char *argument)
{
    int index;

    for (index = 1; index < argument_count; ++index) {
        if (stricmp(argument, arguments[index]) == 0) {
            return index;
        }
    }
    return 0;
}

void print_startup_banner(void)
{
    printf("\nDeath Rally *** Full Version 1.1\nCopyright (c) 1995, 1996 Remedy Entertainment, Ltd.\n");
    printf("\n");
    if (find_argument("/w")) {
        windows_mode = 1;
    }
    windows_directory = getenv("WINDIR");
    if (windows_directory != NULL) {
        printf("Windows 95 detected.\n");
        windows_mode = 1;
    } else {
        printf("Use \"/W\" parameter, if you are running under Windows 95 shell.\n");
    }
}

void startup_keyboard_abort(void)
{
    restore_keyboard();
    restore_text_mode();
    printf("DEATH RALLY Exit: CTRL+ALT+DEL pressed!\n");
    exit(0x70);
}

void restore_text_console(void)
{
    union REGS regs;

    regs.w.ax = 3;
    int386(INT_BIOS_VIDEO, &regs, &regs);
    regs.w.ax = 0x100;
    regs.w.cx = 0x708;
    int386(INT_BIOS_VIDEO, &regs, &regs);
    regs.w.ax = 0x200;
    regs.w.bx = 0;
    regs.w.dx = 0x1700;
    int386(INT_BIOS_VIDEO, &regs, &regs);
}

void main(int argc, char **argv)
{
    int index;

    argument_count = argc;
    for (index = 0; index < 10; ++index) {
        arguments[index] = argv[index];
    }
    print_startup_banner();
    initialize_runtime();
    if (windows_mode) {
        driver_windows_mode = 1;
    }
    if (windows_mode) {
        set_timer_rate(70, 0);
    } else {
        set_timer_rate(70, 1);
    }
    keyboard_abort_handler = startup_keyboard_abort;
    install_keyboard();
    run_game();
    restore_keyboard();
    if (multiplayer_enabled) {
        shutdown_multiplayer();
    }
    shutdown_runtime();
    restore_text_console();
    bpa_read("MENU.BPA", (void *)0xb8000, "dr.bin");
}
