#include "soundcfg.h"

#if OPERATION == 2
void set_mixer_callback_a(void (*callback)(void))
{
    mixer_callback_a = callback;
}
#elif OPERATION == 3
void set_mixer_callback_b(void (*callback)(void))
{
    mixer_callback_b = callback;
}
#elif OPERATION == 4
void sound_noop_callback(void)
{
}
#endif
