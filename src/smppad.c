#include <string.h>

#include "soundcfg.h"

unsigned copy_sample_padding(void *unused, unsigned unused_size, unsigned char flags)
{
    int width = (flags & 4) ? 2 : 1;
    unsigned char *source;
    struct MixerSample **table;

    if ((flags & 3) == 0) {
        table = mixer_samples;
        source = table[sample_decode_slot]->end;
    } else if ((flags & 3) == 1) {
        table = mixer_samples;
        source = table[sample_decode_slot]->loop_start;
    } else {
        source = mixer_samples[sample_decode_slot]->loop_end - width;
    }
    memcpy(sample_storage_cursor, source, width);
    return width;
}
