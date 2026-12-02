#include "platform.h"
#include "drally.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include <string.h>
#include "network.h"

extern unsigned char soft_mixer_16bit;

unsigned get_sample_bank_size(void);

unsigned align_sample_bank_address(unsigned addr)
{
    switch (sound_device) {
    case SOUND_DEVICE_GUS:
    {
        unsigned size;
        switch (sound_device) {
        case SOUND_DEVICE_PC_SPEAKER:
        case SOUND_DEVICE_LPT_DAC:
        case SOUND_DEVICE_SB_MONO:
        case SOUND_DEVICE_SB_PRO:
        case SOUND_DEVICE_SB16:
        case SOUND_DEVICE_SB_COMPAT_MONO:
        case SOUND_DEVICE_SB_COMPAT_PRO:
        case SOUND_DEVICE_GUS_SOFTWARE:
            size = 0; break;
        case SOUND_DEVICE_GUS:
            size = 0x40000; break;
        default:
            size = 0; break;
        }
        return ((addr + size - 1) & ~(get_sample_bank_size() - 1)) + get_sample_bank_size();
    }
    case SOUND_DEVICE_PC_SPEAKER:
    case SOUND_DEVICE_LPT_DAC:
    case SOUND_DEVICE_SB_MONO:
    case SOUND_DEVICE_SB_PRO:
    case SOUND_DEVICE_SB16:
    case SOUND_DEVICE_SB_COMPAT_MONO:
    case SOUND_DEVICE_SB_COMPAT_PRO:
    case SOUND_DEVICE_GUS_SOFTWARE:
        return addr;
    default:
        return addr;
    }
}

int is_sound_device_ready(void)
{
    switch (sound_device) {
    case SOUND_DEVICE_GUS:
        return 1;
    case SOUND_DEVICE_PC_SPEAKER:
    case SOUND_DEVICE_LPT_DAC:
    case SOUND_DEVICE_SB_MONO:
    case SOUND_DEVICE_SB_PRO:
    case SOUND_DEVICE_SB16:
    case SOUND_DEVICE_SB_COMPAT_MONO:
    case SOUND_DEVICE_SB_COMPAT_PRO:
    case SOUND_DEVICE_GUS_SOFTWARE:
        return soft_mixer_16bit != 0;
    default:
        return 0;
    }
}


void upload_sample_storage(void)
{
    int memory, index, size;

    switch (sound_device) {
    case SOUND_DEVICE_PC_SPEAKER:
    case SOUND_DEVICE_LPT_DAC:
    case SOUND_DEVICE_SB_MONO:
    case SOUND_DEVICE_SB_PRO:
    case SOUND_DEVICE_SB16:
    case SOUND_DEVICE_SB_COMPAT_MONO:
    case SOUND_DEVICE_SB_COMPAT_PRO:
    case SOUND_DEVICE_GUS_SOFTWARE:
        break;
    case SOUND_DEVICE_GUS:
        configure_gus_voices(32);
        memory = probe_gus_memory();
        size = memory << 10;
        gus_sample_rate_shift = 0;
        if (size < mixer_samples[music_sample_count + effects_sample_count - 1]->end
                     - mixer_samples[0]->start + 7) {
            rebuild_sample_storage(1, 0, 0, music_sample_count);
            while (size < mixer_samples[music_sample_count + effects_sample_count - 1]->end
                            - mixer_samples[0]->start + 7) {
                rebuild_sample_storage(0, 1, 0, music_sample_count);
                ++gus_sample_rate_shift;
            }
        }
        for (index = 0; index < sample_decode_slot; ++index)
            if (!(mixer_samples[index]->flags & 4))
                xor_sample_bytes(mixer_samples[index]->start,
                                 mixer_samples[index]->end - mixer_samples[index]->start + 2,
                                 0x80);
        for (index = 0; index < sample_decode_slot; ++index) {
            mixer_samples[index]->start -= (uintptr_t)sample_storage_base;
            mixer_samples[index]->end -= (uintptr_t)sample_storage_base;
            mixer_samples[index]->loop_start -= (uintptr_t)sample_storage_base;
            mixer_samples[index]->loop_end -= (uintptr_t)sample_storage_base;
            if (mixer_samples[index]->flags & 4) {
                mixer_samples[index]->start = (unsigned char *)(uintptr_t)
                    encode_word_sample_address((unsigned)(uintptr_t)mixer_samples[index]->start);
                mixer_samples[index]->end = (unsigned char *)(uintptr_t)
                    encode_word_sample_address((unsigned)(uintptr_t)mixer_samples[index]->end);
                mixer_samples[index]->loop_start = (unsigned char *)(uintptr_t)
                    encode_word_sample_address((unsigned)(uintptr_t)mixer_samples[index]->loop_start);
                mixer_samples[index]->loop_end = (unsigned char *)(uintptr_t)
                    encode_word_sample_address((unsigned)(uintptr_t)mixer_samples[index]->loop_end);
            }
        }
        gus_upload_dram(0, sample_storage_base, sample_storage_cursor - sample_storage_base);
        heap_free(sample_storage_base);
        sample_storage_base = 0;
        break;
    }
}

unsigned get_sample_bank_size(void)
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

void activate_mixer_device(void)
{
    check_sound_debug_environment();
    if (!mixer_initialized) {
        switch (sound_device) {
        case SOUND_DEVICE_GUS:
            configure_gus_voices(32);
            configure_gus_voices((unsigned char)(mixer_channel_count + 1));
            start_sound_backend_20(0);
            break;
        case SOUND_DEVICE_SB_MONO:
        case SOUND_DEVICE_SB_PRO:
        case SOUND_DEVICE_SB16:
        case SOUND_DEVICE_SB_COMPAT_MONO:
        case SOUND_DEVICE_SB_COMPAT_PRO:
            initialize_sound_backend_sb();
            start_sound_backend_sb();
            break;
        case SOUND_DEVICE_PC_SPEAKER:
            initialize_sound_backend_01();
            start_sound_backend_01();
            break;
        case SOUND_DEVICE_LPT_DAC:
            initialize_sound_backend_02();
            start_sound_backend_02();
            break;
        case SOUND_DEVICE_GUS_SOFTWARE:
            start_sound_backend_21();
            break;
        }
        mixer_initialized = 1;
        mixer_paused = 0;
    }
}

void pause_mixer(void)
{
    int channel;
    platform_audio_lock();
    if (mixer_initialized && !mixer_paused) {
        for (channel = 0; channel < 32; ++channel) {
            mixer_backups.channel_pitch[channel] = mixer_channel_pitch[channel];
            mixer_backups.channel_volume[channel] = mixer_channel_volume[channel];
            mixer_channel_pitch[channel] = 0;
            mixer_channel_volume[channel] = 0;
        }
    }
    mixer_paused = 1;
    platform_audio_unlock();
}

void resume_mixer(void)
{
    int channel;
    platform_audio_lock();
    if (mixer_initialized && mixer_paused) {
        for (channel = 0; channel < 32; ++channel) {
            mixer_channel_pitch[channel] = mixer_backups.channel_pitch[channel];
            mixer_channel_volume[channel] = mixer_backups.channel_volume[channel];
        }
    }
    mixer_paused = 0;
    platform_audio_unlock();
}

void stop_mixer_playback(void)
{
    if (mixer_initialized) {
        switch (sound_device) {
        case SOUND_DEVICE_GUS:
            stop_sound_backend_20();
            break;
        case SOUND_DEVICE_SB_MONO:
        case SOUND_DEVICE_SB_PRO:
        case SOUND_DEVICE_SB16:
        case SOUND_DEVICE_SB_COMPAT_MONO:
        case SOUND_DEVICE_SB_COMPAT_PRO:
            stop_sound_backend_sb();
            break;
        case SOUND_DEVICE_PC_SPEAKER:
            stop_sound_backend_01();
            break;
        case SOUND_DEVICE_LPT_DAC:
            stop_sound_backend_02();
            break;
        case SOUND_DEVICE_GUS_SOFTWARE:
            stop_sound_backend_21();
            break;
        }
        mixer_initialized = 0;
    }
}

void start_sound_service(void)
{
    if (!sound_service_active) {
        activate_sound_service();
        sound_service_active = 1;
    }
}

void stop_sound_service(void)
{
    if (sound_service_active) {
        deactivate_sound_service();
        sound_service_active = 0;
    }
}

unsigned get_mixer_channel_position(unsigned char voice)
{
    if (mixer_initialized) {
        switch (sound_device) {
        case SOUND_DEVICE_GUS:
            return gus_get_relative_position(voice);
        case SOUND_DEVICE_PC_SPEAKER:
        case SOUND_DEVICE_LPT_DAC:
        case SOUND_DEVICE_SB_MONO:
        case SOUND_DEVICE_SB_PRO:
        case SOUND_DEVICE_SB16:
        case SOUND_DEVICE_SB_COMPAT_MONO:
        case SOUND_DEVICE_SB_COMPAT_PRO:
        case SOUND_DEVICE_GUS_SOFTWARE:
            return get_software_mixer_position(voice);
        default:
            return 0;
        }
    }
    return 0;
}

unsigned short get_mixer_output_rate(void)
{
    if (mixer_initialized) {
        switch (sound_device) {
        case SOUND_DEVICE_GUS:
            return gus_output_rate;
        case SOUND_DEVICE_PC_SPEAKER:
        case SOUND_DEVICE_LPT_DAC:
        case SOUND_DEVICE_SB_MONO:
        case SOUND_DEVICE_SB_PRO:
        case SOUND_DEVICE_SB16:
        case SOUND_DEVICE_SB_COMPAT_MONO:
        case SOUND_DEVICE_SB_COMPAT_PRO:
        case SOUND_DEVICE_GUS_SOFTWARE:
            return sound_rate;
        default:
            return 0;
        }
    }
    return 0;
}
