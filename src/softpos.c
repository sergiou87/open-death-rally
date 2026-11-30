#include <string.h>
#include "drally.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include "network.h"

#include <stdint.h>
static unsigned native_software_position(unsigned voice)
{
    struct MixerSample *sample = mixer_channel_sample[voice];
    if (!sample)
        return 0;
    if (soft_history_flags[voice] != 0) {
        uintptr_t loop_end = (uintptr_t)sample->loop_end;
        uintptr_t cur = (uintptr_t)soft_history_a[voice];
        return (unsigned)((0u - (cur - loop_end)) + loop_end);
    }
    return (unsigned)((uintptr_t)soft_history_a[voice] - (uintptr_t)sample->start);
}
unsigned get_software_mixer_position(unsigned voice)
{
    return native_software_position(voice);
}
