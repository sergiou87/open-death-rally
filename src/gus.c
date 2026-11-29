#include "drally.h"
#include "dpmi.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include <string.h>
#include "dma.h"
#include "network.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "sbprobe.h"

void configure_gus_voices(unsigned char voices)
{
    configure_gus_ports(sound_port, sound_irq, sound_dma);
    gus_stop_all_voices(voices);
    gus_prepare_dma();
    gus_configure_dma();
    gus_finish_irq_setup();
}

unsigned probe_gus_memory(void)
{
    unsigned address = 0;
    unsigned size = 0;
    unsigned char previous;

    for (; address != 0x100000; address += 0x20000) {
        previous = gus_read_dram(address);
        gus_write_dram(address, 0x55);
        if (gus_read_dram(address) != 0x55)
            break;
        gus_write_dram(address, 0xaa);
        if (gus_read_dram(address) != 0xaa)
            break;
        gus_write_dram(address, previous);
        size += 0x80;
        gus_write_dram(address, 0);
    }
    return size;
}

unsigned encode_word_sample_address(unsigned address)
{
    unsigned bank = address & 0xc0000;
    address >>= 1;
    address &= 0x1ffff;
    return address | bank;
}

void stop_sound_backend_21(void)
{
    disable_timer_2();
    stop_sound_backend_20();
    release_dma_buffer(sound_dma);
    release_software_mixer_tables();
}

void start_sound_backend_21(void)
{
    unsigned address;
    configure_gus_ports(sound_port, sound_irq, sound_dma);
    gus_stop_all_voices(32);
    gus_prepare_dma();
    gus_configure_dma();
    gus_finish_irq_setup();
    configure_gus_ports(sound_port, sound_irq, sound_dma);
    gus_stop_all_voices(2);
    gus_prepare_dma();
    gus_configure_dma();
    gus_finish_irq_setup();
    gus_stream_size = ((sound_rate / 50 + 31) & ~31) * 4;
    for (address = 0; address < gus_stream_size * 8 + 64; ++address)
        gus_write_dram(address, 0);
    soft_gain = sound_quality_level * 3 * 32 / 100;
    initialize_software_mixer(gus_stream_size, 1, 1, 1, 0, 255);
    gus_stream_buffer = allocate_dma_buffer(sound_dma, gus_stream_size, 0);
    gus_stream_phase = 2;
    gus_stream_delay = 6;
    start_sound_backend_20(1);
    enable_timer_2(gus_stream_tick);
}
