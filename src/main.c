#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __PSP__
#include <SDL.h>
#endif

#include "drally.h"
#include "platform/platform.h"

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

static void print_usage(const char *prog)
{
    printf("Usage: %s [--data <path>] [options]\n", prog);
    printf("  --data <path>, -d <path>  Path to original Death Rally data files\n");
    printf("  --help, -h                Show this help message\n");
}

void print_startup_banner(void)
{
    printf("\nOpen Death Rally (based on Death Rally v1.1)\n");
    printf("Original game Copyright (c) 1995, 1996 Remedy Entertainment, Ltd.\n");
    printf("Data directory: %s\n\n", platform_get_data_dir());
}

void startup_keyboard_abort(void)
{
    restore_keyboard();
    restore_text_mode();
    platform_shutdown();
    exit(0);
}

void restore_text_console(void)
{
    /* Windowed SDL2 mode does not need BIOS text mode restoration. */
}

int main(int argc, char **argv)
{
    int index;
    int stored = 0;
    const char *cli_data_dir = NULL;

    for (index = 0; index < 10; ++index) {
        arguments[index] = NULL;
    }

    if (argc > 0) {
        arguments[stored++] = argv[0];
    }

    for (index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--help") == 0 || strcmp(argv[index], "-h") == 0) {
            print_usage(argv[0]);
            return 0;
        }
        if ((strcmp(argv[index], "--data") == 0 || strcmp(argv[index], "-d") == 0) && index + 1 < argc) {
            cli_data_dir = argv[++index];
            continue;
        }
        if (strncmp(argv[index], "--data=", 7) == 0) {
            cli_data_dir = argv[index] + 7;
            continue;
        }
        if (stored < 10) {
            arguments[stored++] = argv[index];
        }
    }
    argument_count = stored;

    if (platform_init() != 0) {
        fprintf(stderr, "Failed to initialize SDL2 platform.\n");
        return 1;
    }

    if (!platform_ensure_data_dir(cli_data_dir)) {
        platform_shutdown();
        return 0;
    }

    print_startup_banner();

    initialize_runtime();
    set_timer_rate(70, 0);
    keyboard_abort_handler = startup_keyboard_abort;
    install_keyboard();
    run_game();
    restore_keyboard();
    if (multiplayer_enabled) {
        shutdown_multiplayer();
    }
    shutdown_runtime();
    restore_text_console();
    platform_shutdown();
    return 0;
}
