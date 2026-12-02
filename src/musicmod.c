#include <string.h>
#include "platform.h"
#include "drally.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include "network.h"


void finish_sample_storage(void)
{
    heap_resize(sample_storage_base, sample_storage_cursor - sample_storage_base);
}

void release_sample_storage(unsigned char keep_auxiliary)
{
    if (sample_storage_base) {
        heap_free(sample_storage_base);
        sample_storage_base = 0;
    }
    if (!keep_auxiliary)
        heap_free(sample_storage_aux);
}

void rebuild_sample_storage(int convert_words, int halve, int first, int last)
{
    unsigned char *copy;
    int used;
    unsigned char flags;
    int delta;
    int index;
    int width;
    unsigned char *source, *destination;
    int count;
    unsigned char *start, *end, *loop_start, *loop_end;

    used = sample_storage_cursor - sample_storage_base;
    copy = heap_allocate(used, 1);
    delta = copy - sample_storage_base;
    memcpy(copy, sample_storage_base, used);
    count = sample_decode_slot;
    release_sample_storage(1);
    initialize_sample_storage(used, count, 1);
    for (index = 0; index < count; ++index) {
        start = mixer_samples[index]->start + delta;
        end = mixer_samples[index]->end + delta;
        loop_start = mixer_samples[index]->loop_start + delta;
        loop_end = mixer_samples[index]->loop_end + delta;
        flags = mixer_samples[index]->flags;
        if (index >= first && index < last) {
            if (convert_words && (flags & 4)) {
                for (source = start, destination = start; source <= end; source += 2, ++destination)
                    *destination = source[1] ^ 0x80;
                end = start + (end - start) / 2;
                loop_start = start + (loop_start - start) / 2;
                loop_end = start + (loop_end - start) / 2;
                flags &= ~4;
            }
            if (halve) {
                destination = source = start;
                width = (flags & 4) ? 2 : 1;
                for (; source <= end; source += width * 2, destination += width)
                    memcpy(destination, source, width);
                end = start + (end - start) / 2;
                loop_start = start + (loop_start - start) / 2;
                loop_end = start + (loop_end - start) / 2;
            }
        }
        append_sample_storage(start, end, loop_start, loop_end, flags);
    }
    heap_free(copy);
    heap_resize(sample_storage_base, sample_storage_cursor - sample_storage_base);
}


void load_music_module(unsigned first, const char *entry, unsigned third,
                       const char *samples, unsigned extra)
{
    unsigned first_size = 0, first_count = 0, second_size = 0, second_count = 0;
    int word_samples;

    if (!first)
        entry = 0;
    if (!third)
        samples = 0;
    if (!entry)
        first = 0;
    if (!samples)
        third = 0;
    if (!entry && !samples)
        return;
    if (samples && (int)extra < 1)
        extra = 1;
    if (!samples)
        extra = 0;
    music_format = first;
    switch (first) {
    case MUSIC_FORMAT_S3M:
        music_module_storage = load_s3m_header(1, entry, &first_size, &first_count);
        break;
    case MUSIC_FORMAT_XM:
        music_module_storage = load_xm_header(1, entry, &first_size, &first_count);
        break;
    default:
        music_format = MUSIC_FORMAT_NONE;
        break;
    }
    sample_music_format = third;
    switch (third) {
    case MUSIC_FORMAT_S3M:
        sound_sample_context = load_s3m_header(0, samples, &second_size, &second_count);
        break;
    case MUSIC_FORMAT_XM:
        sound_sample_context = load_xm_header(0, samples, &second_size, &second_count);
        break;
    default:
        sample_music_format = MUSIC_FORMAT_NONE;
        break;
    }
    initialize_sample_storage(first_size + second_size, first_count + second_count, 0);
    mixer_channel_offset = (unsigned char)-1;
    switch (music_format) {
    case MUSIC_FORMAT_S3M:
        mixer_channel_offset = (unsigned char)(
            load_s3m_instruments(1, music_module_storage, first_size) - 1);
        break;
    case MUSIC_FORMAT_XM:
        mixer_channel_offset = (unsigned char)(
            load_xm_instruments(1, music_module_storage, first_size) - 1);
        break;
    }
    music_sample_count = mixer_sample_id_base = sample_decode_slot;
    sample_state_channels = extra;
    switch (sample_music_format) {
    case MUSIC_FORMAT_S3M:
        load_s3m_instruments(0, sound_sample_context, second_size);
        break;
    case MUSIC_FORMAT_XM:
        load_xm_instruments(0, sound_sample_context, second_size);
        break;
    }
    mixer_channel_count = (int)(signed char)mixer_channel_offset + sample_state_channels;
    heap_resize(sample_storage_base, sample_storage_cursor - sample_storage_base);
    effects_sample_count = sample_decode_slot - music_sample_count;
    if (sound_sample_context)
        heap_free(sound_sample_context);
    switch (sound_device) {
    case SOUND_DEVICE_GUS:
        word_samples = 1;
        break;
    case SOUND_DEVICE_PC_SPEAKER:
    case SOUND_DEVICE_LPT_DAC:
    case SOUND_DEVICE_SB_MONO:
    case SOUND_DEVICE_SB_PRO:
    case SOUND_DEVICE_SB16:
    case SOUND_DEVICE_SB_COMPAT_MONO:
    case SOUND_DEVICE_SB_COMPAT_PRO:
    case SOUND_DEVICE_GUS_SOFTWARE:
        word_samples = soft_mixer_16bit != 0;
        break;
    default:
        word_samples = 0;
        break;
    }
    if (!word_samples)
        rebuild_sample_storage(1, 0, 0, music_sample_count + effects_sample_count);
    upload_sample_storage();
    sound_output_ready = 1;
}


void release_mixer_device(void)
{
    platform_audio_lock();
    if (sound_output_ready) {
        stop_mixer_playback();
        if (music_module_storage) {
            switch (music_format) {
            case MUSIC_FORMAT_S3M:
                release_s3m_music();
                break;
            case MUSIC_FORMAT_XM:
                release_xm_music();
                break;
            }
            heap_free(music_module_storage);
            music_module_storage = 0;
        }
        if (sound_sample_context)
            sound_sample_context = 0;
        { unsigned char keep_auxiliary = 0;
    if (sample_storage_base) {
        heap_free(sample_storage_base);
        sample_storage_base = 0;
    }
    if (!keep_auxiliary)
        heap_free(sample_storage_aux);
    }
        sound_output_ready = 0;
    }
    platform_audio_unlock();
}

void start_mixer_playback(void)
{
    int channel;
    if (sound_output_ready) {
        if (music_module_storage) {
            switch (music_format) {
            case MUSIC_FORMAT_S3M:
                start_s3m_music();
                break;
            case MUSIC_FORMAT_XM:
                start_xm_music();
                break;
            }
        } else {
            reset_mixer_channels();
            mixer_tick_period = 750;
            for (channel = 0; channel < 32; ++channel)
                mixer_channel_pan[channel] = MIXER_PAN_CENTER;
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
            music_paused = 0;
            music_loaded = 1;
        }
    }
}

int read_music_position(void)
{
    switch (music_format) {
    case MUSIC_FORMAT_S3M:
        return read_s3m_position();
    case MUSIC_FORMAT_XM:
        return read_xm_position();
    default:
        return -1;
    }
}

unsigned char request_music_position(unsigned position)
{
    switch (music_format) {
    case MUSIC_FORMAT_S3M:
        return request_music_position_a(position);
    case MUSIC_FORMAT_XM:
        return request_music_position_b(position);
    default:
        return 0;
    }
}
