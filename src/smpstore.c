#include <string.h>

#include "soundcfg.h"

static unsigned get_sample_bank_size_local(void)
{
    switch (sound_device) {
    case SOUND_DEVICE_PC_SPEAKER:
    case SOUND_DEVICE_LPT_DAC:
    case SOUND_DEVICE_SB_MONO:
    case SOUND_DEVICE_SB_PRO:
    case SOUND_DEVICE_SB16:
    case SOUND_DEVICE_SB_COMPAT_MONO:
    case SOUND_DEVICE_SB_COMPAT_PRO:
    case SOUND_DEVICE_GUS_SOFTWARE:
        return 0;
    case SOUND_DEVICE_GUS:
        return 0x40000;
    default:
        return 0;
    }
}

static unsigned copy_sample_padding_local(void *unused, unsigned unused_size,
                                          unsigned char flags)
{
    int width = (flags & 4) ? 2 : 1;
    unsigned char *source;
    unsigned p2_0;
    unsigned p3_0;
    unsigned p3_1;
    struct MixerSample **table;

    if ((flags & 3) == 0) {
        source = mixer_samples[sample_decode_slot]->end;
    } else if ((flags & 3) == 1) {
        source = mixer_samples[sample_decode_slot]->loop_start;

    } else {
        table = mixer_samples;
        source = table[sample_decode_slot]->loop_end - width;

        
    }
    memcpy(sample_storage_cursor, source, width);
    return width;
}

unsigned append_sample_storage(const unsigned char *start, const unsigned char *end,
                               const unsigned char *loop_start, const unsigned char *loop_end,
                               unsigned char flags)
{
    int bank_size = get_sample_bank_size_local();
    int length = end - start + 1;
    int position, next_bank;
    struct MixerSample *ms_ptr;
    unsigned eax_hold;

    if (bank_size) {
        position = sample_storage_cursor - sample_storage_base;
        next_bank = (position + bank_size) & ~(bank_size - 1);
        if (next_bank < position + length)
            sample_storage_cursor = sample_storage_base + next_bank + 2;
        if (length > bank_size) {
            end = start + bank_size - 4;
            if (loop_start > end) {
                loop_start = start;
                flags &= ~3;
            }
            if (loop_end > end)
                loop_end = end;
            if (loop_end - loop_start <= (bank_size >> 6)) {
                if (loop_end - loop_start <= (bank_size >> 6)) {

                } else {

                }

                flags &= ~3;
            }
        }
    }

    memcpy(sample_storage_cursor, start, length);
    mixer_samples[sample_decode_slot]->start = sample_storage_cursor;
    mixer_samples[sample_decode_slot]->end = sample_storage_cursor + (end - start);
    mixer_samples[sample_decode_slot]->loop_start = sample_storage_cursor + (loop_start - start);
    ms_ptr = mixer_samples[sample_decode_slot];
    ms_ptr->loop_end = sample_storage_cursor + (loop_end - start);
    mixer_samples[sample_decode_slot]->flags = flags;
    sample_storage_cursor += end - start + 1;
    sample_storage_cursor += copy_sample_padding_local(NULL, 0, flags);
    sample_storage_cursor = (unsigned char *)(((uintptr_t)sample_storage_cursor + 3u) & ~(uintptr_t)3u);
    return sample_decode_slot++;
}
