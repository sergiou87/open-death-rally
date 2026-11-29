#include "drally.h"
#include "soundcfg.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "sbprobe.h"

extern void start_sound_service(void);

int get_music_position(void)
{
    return read_music_position();
}

unsigned char set_music_position(unsigned position)
{
    return request_music_position(position);
}

void start_audio_updates(void)
{
    start_sound_service();
}

void stop_audio_updates(void)
{
    stop_sound_service();
}


void configure_sound(unsigned char device, unsigned short port, unsigned char irq, unsigned char dma)
{
    if (driver_windows_mode && (device == 1 || device == 2)) {
        sound_device = 0;
        sound_port = 0;
        sound_irq = 0;
        sound_dma = 0;
    } else {
        sound_port = port;
        sound_irq = irq;
        sound_dma = dma;
        sound_device = device;
        if (device == 0x10 || device == 0x18)
            sound_device = detect_sound_device(sound_device, sound_port, sound_irq, sound_dma);
    }
    apply_sound_device(sound_device, sound_port, sound_irq, sound_dma);
}

unsigned char get_sound_device(void)
{
    return sound_device;
}

unsigned short get_sound_port(void)
{
    return sound_port;
}

unsigned char get_sound_irq(void)
{
    return sound_irq;
}

unsigned char get_sound_dma(void)
{
    return sound_dma;
}

void set_sound_rate(unsigned short rate)
{
    if (rate < 8000) rate = 8000;
    if (rate > 44100U) rate = 44100U;
    sound_rate = rate;
}

void set_sound_option(unsigned char option)
{
    sound_quality_level = option;
}

int set_sound_toggle(unsigned char enabled)
{
    int value = enabled != 0;
    soft_interpolation_enabled = value;
    return value;
}
