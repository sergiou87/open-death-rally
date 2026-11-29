#include "drally.h"
#include "network.h"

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
    return tick_count;
}
