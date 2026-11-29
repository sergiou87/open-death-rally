#include <string.h>
#include "drally.h"
#include "dpmi.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include "dma.h"
#include "network.h"

#ifdef __WATCOMC__
unsigned native_software_position(unsigned voice);
#pragma aux native_software_position = \
    "mov ebx,dword ptr mixer_channel_sample[eax*4]" \
    "or ebx,ebx" \
    "jnz position_live" \
    "xor eax,eax" \
    "jmp position_done" \
    "position_live:" \
    "cmp byte ptr soft_history_flags[eax],0" \
    "jz position_forward" \
    "mov eax,dword ptr soft_history_a[eax*4]" \
    "sub eax,[ebx+12]" \
    "neg eax" \
    "add eax,[ebx+12]" \
    "jmp position_done" \
    "position_forward:" \
    "mov eax,dword ptr soft_history_a[eax*4]" \
    "sub eax,[ebx]" \
    "position_done:" \
    parm [eax] value [eax] modify [ebx];
#else
#include <stdint.h>
static unsigned native_software_position(unsigned voice)
{
    struct MixerSample *sample = mixer_channel_sample[voice];
    if (!sample)
        return 0;
    if (soft_history_flags[voice] != 0) {
        uint32_t loop_end = (uint32_t)(uintptr_t)sample->loop_end;
        uint32_t cur = (uint32_t)soft_history_a[voice];
        return (unsigned)(uint32_t)((0u - (cur - loop_end)) + loop_end);
    }
    return (unsigned)((uint32_t)soft_history_a[voice] - (uint32_t)(uintptr_t)sample->start);
}
#endif
unsigned get_software_mixer_position(unsigned voice)
{
    return native_software_position(voice);
}
