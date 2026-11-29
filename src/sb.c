#include "dma.h"
#include "drally.h"
#include "network.h"
#include "soundcfg.h"
#include "dpmi.h"
#include "music.h"
#include "fixed.h"
#include <string.h>

void stop_sound_backend_sb(void)
{
    disable_timer_2();
    restore_sb_irq();
    release_dma_buffer(sound_dma);
    release_software_mixer_tables();
}

void initialize_sound_backend_sb(void)
{
    int clock;
    int frames, factor;
    unsigned char mode;
    configure_sb_ports(sound_port, sound_irq, sound_dma);
    reset_sb_dsp();
    reset_sb_dsp();
    if (sb_dsp_version < 0x201 || sound_device == 0x12 || sound_device == 0x1a) {
        if (sound_rate > 21739)
            sound_rate = 21739;
        else if (sound_rate > 43478)
            sound_rate = 43478;
    }
    clock = sound_device == 0x12 || sound_device == 0x1a ? 500000 : 1000000;
    sound_rate = clock / (clock / sound_rate);
    sb_time_constant = 256 - clock / sound_rate;
    sb_frame_samples = sound_rate / 50;
    switch (sound_device) {
    case 0x11:
    case 0x19:
        if (sound_device == 0x11) {
            factor = 3;
            frames = sb_frame_samples;
        } else {
            factor = 12;
            frames = sb_frame_samples;
        }
        sb_buffer_bytes = frames * factor;
        sb_dma_buffer_size = sb_buffer_bytes;
        sb_dsp_block_size = sound_device == 0x11 ? 65536 : sb_buffer_bytes;
        sb_stereo = 0;
        soft_gain = sound_quality_level * 16384 / 100;
        initialize_software_mixer(sb_frame_samples, 0, 0, 0, 0, 255);
        sb_dma_buffer_address = allocate_dma_buffer(sound_dma, sb_buffer_bytes, 128);
        sb_current_pointer = sound_device == 0x11 ? sb_dma_buffer_address :
                             sb_dma_buffer_address + sb_frame_samples * 4;
        break;
    case 0x12:
    case 0x1a:
        sb_buffer_bytes = sb_frame_samples * 2 * (sound_device == 0x12 ? 3 : 12);
        sb_dma_buffer_size = sb_buffer_bytes;
        sb_dsp_block_size = sound_device == 0x12 ? 65536 : sb_buffer_bytes;
        sb_stereo = 1;
        soft_gain = sound_quality_level * 3 * 8192 / 100;
        initialize_software_mixer(sb_frame_samples, 1, 0, 0, 0, 255);
        sb_dma_buffer_address = allocate_dma_buffer(sound_dma, sb_buffer_bytes, 128);
        sb_current_pointer = sound_device == 0x12 ? sb_dma_buffer_address :
                             sb_dma_buffer_address + sb_frame_samples * 8;
        break;
    case 0x13:
        sb_buffer_bytes = ((sound_dma > 3) + 1) * sb_frame_samples * 6;
        sb_dma_buffer_size = sb_buffer_bytes;
        sb_dsp_block_size = 65536;
        sb_stereo = 1;
        soft_gain = sound_quality_level * 3 * 8192 / 100;
        if (sound_dma > 3)
            soft_gain = (unsigned)soft_gain >> 8;
        initialize_software_mixer(sb_frame_samples, sb_stereo, sound_dma > 3 ? 1 : 0, 0, 0, 255);
        sb_dma_buffer_address = allocate_dma_buffer(sound_dma, sb_buffer_bytes, sound_dma <= 3 ? 128 : 0);
        sb_current_pointer = sb_dma_buffer_address;
        break;
    }
    configure_sb_stereo();
    install_sb_irq(sb_irq_handler);
    enable_timer_2(sb_stream_tick);
    mode = sound_device == 0x19 || sound_device == 0x1a ? 0x48 : 0x58;
    program_dma_transfer(sound_dma, mode, (unsigned)sb_dma_buffer_address, sb_dma_buffer_size);
}
