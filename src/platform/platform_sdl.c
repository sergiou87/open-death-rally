#include "platform.h"
#include "vga.h"
#include <SDL.h>
#include <stdlib.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
#ifdef __vita__
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>
unsigned int _newlib_heap_size_user = 128 * 1024 * 1024;
#endif

static int g_platform_initialized = 0;
static int g_should_quit = 0;
#ifdef __SWITCH__
static int g_switch_socket_initialized = 0;
#endif
#ifdef __vita__
static int g_vita_net_initialized = 0;
static char g_vita_net_memory[128 * 1024];
#endif

static unsigned int g_rng_state = 1;

void platform_srand(unsigned int seed)
{
    g_rng_state = seed;
}

int platform_rand(void)
{
    g_rng_state = g_rng_state * 1103515245u + 12345u;
    return (int)((g_rng_state >> 16) & 0x7fffu);
}

int platform_init(void)
{
    if (g_platform_initialized)
        return 0;

#ifdef __SWITCH__
    if (!g_switch_socket_initialized && R_SUCCEEDED(socketInitializeDefault())) {
        g_switch_socket_initialized = 1;
    }
#endif
#ifdef __vita__
    if (!g_vita_net_initialized) {
        if (sceSysmoduleLoadModule(SCE_SYSMODULE_NET) >= 0) {
            SceNetInitParam initparam;
            initparam.memory = g_vita_net_memory;
            initparam.size = (int)sizeof(g_vita_net_memory);
            initparam.flags = 0;
            if (sceNetInit(&initparam) >= 0) {
                sceNetCtlInit();
                g_vita_net_initialized = 1;
            } else {
                sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
            }
        }
    }
#endif

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
#ifdef __SWITCH__
        if (g_switch_socket_initialized) {
            socketExit();
            g_switch_socket_initialized = 0;
        }
#endif
#ifdef __vita__
        if (g_vita_net_initialized) {
            sceNetCtlTerm();
            sceNetTerm();
            sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
            g_vita_net_initialized = 0;
        }
#endif
        return -1;
    }

    platform_timer_init();
    if (platform_video_init() != 0) {
        SDL_Quit();
#ifdef __SWITCH__
        if (g_switch_socket_initialized) {
            socketExit();
            g_switch_socket_initialized = 0;
        }
#endif
#ifdef __vita__
        if (g_vita_net_initialized) {
            sceNetCtlTerm();
            sceNetTerm();
            sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
            g_vita_net_initialized = 0;
        }
#endif
        return -1;
    }
    platform_input_init();
    platform_audio_init();

    g_platform_initialized = 1;
    g_should_quit = 0;
    return 0;
}

void platform_shutdown(void)
{
    if (!g_platform_initialized)
        return;

    platform_audio_shutdown();
    platform_input_shutdown();
    platform_video_shutdown();
    platform_timer_shutdown();
    SDL_Quit();
#ifdef __SWITCH__
    if (g_switch_socket_initialized) {
        socketExit();
        g_switch_socket_initialized = 0;
    }
#endif
#ifdef __vita__
    if (g_vita_net_initialized) {
        sceNetCtlTerm();
        sceNetTerm();
        sceSysmoduleUnloadModule(SCE_SYSMODULE_NET);
        g_vita_net_initialized = 0;
    }
#endif
    g_platform_initialized = 0;
}

void platform_pump_events(void)
{
    SDL_Event ev;

    platform_input_begin_pump();

    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            g_should_quit = 1;
            platform_shutdown();
            exit(0);
        }
        if (ev.type == SDL_WINDOWEVENT) {
            if (ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
                ev.window.event == SDL_WINDOWEVENT_RESIZED) {
                platform_video_update_viewport();
                platform_video_present();
            } else if (ev.window.event == SDL_WINDOWEVENT_EXPOSED) {
                platform_video_present();
            }
        }
        platform_input_handle_event(&ev);
    }

    platform_input_end_pump();
    platform_timer_update();
}

int platform_should_quit(void)
{
    return g_should_quit;
}

int platform_inp(unsigned port)
{
    if (port == VGA_DAC_DATA || port == VGA_DAC_READ_INDEX || port == VGA_DAC_WRITE_INDEX)
        return platform_video_dac_inp(port);
    if (port == 0x201)
        return platform_read_gameport_buttons();
    if (port == 0x3da)
        return 0x08;
    return 0;
}

void platform_outp(unsigned port, int value)
{
    if (port == VGA_DAC_DATA || port == VGA_DAC_READ_INDEX || port == VGA_DAC_WRITE_INDEX) {
        platform_video_dac_outp(port, value);
        return;
    }
}
