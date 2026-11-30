#ifndef DRALLY_PLATFORM_H
#define DRALLY_PLATFORM_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Lifecycle */
int platform_init(void);
void platform_shutdown(void);
void platform_pump_events(void);
int platform_should_quit(void);

/* Data directory & filesystem */
void platform_set_data_dir(const char *path);
const char *platform_get_data_dir(void);
int platform_resolve_data_path(const char *rel_path, char *out_buf, size_t out_size, int for_write);
FILE *platform_fopen(const char *path, const char *mode);

/* Video */
extern unsigned char *sdl_vga_framebuffer;
int platform_video_init(void);
void platform_video_shutdown(void);
void platform_video_set_mode(int width, int height);
void platform_video_present(void);
void platform_video_dac_outp(unsigned port, int value);
int platform_video_dac_inp(unsigned port);

/* Audio (SDL2_mixer) */
int platform_audio_init(void);
void platform_audio_shutdown(void);
void platform_audio_lock(void);
void platform_audio_unlock(void);

/* Input */
int platform_input_init(void);
void platform_input_shutdown(void);
void platform_input_handle_event(const void *sdl_event);
int platform_read_gameport_buttons(void);

/* Timer */
void platform_timer_init(void);
void platform_timer_shutdown(void);
void platform_timer_update(void);
unsigned platform_bios_ticks(void);

#endif /* DRALLY_PLATFORM_H */
