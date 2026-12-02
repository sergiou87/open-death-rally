#include "platform.h"
#include "drally.h"
#include "music.h"
#include "soundcfg.h"
#include <SDL.h>
#include <SDL_mixer.h>
#include <stdio.h>
#include <string.h>

extern void render_software_mixer(unsigned frames, void *output_a, void *output_b);
extern void initialize_software_mixer(unsigned frames, unsigned char first,
                                      unsigned char second, unsigned char third,
                                      unsigned char low, unsigned char high);
extern void release_software_mixer_tables(void);
extern void reset_software_mixer(void);

extern unsigned char soft_mixer_16bit;
extern int soft_mixer_active;

#define DRALLY_AUDIO_RATE     22050
#define DRALLY_AUDIO_CHANNELS 2
#define DRALLY_AUDIO_CHUNK    512
#define DRALLY_MAX_MIX_FRAMES 512

static int g_audio_opened = 0;
static int g_audio_rate = DRALLY_AUDIO_RATE;
static volatile int g_mixer_playing = 0;
static volatile int g_mixer_paused = 0;
static SDL_mutex *g_audio_mutex = NULL;

static void sdl_mixer_music_hook(void *udata, Uint8 *stream, int len)
{
    unsigned total_frames = (unsigned)(len / 4);
    Uint8 *dst = stream;

    (void)udata;
    memset(stream, 0, (size_t)len);

    if (g_audio_mutex)
        SDL_LockMutex(g_audio_mutex);

    if (g_mixer_playing && !g_mixer_paused && soft_volume_table) {
        while (total_frames > 0) {
            unsigned chunk = total_frames > DRALLY_MAX_MIX_FRAMES ? DRALLY_MAX_MIX_FRAMES : total_frames;
            render_software_mixer(chunk, dst, NULL);
            dst += chunk * 4;
            total_frames -= chunk;
        }
    }

    if (g_audio_mutex)
        SDL_UnlockMutex(g_audio_mutex);
}

int platform_audio_init(void)
{
    int actual_freq = 0;
    Uint16 actual_fmt = 0;
    int actual_ch = 0;

    if (g_audio_opened)
        return 0;

    g_audio_mutex = SDL_CreateMutex();
    if (Mix_OpenAudio(DRALLY_AUDIO_RATE, AUDIO_S16SYS, DRALLY_AUDIO_CHANNELS, DRALLY_AUDIO_CHUNK) != 0) {
        fprintf(stderr, "Mix_OpenAudio failed: %s\n", Mix_GetError());
        if (g_audio_mutex) {
            SDL_DestroyMutex(g_audio_mutex);
            g_audio_mutex = NULL;
        }
        return -1;
    }

    if (Mix_QuerySpec(&actual_freq, &actual_fmt, &actual_ch) && actual_freq > 0) {
        g_audio_rate = actual_freq;
    } else {
        g_audio_rate = DRALLY_AUDIO_RATE;
    }

    Mix_HookMusic(sdl_mixer_music_hook, NULL);
    g_audio_opened = 1;
    return 0;
}

void platform_audio_shutdown(void)
{
    platform_audio_lock();
    g_mixer_playing = 0;
    g_mixer_paused = 0;
    platform_audio_unlock();

    if (g_audio_opened) {
        Mix_HookMusic(NULL, NULL);
        Mix_CloseAudio();
        g_audio_opened = 0;
    }
    if (g_audio_mutex) {
        SDL_DestroyMutex(g_audio_mutex);
        g_audio_mutex = NULL;
    }
}

void platform_audio_lock(void)
{
    if (g_audio_mutex)
        SDL_LockMutex(g_audio_mutex);
}

void platform_audio_unlock(void)
{
    if (g_audio_mutex)
        SDL_UnlockMutex(g_audio_mutex);
}

/* --- Game-facing sound driver interface --- */

void detect_sound_configuration(unsigned char *card, unsigned short *port,
                                unsigned char *irq, unsigned char *dma)
{
    /* Report SB16 so the game uses its 16-bit stereo software mixer. */
    if (card) *card = SOUND_DEVICE_SB16;
    if (port) *port = 0x220;
    if (irq)  *irq = 7;
    if (dma)  *dma = 1;
}

unsigned char detect_sound_device(unsigned char device, unsigned short port,
                                  unsigned char irq, unsigned char dma)
{
    (void)port;
    (void)irq;
    (void)dma;
    return device ? SOUND_DEVICE_SB16 : SOUND_DEVICE_NONE;
}

unsigned char apply_sound_device(unsigned char device, unsigned short port,
                                   unsigned char irq, unsigned char dma)
{
    (void)port;
    (void)irq;
    (void)dma;

    if (device == SOUND_DEVICE_NONE) {
        sound_device = SOUND_DEVICE_NONE;
        sound_output_ready = 0;
        return 0;
    }

    sound_device = SOUND_DEVICE_SB16;
    sound_rate = (unsigned short)g_audio_rate;
    soft_mixer_16bit = 0;
    sound_output_ready = g_audio_opened ? 1 : 0;
    return sound_output_ready;
}

void select_sound_configuration(void)
{
    unsigned char card = SOUND_DEVICE_SB16;
    unsigned short port = 0x220;
    unsigned char irq = 7;
    unsigned char dma = 1;

    sound_device = card;
    sound_port = port;
    sound_irq = irq;
    sound_dma = dma;

    set_sound_rate((unsigned short)g_audio_rate);
    set_sound_option(100);
    set_sound_toggle(1);
    configure_sound(card, port, irq, dma);
}

static void platform_audio_start_playback(void)
{
    if (!g_audio_opened)
        platform_audio_init();

    platform_audio_lock();
    sound_rate = (unsigned short)g_audio_rate;
    if (sound_quality_level == 0)
        sound_quality_level = 100;
    /* Original SB16 16-bit stereo gain formula from sb.c */
    soft_gain = (int)(((unsigned)(sound_quality_level * 3 * 8192 / 100)) >> 8);
    if (!soft_volume_table) {
        /* soft_flag_a=1 (stereo), soft_flag_b=1 (16-bit), soft_flag_c=0 (interleaved) */
        initialize_software_mixer(DRALLY_MAX_MIX_FRAMES, 1, 1, 0, 0, 255);
    } else {
        reset_software_mixer();
        build_software_mixer_tables();
    }
    soft_rate_step = (unsigned)(0x56220000u / (unsigned)sound_rate);
    soft_mixer_16bit = 0;
    soft_mixer_active = 1;
    g_mixer_paused = 0;
    g_mixer_playing = g_audio_opened ? 1 : 0;
    platform_audio_unlock();
}

static void platform_audio_stop_playback(void)
{
    platform_audio_lock();
    g_mixer_playing = 0;
    g_mixer_paused = 0;
    soft_mixer_active = 0;
    platform_audio_unlock();
}

void activate_sound_service(void)
{
    if (sound_device && sound_output_ready) {
        platform_audio_start_playback();
    }
}

void deactivate_sound_service(void)
{
    platform_audio_stop_playback();
}

/* Stubs for DOS hardware audio backends (replaced by SDL2_mixer callback above) */
int soft_mixer_active = 0;
void configure_gus_voices(unsigned char voices) { (void)voices; }
unsigned probe_gus_memory(void) { return 0; }
void gus_upload_dram(unsigned addr, const void *src, unsigned len) { (void)addr; (void)src; (void)len; }
unsigned encode_word_sample_address(unsigned addr) { return addr; }
void service_gus_channels(void) {}
unsigned gus_get_relative_position(unsigned voice) { (void)voice; return 0; }
void cycle_sound_debug_palette(void) {}
void initialize_sound_backend_01(void) {}
void initialize_sound_backend_02(void) {}
void initialize_sound_backend_sb(void) {}
void start_sound_backend_01(void) { platform_audio_start_playback(); }
void start_sound_backend_02(void) { platform_audio_start_playback(); }
void start_sound_backend_20(unsigned mode) { (void)mode; platform_audio_start_playback(); }
void start_sound_backend_21(void) { platform_audio_start_playback(); }
void start_sound_backend_sb(void) { platform_audio_start_playback(); }
void stop_sound_backend_01(void) { platform_audio_stop_playback(); }
void stop_sound_backend_02(void) { platform_audio_stop_playback(); }
void stop_sound_backend_20(void) { platform_audio_stop_playback(); }
void stop_sound_backend_21(void) { platform_audio_stop_playback(); }
void stop_sound_backend_sb(void) { platform_audio_stop_playback(); }
void driver_fatal_error(int code, ...)
{
    fprintf(stderr, "Open Death Rally fatal error %d\n", code);
    platform_shutdown();
    exit(code & 0xff);
}
void print_console_string(const char *text)
{
    if (text)
        fputs(text, stdout);
}
