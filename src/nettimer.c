#include "network.h"

void enable_network_timer(TickTimerHandler handler)
{
    tick_timer_active[0] = 0;
    tick_timer_handlers[0] = handler;
    tick_timer_active[0] = 1;
}

void disable_network_timer(void)
{
    tick_timer_active[0] = 0;
    tick_timer_handlers[0] = 0;
}

void enable_timer_1(TickTimerHandler handler)
{
    tick_timer_active[1] = 0;
    tick_timer_handlers[1] = handler;
    tick_timer_active[1] = 1;
}

void disable_timer_1(void)
{
    tick_timer_active[1] = 0;
    tick_timer_handlers[1] = 0;
}

void enable_timer_2(TickTimerHandler handler)
{
    tick_timer_active[2] = 0;
    tick_timer_handlers[2] = handler;
    tick_timer_active[2] = 1;
}

void disable_timer_2(void)
{
    tick_timer_active[2] = 0;
    tick_timer_handlers[2] = 0;
}
