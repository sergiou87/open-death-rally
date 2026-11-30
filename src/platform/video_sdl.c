#include "platform.h"
#include "drally.h"
#include "vga.h"
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned char *sdl_vga_framebuffer = NULL;

static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_texture = NULL;
static uint32_t *g_rgba_buffer = NULL;

static int g_mode_width = 640;
static int g_mode_height = 480;
static int g_cur_bank = 0;

/* 256-entry 6-bit VGA DAC palette (0..63 per channel). */
static unsigned char g_dac_palette[256][3];
static int g_dac_write_index = 0;
static int g_dac_write_comp = 0;
static int g_dac_read_index = 0;
static int g_dac_read_comp = 0;

static unsigned char dac6_to_8(unsigned char v)
{
    v &= 0x3f;
    return (unsigned char)((v << 2) | (v >> 4));
}

static void recreate_texture(int width, int height)
{
    if (!g_renderer)
        return;
    if (g_texture) {
        SDL_DestroyTexture(g_texture);
        g_texture = NULL;
    }
    g_mode_width = width;
    g_mode_height = height;
    g_texture = SDL_CreateTexture(
        g_renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        width,
        height);
    SDL_RenderSetLogicalSize(g_renderer, 640, 480);
}

int platform_video_init(void)
{
    if (!sdl_vga_framebuffer) {
        sdl_vga_framebuffer = (unsigned char *)calloc(1, 640 * 480);
        if (!sdl_vga_framebuffer)
            return -1;
    }
    if (!g_rgba_buffer) {
        g_rgba_buffer = (uint32_t *)calloc(640 * 480, sizeof(uint32_t));
        if (!g_rgba_buffer)
            return -1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

    g_window = SDL_CreateWindow(
        "Open Death Rally",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        960,
        720,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!g_window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return -1;
    }

    g_renderer = SDL_CreateRenderer(
        g_window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_renderer) {
        g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!g_renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        return -1;
    }

    recreate_texture(640, 480);
    memset(g_dac_palette, 0, sizeof(g_dac_palette));
    return 0;
}

void platform_video_shutdown(void)
{
    if (g_texture) {
        SDL_DestroyTexture(g_texture);
        g_texture = NULL;
    }
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = NULL;
    }
    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = NULL;
    }
    free(g_rgba_buffer);
    g_rgba_buffer = NULL;
    free(sdl_vga_framebuffer);
    sdl_vga_framebuffer = NULL;
}

void platform_video_set_mode(int width, int height)
{
    if (!g_window) {
        platform_init();
    }
    if (sdl_vga_framebuffer) {
        memset(sdl_vga_framebuffer, 0, 640 * 480);
    }
    if (width != g_mode_width || height != g_mode_height || !g_texture) {
        recreate_texture(width, height);
    }
    platform_video_present();
}

void platform_video_present(void)
{
    int count;
    int i;
    uint32_t lut[256];

    if (!g_renderer || !g_texture || !sdl_vga_framebuffer || !g_rgba_buffer)
        return;

    for (i = 0; i < 256; ++i) {
        uint32_t r = dac6_to_8(g_dac_palette[i][0]);
        uint32_t g = dac6_to_8(g_dac_palette[i][1]);
        uint32_t b = dac6_to_8(g_dac_palette[i][2]);
        lut[i] = 0xff000000u | (r << 16) | (g << 8) | b;
    }

    count = g_mode_width * g_mode_height;
    for (i = 0; i < count; ++i) {
        g_rgba_buffer[i] = lut[sdl_vga_framebuffer[i]];
    }

    SDL_UpdateTexture(g_texture, NULL, g_rgba_buffer, g_mode_width * (int)sizeof(uint32_t));
    SDL_RenderClear(g_renderer);
    SDL_RenderCopy(g_renderer, g_texture, NULL, NULL);
    SDL_RenderPresent(g_renderer);
}

void platform_video_dac_outp(unsigned port, int value)
{
    unsigned char v = (unsigned char)(value & 0xff);

    if (port == VGA_DAC_WRITE_INDEX) {
        g_dac_write_index = v;
        g_dac_write_comp = 0;
    } else if (port == VGA_DAC_READ_INDEX) {
        g_dac_read_index = v;
        g_dac_read_comp = 0;
    } else if (port == VGA_DAC_DATA) {
        g_dac_palette[g_dac_write_index & 0xff][g_dac_write_comp] = (unsigned char)(v & 0x3f);
        ++g_dac_write_comp;
        if (g_dac_write_comp >= 3) {
            g_dac_write_comp = 0;
            g_dac_write_index = (g_dac_write_index + 1) & 0xff;
        }
    }
}

int platform_video_dac_inp(unsigned port)
{
    if (port == VGA_DAC_DATA) {
        int val = g_dac_palette[g_dac_read_index & 0xff][g_dac_read_comp];
        ++g_dac_read_comp;
        if (g_dac_read_comp >= 3) {
            g_dac_read_comp = 0;
            g_dac_read_index = (g_dac_read_index + 1) & 0xff;
        }
        return val;
    }
    return 0;
}

/* --- Game-facing video functions --- */

void set_vga_mode(void)
{
    platform_video_set_mode(320, 200);
}

void set_svga_mode(void)
{
    platform_video_set_mode(640, 480);
}

void set_video_mode_640x480(void)
{
    platform_video_set_mode(640, 480);
}

void set_vesa_640x480(void)
{
    platform_video_set_mode(640, 480);
}

void set_vga_mode_13h(void)
{
    platform_video_set_mode(320, 200);
}

void wait_vga_retrace(void)
{
    wait_vertical_retrace();
}

void restore_text_mode(void)
{
    /* No-op in windowed SDL2 mode. */
}

void clear_vga(void)
{
    if (sdl_vga_framebuffer) {
        memset(sdl_vga_framebuffer, 0, (size_t)(g_mode_width * g_mode_height));
    }
    platform_video_present();
}

void set_palette_bgr(unsigned char blue, unsigned char green, unsigned char red, unsigned char index)
{
    g_dac_palette[index][0] = (unsigned char)(red & 0x3f);
    g_dac_palette[index][1] = (unsigned char)(green & 0x3f);
    g_dac_palette[index][2] = (unsigned char)(blue & 0x3f);
}

void set_video_bank(int bank)
{
    g_cur_bank = bank;
}

void present_menu_buffer(void)
{
    if (menu_screen_buffer && sdl_vga_framebuffer) {
        memcpy(sdl_vga_framebuffer, menu_screen_buffer, 640 * 480);
    }
    platform_pump_events();
    platform_video_present();
}

void present_title_buffer(void)
{
    if (menu_screen_buffer && sdl_vga_framebuffer) {
        memcpy(sdl_vga_framebuffer, menu_screen_buffer, 640 * 480);
    }
    platform_pump_events();
    platform_video_present();
}

void present_lower_banks(void)
{
    /* Original VESA banks 3 and 4: offset 3 * 65536 (196608) through 307200. */
    if (menu_screen_buffer && sdl_vga_framebuffer) {
        memcpy(sdl_vga_framebuffer + 3 * 65536, menu_screen_buffer + 3 * 65536,
               640 * 480 - 3 * 65536);
    }
    platform_pump_events();
    platform_video_present();
}

void present_menu_rectangle_sdl(int offset, const unsigned char *pixels, int width, int height)
{
    int row;
    int y = offset / 640;
    int x = offset % 640;

    if (!pixels || !sdl_vga_framebuffer)
        return;
    for (row = 0; row < height; ++row) {
        int dy = y + row;
        if (dy < 0 || dy >= 480)
            continue;
        if (x >= 0 && x + width <= 640) {
            memcpy(sdl_vga_framebuffer + dy * 640 + x, pixels + row * 640, (size_t)width);
        }
    }
    platform_pump_events();
    platform_video_present();
}
