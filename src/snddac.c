#include "drally.h"
#include "dpmi.h"
#include "soundcfg.h"
#include "music.h"
#include "fixed.h"
#include <string.h>
#include "dma.h"
#include "network.h"

void initialize_sound_backend_01(void)
{
    allocate_dos_block(&sound_dma_block, sound_rm_code_size, 1);
    memcpy(*(void * volatile *)&sound_dma_block.address, real_mode_acknowledgements, sound_rm_code_size);
    enable_pc_speaker();
    sound_rate = 1193181 / (1193181 / sound_rate);
    sound_pcm_frames = sound_rate / 59;
    sound_pcm_bytes = sound_pcm_frames * 3;
    sound_dma_buffer = heap_allocate(sound_pcm_bytes, 1);
    sound_pcm_end = (unsigned char *)sound_dma_buffer + sound_pcm_bytes;
    sound_pcm_mix_start = (unsigned char *)sound_dma_buffer + sound_pcm_frames * 2;
    soft_gain = sound_quality_level * 5 * 4096 / 100;
    sound_pcm_cursor = sound_dma_buffer;
    memset(sound_dma_buffer, 0, sound_pcm_bytes);
    initialize_software_mixer(sound_pcm_frames, 0, 0, 0, 1, (unsigned char)(1193181 / sound_rate));
    register_driver_cleanup(stop_sound_backend_01);
}

void stop_sound_backend_01(void)
{
    unregister_driver_cleanup(stop_sound_backend_01);
    if (sound_dma_block.size) {
        free_dos_block(&sound_dma_block);
        heap_free(sound_dma_buffer);
    }
    disable_pc_speaker();
    set_timer_rate(-1, 1);
}

void start_sound_backend_01(void)
{
    install_protected_timer(1193181 / sound_rate, pc_speaker_irq, sound_backend_01_rm_offset,
                            *(volatile unsigned short *)&sound_dma_block.segment);
}

void initialize_sound_backend_02(void)
{
    allocate_dos_block(&sound_dma_block, sound_rm_code_size, 1);
    memcpy(*(void * volatile *)&sound_dma_block.address, real_mode_acknowledgements, sound_rm_code_size);
    reset_adlib();
    sound_rate = 1193181 / (1193181 / sound_rate);
    sound_pcm_frames = sound_rate / 59;
    sound_pcm_bytes = sound_pcm_frames * 3;
    sound_dma_buffer = heap_allocate(sound_pcm_bytes, 1);
    sound_pcm_end = (unsigned char *)sound_dma_buffer + sound_pcm_bytes;
    sound_pcm_mix_start = (unsigned char *)sound_dma_buffer + sound_pcm_frames * 2;
    soft_gain = sound_quality_level * 32768 / 100;
    sound_pcm_cursor = sound_dma_buffer;
    memset(sound_dma_buffer, 0, sound_pcm_bytes);
    initialize_software_mixer(sound_pcm_frames, 0, 0, 0, 0, 15);
    register_driver_cleanup(stop_sound_backend_02);
}

void stop_sound_backend_02(void)
{
    unregister_driver_cleanup(stop_sound_backend_02);
    if (sound_dma_block.size) {
        free_dos_block(&sound_dma_block);
        heap_free(sound_dma_buffer);
    }
    set_timer_rate(-1, 1);
}

void start_sound_backend_02(void)
{
    install_protected_timer(1193181 / sound_rate, parallel_sound_irq, sound_backend_02_rm_offset,
                            *(volatile unsigned short *)&sound_dma_block.segment);
}
