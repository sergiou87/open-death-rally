#include "platform.h"
#include "drally.h"
#include "network.h"
#include <SDL.h>

static uint64_t g_start_ms = 0;
static uint64_t g_last_tick_ms = 0;
static double g_tick_accum = 0.0;
static double g_tick_hz = 70.0;
static void (*g_timer_callback)(void) = NULL;
static int g_timer_installed = 0;

void platform_timer_init(void)
{
    g_start_ms = SDL_GetTicks64();
    g_last_tick_ms = g_start_ms;
    g_tick_accum = 0.0;
}

void platform_timer_shutdown(void)
{
    g_timer_installed = 0;
    g_timer_callback = NULL;
}

void platform_timer_update(void)
{
    uint64_t now = SDL_GetTicks64();
    double elapsed_ms;
    double step_ms;

    if (g_last_tick_ms == 0) {
        g_last_tick_ms = now;
        return;
    }
    elapsed_ms = (double)(now - g_last_tick_ms);
    if (elapsed_ms <= 0.0)
        return;
    if (elapsed_ms > 250.0)
        elapsed_ms = 250.0;

    g_last_tick_ms = now;
    step_ms = 1000.0 / (g_tick_hz > 0.0 ? g_tick_hz : 70.0);
    g_tick_accum += elapsed_ms;

    while (g_tick_accum >= step_ms) {
        g_tick_accum -= step_ms;
        ++tick_count;
        if (g_timer_installed && g_timer_callback) {
            g_timer_callback();
        }
    }
}

unsigned platform_bios_ticks(void)
{
    /* BIOS timer ticks at 18.2065 Hz (~54.925 ms per tick). */
    uint64_t elapsed = SDL_GetTicks64() - g_start_ms;
    return (unsigned)((elapsed * 182065ULL) / 10000000ULL);
}

void platform_delay_ms(unsigned ms)
{
    uint64_t end = SDL_GetTicks64() + (uint64_t)ms;
    while (SDL_GetTicks64() < end) {
        platform_pump_events();
        SDL_Delay(1);
    }
}

/* --- Game-facing timer & retrace functions --- */

void set_timer_rate(unsigned hz)
{
    if (hz == 0)
        hz = 70;
    g_tick_hz = (double)hz;
}

void install_protected_timer(unsigned hz, void (*callback)(void))
{
    set_timer_rate(hz);
    g_timer_callback = callback;
    g_timer_installed = 1;
}

void shutdown_tick_timer(void)
{
    g_timer_installed = 0;
    g_timer_callback = NULL;
}

void wait_for_tick(void)
{
    unsigned start = tick_count;

    platform_video_present();
    while (tick_count == start) {
        platform_pump_events();
        SDL_Delay(1);
    }
}

void wait_vertical_retrace(void)
{
    platform_pump_events();
    platform_video_present();
    SDL_Delay(14);
}

void wait_display_blank_intervals(int count)
{
    int i;
    for (i = 0; i < count; ++i) {
        wait_vertical_retrace();
    }
}
