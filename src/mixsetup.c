#include "dma.h"
#include "drally.h"
#include "network.h"
#include "soundcfg.h"
#include <string.h>

void release_software_mixer_tables(void)
{
    heap_free(soft_volume_table);
    heap_free(soft_round_table);
}

void initialize_software_mixer(unsigned frames, unsigned char first,
                               unsigned char second, unsigned char third,
                               unsigned char low, unsigned char high)
{
    unsigned char *cursor;
    int i, level, weight;

    reset_software_mixer();
    soft_frame_bytes = frames * 4;
    soft_volume_table = heap_allocate(0x23e00, 1);
    memset(soft_volume_table, 0, 0x23e00);
    soft_clip_table = (unsigned char *)soft_volume_table + 0x20000;
    soft_work_a = (unsigned char *)soft_volume_table + 0x22000;
    soft_work_b = (unsigned char *)soft_volume_table + 0x22f00;
    soft_flag_a = first;
    soft_flag_b = second;
    soft_flag_c = third;
    cursor = soft_clip_table;
    while (cursor != soft_clip_table + 0xf81)
        *cursor++ = low;
    if (low == 0 && high == 255) {
        for (i = 1; i != 254; ++i)
            *cursor++ = i;
    } else {
        for (i = 1; i != 254; ++i)
            *cursor++ = low + ((int)high - low) * i / 255;
    }
    while (cursor != soft_clip_table + 0x2000)
        *cursor++ = high;
    soft_round_table = heap_allocate(0x3fe0, 1);
    for (level = -255; level <= 255; ++level)
        for (weight = 0; weight < 32; ++weight)
            soft_round_table[(level + 255) * 32 + weight] =
                ((level * 65536 * weight / 32 + 0x8000) >> 16);
    soft_clip_table += 0x1000;
    build_software_mixer_tables();
    soft_rate_step = 0x56220000 / sound_rate;
}
