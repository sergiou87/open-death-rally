#include "music.h"
#include "soundcfg.h"
#include "drally.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "sbprobe.h"


int tracker_note_to_period(unsigned char note, signed char fine)
{
    int index, second;
    int first;
    int octave;
    int shifted;
    signed char fraction;

    if (!music_linear_slides) {
        index = note % 12 * 8 + fine / 8;
        first = tracker_amiga_periods[index + 8] << 5;
        octave = note / 12;
        second = tracker_amiga_periods[index + 9] << 5;
        second >>= octave;
        shifted = first >> octave;
        fraction = fine & 7;
        return (shifted * (8 - fraction) + second * fraction) / 8;
    }
    return 7680 - note * 64 - fine / 2;
}


#ifdef __WATCOMC__
unsigned reciprocal_tracker_rate(unsigned period);
#pragma aux reciprocal_tracker_rate = \
    "xor eax,eax" \
    "or ebx,ebx" \
    "jz rate_done" \
    "xor edx,edx" \
    "mov eax,ebx" \
    "shr eax,1" \
    "add eax,2820000h" \
    "idiv ebx" \
    "rate_done:" \
    parm [ebx] value [eax] modify [edx];
#else
#include <stdint.h>

static unsigned reciprocal_tracker_rate(unsigned period)
{
    if (period == 0)
        return 0;
    return (unsigned)(int32_t)((int64_t)(uint32_t)((period >> 1) + 0x2820000u) / (int32_t)period);
}
#endif
unsigned tracker_period_to_rate(unsigned period)
{
    unsigned value;
    if (!music_linear_slides)
        return reciprocal_tracker_rate(period);
    if (period > 7680)
        period = 7680;
    period = 7680 - period;
    value = tracker_period_table[period % 768];
    value = value * 7 * 256 * 65;
    value /= 1305;
    return value >> (10 - period / 768);
}

unsigned char quantize_music_pan(unsigned position)
{
    if (!music_linear_slides)
        return position;
    position += 32;
    return position & 0xc0;
}
