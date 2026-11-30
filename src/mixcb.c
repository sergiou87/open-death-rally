#include "soundcfg.h"

void set_mixer_callback_a(void (*callback)(void))
{
    mixer_callback_a = callback;
}

void set_mixer_callback_b(void (*callback)(void))
{
    mixer_callback_b = callback;
}

void sound_noop_callback(void)
{
}
