#include "soundcfg.h"

#ifndef MIXER_DATA
#define MIXER_DATA 0
#endif

#if MIXER_DATA == 0
unsigned short mixer_sample_ids[32] = {
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff,
    0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff, 0xffff
};
int mixer_channel_mode[32] = {0};
int mixer_channel_pitch[32] = {0};
int mixer_channel_volume[32] = {0};
int mixer_channel_pan[32] = {0};
unsigned char mixer_channel_flags[32] = {0};
struct MixerSample *mixer_channel_sample[32] = {0};
int mixer_channel_gain[32] = {
    65536, 65536, 65536, 65536, 65536, 65536, 65536, 65536,
    65536, 65536, 65536, 65536, 65536, 65536, 65536, 65536,
    65536, 65536, 65536, 65536, 65536, 65536, 65536, 65536,
    65536, 65536, 65536, 65536, 65536, 65536, 65536, 65536
};
void (*mixer_callback_a)(void) = sound_noop_callback;
void (*mixer_callback_b)(void) = sound_noop_callback;
struct MixerSample **mixer_samples = 0;
unsigned mixer_channel_count = 0;
unsigned short mixer_tick_period = 0;
struct MixerBackups mixer_backups;
#elif MIXER_DATA == 1
#pragma pack(push, 1)
struct SoundConfiguration {
    unsigned char device;
    unsigned short port;
    unsigned char irq, dma, level;
};
#pragma pack(pop)
struct SoundConfiguration sound_configuration = {0, 0, 0, 0, 100};
#elif MIXER_DATA == 2
int soft_gain = 0;
unsigned short sound_rate = 22050;
unsigned char sound_initialized_flag = 0;
#elif MIXER_DATA == 3
unsigned char empty_xm_sample[4] = {0, 0, 0, 0};
#endif
