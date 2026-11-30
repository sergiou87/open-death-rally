#include <string.h>
#include "platform.h"
#include "drally.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include "network.h"

void update_sample_states(void)
{
    volatile int index, order, budget;
    int rate_step;
    unsigned char voice, channel;
    if (sample_states_ready && !music_paused) {
        rate_step = fixed_multiply(mixer_tick_period * get_mixer_output_rate(), 0x53e2c);
        for (index = 0; index < sample_states_count; index++) {
            if (sample_states[index].stop_requested) {
                if (sample_states[index].voice) {
                    sample_state_voice_map[sample_state_free_voices++] = sample_states[index].voice;
                    voice = sample_states[index].voice;
                    channel = voice;
                    if (sound_device && sound_output_ready && sound_sample_context && voice) {
                        channel = voice + mixer_channel_offset;
                        if (channel <= mixer_channel_count)
                            mixer_sample_ids[channel] = 0xffff;
                    }
                    mixer_backups.sample_ids[channel] = 0xffff;
                    mixer_channel_flags[channel] = 1;
                    {
                        int off = index * sizeof(struct SampleState);
                        ((struct SampleState *)((unsigned char *)sample_states + off))->voice = 0;
                    }
                }
                sample_states[index].stop_requested = 0;
                sample_states[index].pan = 0;
            }
            if (sample_states[index].active && sample_states[index].voice
                && mixer_channel_flags[sample_states[index].voice + (int)(signed char)mixer_channel_offset]) {
                sample_states[index].saved_pan = sample_states[index].pan;
                sample_states[index].pan = 0;
                sample_state_voice_map[sample_state_free_voices++] = sample_states[index].voice;
                sample_states[index].voice = 0;
            }
        }
        for (index = 0; index < sample_states_count; ++index) {
            sample_states_aux[index] = index;
            if (sample_states[index].channel && !sample_states[index].pan)
                sample_states[index].pan = sample_states[index].saved_pan;
        }
        sort_sample_state_indices(0, sample_states_count - 1);
        budget = sample_state_channels;
        for (order = 0; order < sample_states_count; ) {
            index = sample_states_aux[order++];
            if (budget > 0) {
                if (sample_states[index].active && sample_states[index].pan)
                    --budget;
            } else if (sample_states[index].active && sample_states[index].pan
                       && sample_states[index].voice) {
                sample_states[index].position = get_mixer_channel_position(
                    mixer_channel_offset + sample_states[index].voice);
                voice = sample_states[index].voice;
                channel = voice;
                if (sound_device && sound_output_ready && sound_sample_context && voice) {
                    channel = voice + mixer_channel_offset;
                    if (channel <= mixer_channel_count)
                        mixer_sample_ids[channel] = 0xffff;
                }
                mixer_backups.sample_ids[channel] = 0xffff;
                mixer_channel_flags[channel] = 1;
                sample_state_voice_map[sample_state_free_voices++] = sample_states[index].voice;
                sample_states[index].voice = 0;
            }
        }
        budget = sample_state_channels - budget;
        for (order = 0; order < sample_states_count; ) {
            index = sample_states_aux[order++];
            if (budget > 0) {
                if (sample_states[index].active) {
                    if (sample_states[index].channel) {
                        if (!sample_states[index].voice)
                            sample_states[index].voice =
                                sample_state_voice_map[--sample_state_free_voices];
                        play_sound_effect(sample_states[index].voice,
                                          (unsigned char)sample_states[index].channel,
                                          sample_states[index].sample,
                                          sample_states[index].mode,
                                          sample_states[index].volume,
                                          sample_states[index].pitch);
                        sample_states[index].base_pitch =
                            ((int *)sample_storage_aux)[sample_states[index].channel];
                        sample_states[index].saved_channel = sample_states[index].channel;
                        sample_states[index].position = sample_states[index].sample;
                        sample_states[index].channel = 0;
                        sample_states[index].sample = 0;
                    } else if (sample_states[index].voice) {
                        unsigned char update_voice;
                        int first_scale;
                        int step;
                        int second_scale;
                        int slot;
                        unsigned short sample;
                        unsigned char update_ch;
                        update_voice = sample_states[index].voice;
                        first_scale = sample_states[index].mode;
                        second_scale = sample_states[index].volume;
                        step = sample_states[index].pitch;
                        if (sound_device && sound_output_ready && sound_sample_context && update_voice) {
                            update_ch = mixer_channel_offset + update_voice;
                            if (update_ch <= mixer_channel_count) {
                                slot = update_ch;
                                sample = mixer_backups.sample_ids[slot];
                                if (sample != 0xffff) {
                                    mixer_channel_pitch[slot] =
                                        fixed_multiply(((int *)sample_storage_aux)[sample], second_scale);
                                    mixer_channel_volume[slot] =
                                        fixed_multiply(((int *)sample_storage_values)[sample], first_scale);
                                    mixer_channel_pan[slot] = step;
                                }
                            }
                        }
                    } else {
                        sample_states[index].voice =
                            sample_state_voice_map[--sample_state_free_voices];
                        play_sound_effect(sample_states[index].voice,
                                          (unsigned char)sample_states[index].saved_channel,
                                          sample_states[index].position,
                                          sample_states[index].mode,
                                          sample_states[index].volume,
                                          sample_states[index].pitch);
                    }
                    --budget;
                }
            } else if (sample_states[index].active) {
                if (sample_states[index].channel) {
                    int *aux_slot = &((int *)sample_storage_aux)[sample_states[index].channel];
                    sample_states[index].base_pitch = *aux_slot;
                    sample_states[index].saved_channel = sample_states[index].channel;
                    sample_states[index].position = sample_states[index].sample;
                    sample_states[index].channel = 0;
                    sample_states[index].sample = 0;
                }
                if (sample_states[index].pan)
                    sample_states[index].position += fixed_multiply(
                        fixed_multiply(sample_states[index].base_pitch,
                                       sample_states[index].volume), rate_step) >> 16;
            }
        }
    }
}

void initialize_sample_states(unsigned short capacity)
{
    int index;
    platform_audio_lock();
    if (!sample_state_channels) {
        do { if (sample_states_ready) { sample_states_ready = 0; set_mixer_callback_b(sound_noop_callback); heap_free(sample_states); sample_states = 0; heap_free(sample_states_aux); sample_states_aux = 0; } } while (0);
    } else {
        if (capacity < sample_state_channels)
            capacity = sample_state_channels;
        sample_states_count = capacity;
        sample_states = heap_allocate(capacity * sizeof(struct SampleState), 1);
        memset(sample_states, 0, capacity * sizeof(struct SampleState));
        sample_states_aux = heap_allocate(capacity * sizeof(int), 1);
        memset(sample_states_aux, 0, capacity * sizeof(int));
        for (index = 0; index < sample_states_count; ++index) {
            sample_states[index].active = 0;
            sample_states[index].voice = 0;
            sample_states[index].stop_requested = 0;
        }
        for (index = 0; index < sample_state_channels; ++index)
            sample_state_voice_map[index] = index + 1;
        while (index < 32) {
            sample_state_voice_map[index] = 0;
            ++index;
        }
        sample_state_free_voices = sample_state_channels;
        sample_states_ready = 1;
        set_mixer_callback_b(update_sample_states);
    }
    platform_audio_unlock();
}

void release_sample_states(void)
{
    platform_audio_lock();
    do { if (sample_states_ready) { sample_states_ready = 0; set_mixer_callback_b(sound_noop_callback); heap_free(sample_states); sample_states = 0; heap_free(sample_states_aux); sample_states_aux = 0; } } while (0);
    platform_audio_unlock();
}

struct SampleState *queue_sound_effect(unsigned char channel, unsigned sample,
                                       int mode, int volume, int pitch, unsigned char pan)
{
    int index;
    struct SampleState *result = 0;
    platform_audio_lock();
    if (sample_states_ready) {
        index = 0;
        while (index < sample_states_count && sample_states[index].active == 1)
            ++index;
        if (index < sample_states_count) {
            sample_states[index].stop_requested = 0;
            sample_states[index].position = 0;
            sample_states[index].voice = 0;
            sample_states[index].base_pitch = 0;
            sample_states[index].saved_channel = 0;
            sample_states[index].saved_pan = 0;
            sample_states[index].active = 1;
            sample_states[index].mode = mode;
            sample_states[index].channel = channel;
            sample_states[index].sample = sample;
            sample_states[index].volume = volume;
            sample_states[index].pitch = pitch;
            sample_states[index].pan = pan;
            result = &sample_states[index];
        }
    }
    platform_audio_unlock();
    return result;
}

void request_sample_state_stop(struct SampleState *state)
{
    platform_audio_lock();
    if (sample_states_ready)
        state->stop_requested = 1;
    platform_audio_unlock();
}

void play_sound_effect(unsigned char channel, unsigned char sample,
                       int mode, int volume, int pitch, int pan)
{
    platform_audio_lock();
    if (sound_device && sound_output_ready && sound_sample_context && channel) {
        channel += mixer_channel_offset;
        if (channel <= mixer_channel_count) {
            if (sample <= effects_sample_count) {
                mixer_sample_ids[channel] = mixer_sample_id_base + sample;
                mixer_channel_mode[channel] = mode;
                mixer_channel_pitch[channel] =
                    fixed_multiply(((int *)sample_storage_aux)[sample], pitch);
                mixer_channel_volume[channel] =
                    fixed_multiply(((int *)sample_storage_values)[sample], volume);
                mixer_channel_pan[channel] = pan;
                mixer_backups.sample_ids[channel] = sample;
                mixer_channel_flags[channel] = 0;
            }
        }
    }
    platform_audio_unlock();
}

void update_mixer_channel(unsigned char channel, int first_scale, int second_scale, int step)
{
    unsigned short sample;
    platform_audio_lock();
    if (sound_device && sound_output_ready && sound_sample_context && channel) {
        channel += mixer_channel_offset;
        if (channel <= mixer_channel_count) {
            sample = mixer_backups.sample_ids[channel];
            if (sample != 0xffff) {
                mixer_channel_pitch[channel] =
                    fixed_multiply(((int *)sample_storage_aux)[sample], second_scale);
                mixer_channel_volume[channel] =
                    fixed_multiply(((int *)sample_storage_values)[sample], first_scale);
                mixer_channel_pan[channel] = step;
            }
        }
    }
    platform_audio_unlock();
}

void stop_mixer_channel(unsigned char channel)
{
    platform_audio_lock();
    if (sound_device && sound_output_ready && sound_sample_context && channel) {
        channel += mixer_channel_offset;
        if (channel <= mixer_channel_count)
            mixer_sample_ids[channel] = 0xffff;
    }
    mixer_backups.sample_ids[channel] = 0xffff;
    mixer_channel_flags[channel] = 1;
    platform_audio_unlock();
}

void recompute_mixer_gains(void)
{
    int channel;
    int byte_offset;

    platform_audio_lock();
    if (!sound_sample_context) {
        for (channel = 0; channel < 32; ++channel)
            mixer_channel_gain[channel] = fixed_multiply(
                fixed_multiply(master_gain, music_gain), mixer_voice_scale[channel]);
    } else {
        /* Separate byte and channel cursors retain the original induction order. */
        for (channel = 0, byte_offset = 0; channel <= (int)(signed char)mixer_channel_offset;
             ++channel, byte_offset += 4)
            *(int *)((char *)mixer_channel_gain + byte_offset) = fixed_multiply(
                fixed_multiply(master_gain, music_gain),
                *(int *)((char *)mixer_voice_scale + byte_offset));
        for (channel = (int)(signed char)mixer_channel_offset + 1; channel < 32; ++channel)
            mixer_channel_gain[channel] = fixed_multiply(master_gain, effects_gain);
    }
    platform_audio_unlock();
}

void set_master_gain(int gain)
{
    if (sound_device && sound_output_ready) {
        master_gain = gain;
        recompute_mixer_gains();
    }
}

void set_music_gain(int gain)
{
    if (sound_device && sound_output_ready) {
        music_gain = gain;
        recompute_mixer_gains();
    }
}

void set_mixer_voice_scale(unsigned char voice, int scale)
{
    if (sound_device && sound_output_ready && voice > 0 && voice <= 32) {
        mixer_voice_scale[voice - 1] = scale;
        recompute_mixer_gains();
    }
}

void set_effects_gain(int gain)
{
    if (sound_device && sound_output_ready) {
        effects_gain = gain;
        recompute_mixer_gains();
    }
}

extern volatile unsigned char s3m_row_triggered;
extern volatile unsigned char s3m_paused_flag;
extern void stop_music(void);

void restart_music_playback_unused(void)
{
    if (sound_device && sound_output_ready && music_module_storage) {
        s3m_row_triggered = 0;
        s3m_paused_flag = 0;
        release_sample_states();
        activate_mixer_device();
        if (sound_device && sound_output_ready) {
            start_mixer_playback();
            register_driver_cleanup(stop_music);
        }
        do {
        } while (!s3m_row_triggered);
        s3m_paused_flag = 1;
    }
}

void pause_music_sync_unused(void)
{
    if (sound_device && sound_output_ready && music_module_storage) {
        s3m_row_triggered = 0;
        s3m_paused_flag = 0;
        while (!s3m_row_triggered)
            ;
        s3m_paused_flag = 1;
    }
}

void resume_music_sync_unused(void)
{
    if (sound_device && sound_output_ready && music_module_storage) {
        s3m_row_triggered = 0;
        s3m_paused_flag = 0;
    }
}
