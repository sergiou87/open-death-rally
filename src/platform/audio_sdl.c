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

#define DRALLY_AUDIO_RATE     44100
#define DRALLY_AUDIO_CHANNELS 2
#define DRALLY_AUDIO_CHUNK    1024
#define DRALLY_MAX_MIX_FRAMES 512

static int g_audio_opened = 0;
static volatile int g_mixer_playing = 0;
static volatile int g_mixer_paused = 0;
static SDL_mutex *g_audio_mutex = NULL;

static void sdl_mixer_music_hook(void *udata, Uint8 *stream, int len)
{
    unsigned total_frames = (unsigned)(len / 4);
    Uint8 *dst = stream;

    (void)udata;
    memset(stream, 0, (size_t)len);

    if (!g_mixer_playing || g_mixer_paused || !soft_volume_table)
        return;

    if (g_audio_mutex)
        SDL_LockMutex(g_audio_mutex);

    while (total_frames > 0) {
        unsigned chunk = total_frames > DRALLY_MAX_MIX_FRAMES ? DRALLY_MAX_MIX_FRAMES : total_frames;
        render_software_mixer(chunk, dst, NULL);
        dst += chunk * 4;
        total_frames -= chunk;
    }

    if (g_audio_mutex)
        SDL_UnlockMutex(g_audio_mutex);
}

int platform_audio_init(void)
{
    if (g_audio_opened)
        return 0;

    g_audio_mutex = SDL_CreateMutex();
    if (Mix_OpenAudio(DRALLY_AUDIO_RATE, AUDIO_S16SYS, DRALLY_AUDIO_CHANNELS, DRALLY_AUDIO_CHUNK) != 0) {
        fprintf(stderr, "Mix_OpenAudio failed: %s\n", Mix_GetError());
        return -1;
    }

    Mix_HookMusic(sdl_mixer_music_hook, NULL);
    g_audio_opened = 1;
    return 0;
}

void platform_audio_shutdown(void)
{
    g_mixer_playing = 0;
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
    /* Report SB16 (0x13) so the game uses its 16-bit stereo software mixer. */
    if (card) *card = 0x13;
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
    return device ? 0x13 : 0;
}

void apply_sound_device(unsigned char device, unsigned short port,
                        unsigned char irq, unsigned char dma)
{
    (void)port;
    (void)irq;
    (void)dma;

    if (device == 0) {
        sound_device = 0;
        sound_output_ready = 0;
        return;
    }

    sound_device = 0x13;
    sound_rate = DRALLY_AUDIO_RATE;
    soft_mixer_16bit = 1;
    sound_output_ready = g_audio_opened ? 1 : 0;
}

void select_sound_configuration(void)
{
    unsigned char card = 0x13;
    unsigned short port = 0x220;
    unsigned char irq = 7;
    unsigned char dma = 1;

    sound_card_type = card;
    sound_io_port = port;
    sound_irq_line = irq;
    sound_dma_channel = dma;

    set_sound_rate(DRALLY_AUDIO_RATE);
    set_sound_option(1);
    set_sound_toggle(1);
    configure_sound(card, port, irq, dma);
}

void activate_mixer_device(void)
{
    if (!g_audio_opened)
        platform_audio_init();

    platform_audio_lock();
    if (!soft_volume_table) {
        /* soft_flag_a=1 (stereo), soft_flag_b=1 (16-bit), soft_flag_c=0 (interleaved) */
        initialize_software_mixer(DRALLY_MAX_MIX_FRAMES, 1, 1, 0, 0, 255);
    }
    soft_mixer_16bit = 1;
    soft_mixer_active = 1;
    sound_output_ready = g_audio_opened ? 1 : 0;
    platform_audio_unlock();
}

void release_mixer_device(void)
{
    platform_audio_lock();
    g_mixer_playing = 0;
    g_mixer_paused = 0;
    soft_mixer_active = 0;
    if (soft_volume_table) {
        release_software_mixer_tables();
        soft_volume_table = NULL;
        soft_round_table = NULL;
    }
    platform_audio_unlock();
}

void start_mixer_playback(void)
{
    activate_mixer_device();
    platform_audio_lock();
    g_mixer_paused = 0;
    g_mixer_playing = 1;
    platform_audio_unlock();
}

void stop_mixer_playback(void)
{
    platform_audio_lock();
    g_mixer_playing = 0;
    g_mixer_paused = 0;
    platform_audio_unlock();
}

void pause_mixer(void)
{
    g_mixer_paused = 1;
}

void resume_mixer(void)
{
    g_mixer_paused = 0;
}

void start_sound_service(void)
{
    if (sound_device && sound_output_ready) {
        start_mixer_playback();
    }
}

void stop_sound_service(void)
{
    stop_mixer_playback();
}

void activate_sound_service(void)
{
    start_sound_service();
}

void deactivate_sound_service(void)
{
    stop_sound_service();
}

unsigned get_mixer_output_rate(void)
{
    return sound_rate ? sound_rate : DRALLY_AUDIO_RATE;
}

unsigned get_mixer_channel_position(unsigned voice)
{
    return get_software_mixer_position(voice);
}

/* Stubs for GUS-only symbols still referenced by mixctl.c / mixer.c */
void configure_gus_voices(int voices) { (void)voices; }
int probe_gus_memory(void) { return 0; }
void gus_upload_dram(unsigned addr, const void *src, unsigned len) { (void)addr; (void)src; (void)len; }
unsigned encode_word_sample_address(unsigned addr) { return addr; }
void service_gus_channels(void) {}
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
