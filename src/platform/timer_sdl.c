#include "platform.h"
#include "drally.h"
#include "network.h"
#include <SDL.h>

volatile unsigned tick_count = 0;
volatile unsigned char tick_timer_active[3] = { 0, 0, 0 };
volatile TickTimerHandler tick_timer_handlers[3] = { NULL, NULL, NULL };
volatile unsigned short tick_timer_step = 0;

static uint64_t g_start_ms = 0;
static uint64_t g_perf_freq = 0;
static uint64_t g_last_perf = 0;
static uint64_t g_last_retrace_perf = 0;
static double g_tick_accum = 0.0;
static double g_tick_hz = 70.0;
static void (*g_timer_callback)(void) = NULL;
static int g_timer_installed = 0;

void platform_timer_init(void)
{
    g_start_ms = SDL_GetTicks64();
    g_perf_freq = SDL_GetPerformanceFrequency();
    g_last_perf = SDL_GetPerformanceCounter();
    g_last_retrace_perf = g_last_perf;
    g_tick_accum = 0.0;
}

void platform_timer_shutdown(void)
{
    g_timer_installed = 0;
    g_timer_callback = NULL;
}

void platform_timer_update(void)
{
    uint64_t now;
    double elapsed_sec;
    double step_sec;

    if (g_perf_freq == 0) {
        platform_timer_init();
        return;
    }
    now = SDL_GetPerformanceCounter();
    if (now <= g_last_perf)
        return;
    elapsed_sec = (double)(now - g_last_perf) / (double)g_perf_freq;
    if (elapsed_sec > 0.25)
        elapsed_sec = 0.25;

    g_last_perf = now;
    step_sec = 1.0 / (g_tick_hz > 0.0 ? g_tick_hz : 70.0);
    g_tick_accum += elapsed_sec;

    while (g_tick_accum >= step_sec) {
        int slot;
        g_tick_accum -= step_sec;
        ++tick_count;
        if (g_timer_installed && g_timer_callback) {
            g_timer_callback();
        }
        for (slot = 0; slot < 3; ++slot) {
            if (tick_timer_active[slot] && tick_timer_handlers[slot]) {
                tick_timer_handlers[slot]();
            }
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

void set_timer_rate(int hz, int vsync)
{
    (void)vsync;
    if (hz <= 0)
        hz = 70;
    g_tick_hz = (double)hz;
}

void install_protected_timer(unsigned short divisor, void (*handler)(void),
                             unsigned real_mode_offset, unsigned short real_mode_segment)
{
    (void)real_mode_offset;
    (void)real_mode_segment;
    set_timer_rate(divisor ? (int)(1193182u / divisor) : 70, 0);
    g_timer_callback = handler;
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

    platform_video_present_if_dirty();
    platform_pump_events();
    while (tick_count == start && !platform_should_quit()) {
        SDL_Delay(1);
        platform_pump_events();
    }
}

void wait_vertical_retrace(void)
{
    uint64_t interval;
    uint64_t now;

    if (g_perf_freq == 0)
        platform_timer_init();

    platform_pump_events();
    platform_video_present_if_dirty();

    /* Pace to VGA 70 Hz vertical retrace without double-waiting on VSync. */
    interval = g_perf_freq / 70u;
    now = SDL_GetPerformanceCounter();
    if (now - g_last_retrace_perf >= interval * 4u) {
        g_last_retrace_perf = now;
    }
    while ((SDL_GetPerformanceCounter() - g_last_retrace_perf) < interval && !platform_should_quit()) {
        platform_pump_events();
        SDL_Delay(1);
    }
    g_last_retrace_perf += interval;
}

void wait_display_blank_intervals(int count)
{
    /* Original VGA port 0x3DA bit 0 waits for horizontal blanking intervals
     * (~31.7 us each, ~32 per ms), NOT vertical retraces. Calling
     * wait_vertical_retrace() here slept ~16.7 ms per interval and triggered
     * platform_video_present() inside receive_network_race_inputs(), stalling
     * multiplayer simulation while keeping the FPS counter pinned at 60 FPS. */
    if (count <= 0)
        return;
    SDL_Delay((Uint32)(count > 30 ? count / 30 : 1));
}

void program_pit(int rate, int vsync)
{
    set_timer_rate(rate, vsync);
}

void adjust_pit_period(void)
{
}

void wait_bios_ticks(unsigned count)
{
    unsigned start = platform_bios_ticks();
    while ((unsigned)(platform_bios_ticks() - start) < count && !platform_should_quit()) {
        platform_pump_events();
        SDL_Delay(5);
    }
}
