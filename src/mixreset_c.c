/*
 * Portable C implementation of mixer reset and table builders (src/mixreset.s).
 */
#include <stddef.h>
#include <stdint.h>

struct MixerSample;

extern unsigned short mixer_sample_ids[32];
extern int mixer_channel_mode[32];
extern int mixer_channel_pitch[32];
extern int mixer_channel_volume[32];
extern unsigned char mixer_channel_flags[32];
extern struct MixerSample *mixer_channel_sample[32];

extern unsigned char *soft_history_a[32];
extern unsigned soft_history_b[32];
extern unsigned char soft_history_flags[32];
extern unsigned soft_tick_accumulator;

extern int *soft_volume_table;
extern int soft_gain;

void reset_mixer_channels(void)
{
    int i;

    for (i = 0; i < 32; ++i) {
        mixer_sample_ids[i] = 0xffff;
        mixer_channel_mode[i] = 0;
        mixer_channel_pitch[i] = 0;
        mixer_channel_volume[i] = 0;
        mixer_channel_flags[i] = 1;
        mixer_channel_sample[i] = NULL;
    }
}

void reset_software_mixer(void)
{
    int i;

    for (i = 0; i < 32; ++i) {
        soft_history_a[i] = NULL;
        soft_history_b[i] = 0;
        soft_history_flags[i] = 0;
    }
    soft_tick_accumulator = 0;
}

void build_software_mixer_tables(void)
{
    int32_t *out = (int32_t *)soft_volume_table;
    int32_t level;

    for (level = 0x20000; level <= 0x1000000; level += 0x20000) {
        int32_t scaled = (int32_t)((uint64_t)((int64_t)level * (int64_t)soft_gain) >> 16);
        int32_t sample;

        for (sample = -0x10000; sample < 0x10000; sample += 0x200) {
            *out++ = (int32_t)((uint64_t)((int64_t)scaled * (int64_t)sample) >> 16);
        }
    }
}
