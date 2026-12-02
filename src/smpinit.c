#include <string.h>
#include "drally.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include "network.h"

static unsigned align_sample_storage(unsigned bytes)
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
        return bytes;
    case SOUND_DEVICE_GUS:
        bytes += get_sample_bank_size();
        --bytes;
        bytes &= ~(get_sample_bank_size() - 1);
        bytes += get_sample_bank_size();
        return bytes;
    default:
        return bytes;
    }
}
void initialize_sample_storage(unsigned bytes, int slots, unsigned char keep_metadata)
{
    int index;
    bytes = align_sample_storage(bytes);
    sample_storage_base = heap_allocate(bytes + slots * 6 + 2, 1);
    memset(sample_storage_base, 0, 2);
    sample_storage_cursor = sample_storage_base + 2;
    sample_decode_slot = 0;
    if (!keep_metadata) {
        int table_bytes = slots * (int)sizeof(struct MixerSample *);
        sample_storage_aux = heap_allocate(slots * ((int)sizeof(struct MixerSample *) + (int)sizeof(struct MixerSample))
                                           + 2 * (table_bytes + (int)sizeof(unsigned)), 1);
        sample_storage_values = (unsigned *)sample_storage_aux + (slots + 1);
        mixer_samples = (struct MixerSample **)((unsigned *)sample_storage_values + (slots + 1));
        for (index = 0; index < slots; ++index) {
            mixer_samples[index] = (struct MixerSample *)((unsigned char *)(mixer_samples + slots)
                             + index * (int)sizeof(struct MixerSample));
            mixer_samples[index]->start = sample_storage_base;
            mixer_samples[index]->end = sample_storage_base;
            mixer_samples[index]->loop_start = sample_storage_base;
            mixer_samples[index]->loop_end = sample_storage_base;
            mixer_samples[index]->flags = 0;
        }
    }
}
