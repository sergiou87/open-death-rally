#include "drally.h"
#include "network.h"
#include "platform/platform.h"

unsigned get_tick_timer_step(void)
{
    return tick_timer_step;
}

void set_tick_timer_step(unsigned short step)
{
    tick_timer_step = step;
}

unsigned timer_get_ticks(void)
{
    platform_pump_events();
    return tick_count;
}
