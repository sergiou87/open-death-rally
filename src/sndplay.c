#include "dpmi.h"
#include "drally.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include <string.h>
#include "dma.h"
#include "network.h"

void load_mixer_context(unsigned char first, const char *entry, unsigned char third,
                         const char *samples, unsigned char extra)
{
    int channel;

    stop_music();
    release_mixer_device();
    unregister_driver_cleanup(close_sound_driver);
    load_music_module(first, entry, third, samples, extra);
    for (channel = 0; channel < 32; ++channel)
        mixer_voice_scale[channel] = 65536;
    master_gain = 65536;
    music_gain = 65536;
    effects_gain = 65536;
    recompute_mixer_gains();
    register_driver_cleanup(close_sound_driver);
}

void start_sound_playback(void)
{
    do { if (sample_states_ready) { sample_states_ready = 0; set_mixer_callback_b(sound_noop_callback); heap_free(sample_states); sample_states = 0; heap_free(sample_states_aux); sample_states_aux = 0; } } while (0);
    stop_sound_service();
    if (sound_device && sound_output_ready) {
        start_mixer_playback();
        register_driver_cleanup(stop_music);
    }
}

void pause_music(void)
{
    if (sound_device && sound_output_ready && music_loaded && !music_paused) {
        pause_mixer();
        music_paused = 1;
    }
}

void resume_music(void)
{
    if (sound_device && sound_output_ready && music_loaded && music_paused) {
        resume_mixer();
        music_paused = 0;
    }
}

void stop_music(void)
{
    do { if (sample_states_ready) { sample_states_ready = 0; set_mixer_callback_b(sound_noop_callback); heap_free(sample_states); sample_states = 0; heap_free(sample_states_aux); sample_states_aux = 0; } } while (0);
    if (sound_device && sound_output_ready && music_loaded) {
        set_mixer_callback_a(sound_noop_callback);
        stop_mixer_playback();
        music_loaded = 0;
    }
    unregister_driver_cleanup(stop_music);
}

void close_sound_driver(void)
{
    release_sample_states();
    if (sound_device && sound_output_ready && music_loaded) {
        set_mixer_callback_a(sound_noop_callback);
        stop_mixer_playback();
        music_loaded = 0;
    }
    unregister_driver_cleanup(stop_music);
    release_mixer_device();
    unregister_driver_cleanup(close_sound_driver);
}

#define STATE_PAN(index) (sample_states[sample_states_aux[index]].pan)

void sort_sample_state_indices(int first, int last)
{
    int left = first;
    int right = last;
    int pivot, swap;

    if (left < right) {
        pivot = STATE_PAN((first + last) / 2);
        do {
            while (STATE_PAN(left) > pivot)
                ++left;
            while (STATE_PAN(right) < pivot)
                --right;
            if (left <= right) {
                int *a = &sample_states_aux[left], *b = &sample_states_aux[right];

                swap = *a;
                *a = *b;
                *b = swap;
                ++left;
                --right;
            }
        } while (left <= right);
        sort_sample_state_indices(first, right);
        sort_sample_state_indices(left, last);
    }
}
