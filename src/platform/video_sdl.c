#include "platform.h"
#include "drally.h"
#include "vga.h"
#ifdef DRALLY_HAS_APP_ICON
#include "app_icon_rgba.h"
#endif
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __vita__
#include <malloc.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/dmac.h>
#endif

unsigned char *sdl_vga_framebuffer = NULL;

static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_texture = NULL;
#ifdef __vita__
static SDL_Texture *g_textures[2] = { NULL, NULL };
static int g_tex_index = 0;
static uint16_t *g_rgb565_buffer = NULL;
static uint16_t g_rgb565_lut[256];
#elif defined(__PSP__)
#include <malloc.h>
/* PSP LCD is 480x272 and free VRAM (~960 KB) only fits one 512x512 BGR565
 * texture (512 KB). For modes wider than 512 (640x480 menus), downscale into
 * a single VRAM-resident 480x272 texture during the LUT pass so menus upload
 * ~3x fewer pixels in one pass and stay at 60 FPS. */
static SDL_Texture *g_psp_texture = NULL;
static int g_psp_downscale = 0;
static SDL_Rect g_psp_vis_rect = { 0, 0, 480, 272 };
static uint16_t g_psp_x_map[480];
static uint16_t g_psp_y_map[272];
static uint16_t *g_bgr565_buffer = NULL;
static uint16_t g_bgr565_lut[256];
#else
static uint32_t *g_rgba_buffer = NULL;
static uint32_t g_rgba_lut[256];
#endif

static int g_mode_width = 640;
static int g_mode_height = 480;
static int g_cur_bank = 0;
static PlatformScalingMode g_scaling_mode = PLATFORM_SCALING_ASPECT_FIT;
static int g_show_fps = 0;
static PlatformWindowMode g_window_mode = PLATFORM_WINDOW_BORDERLESS;
static int g_window_shown = 0;
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
static int g_applying_window_mode = 0;
static int g_pending_windowed_resize = 0;
static int g_windowed_w = 1280;
static int g_windowed_h = 960;

#define MAX_VIDEO_RESOLUTIONS 64
static SDL_DisplayMode g_display_modes[MAX_VIDEO_RESOLUTIONS];
static int g_resolution_count = 0;
static int g_resolution_index = 0;
#endif
static uint64_t g_fps_window_start_ms = 0;
static unsigned g_fps_window_frames = 0;
static unsigned g_fps_display_value = 0;
static SDL_Rect g_window_viewport = {0, 0, 640, 480};

/* 256-entry 6-bit VGA DAC palette (0..63 per channel). */
static unsigned char g_dac_palette[256][3];
static int g_dac_write_index = 0;
static int g_dac_write_comp = 0;
static int g_dac_read_index = 0;
static int g_dac_read_comp = 0;
static int g_palette_dirty = 1;
static int g_full_dirty = 1;
static int g_rect_dirty = 0;
static int g_dirty_x0 = 0;
static int g_dirty_y0 = 0;
static int g_dirty_x1 = 0;
static int g_dirty_y1 = 0;
static uint64_t g_last_present_ms = 0;
#ifdef DRALLY_VITA_DIAGNOSTICS
static uint64_t g_diag_last_report_ms = 0;
static unsigned g_diag_full_presents = 0;
static unsigned g_diag_part_presents = 0;
static uint64_t g_diag_lock_us = 0;
static uint64_t g_diag_conv_us = 0;
static uint64_t g_diag_draw_us = 0;
static uint64_t g_diag_swap_us = 0;
static uint64_t g_diag_gap_us = 0;
static uint64_t g_diag_prev_t4 = 0;

static void diag_record_present(int is_part, uint64_t t0, uint64_t t1, uint64_t t2, uint64_t t3, uint64_t t4)
{
    uint64_t freq = SDL_GetPerformanceFrequency();
    uint64_t now_ms = SDL_GetTicks64();
    if (freq > 0) {
        if (g_diag_prev_t4 != 0 && t0 > g_diag_prev_t4)
            g_diag_gap_us += ((t0 - g_diag_prev_t4) * 1000000ULL) / freq;
        g_diag_prev_t4 = t4;
        g_diag_lock_us += ((t1 - t0) * 1000000ULL) / freq;
        g_diag_conv_us += ((t2 - t1) * 1000000ULL) / freq;
        g_diag_draw_us += ((t3 - t2) * 1000000ULL) / freq;
        g_diag_swap_us += ((t4 - t3) * 1000000ULL) / freq;
    }
    if (is_part)
        ++g_diag_part_presents;
    else
        ++g_diag_full_presents;

    if (g_diag_last_report_ms == 0) {
        g_diag_last_report_ms = now_ms;
    } else if (now_ms - g_diag_last_report_ms >= 1000u) {
        unsigned total = g_diag_full_presents + g_diag_part_presents;
        if (total > 0) {
            fprintf(stderr,
                    "[perf] %dx%d fps=%u (full=%u part=%u) avg_us: conv=%u copy=%u draw=%u swap=%u gap=%u\n",
                    g_mode_width, g_mode_height, total,
                    g_diag_full_presents, g_diag_part_presents,
                    (unsigned)(g_diag_lock_us / total),
                    (unsigned)(g_diag_conv_us / total),
                    (unsigned)(g_diag_draw_us / total),
                    (unsigned)(g_diag_swap_us / total),
                    (unsigned)(g_diag_gap_us / total));
            fflush(stderr);
        }
        g_diag_last_report_ms = now_ms;
        g_diag_full_presents = 0;
        g_diag_part_presents = 0;
        g_diag_lock_us = 0;
        g_diag_conv_us = 0;
        g_diag_draw_us = 0;
        g_diag_swap_us = 0;
        g_diag_gap_us = 0;
    }
}
#endif

#if !defined(__vita__) && !defined(__PSP__)
static unsigned char dac6_to_8(unsigned char v)
{
    v &= 0x3f;
    return (unsigned char)((v << 2) | (v >> 4));
}
#endif

#ifdef __PSP__
static void psp_update_downscale_maps(void)
{
    int x0, y0, x1, y1, vis_w, vis_h, i;

    if (!g_psp_downscale || g_window_viewport.w <= 0 || g_window_viewport.h <= 0)
        return;

    x0 = g_window_viewport.x < 0 ? 0 : g_window_viewport.x;
    y0 = g_window_viewport.y < 0 ? 0 : g_window_viewport.y;
    x1 = g_window_viewport.x + g_window_viewport.w;
    y1 = g_window_viewport.y + g_window_viewport.h;
    if (x1 > 480) x1 = 480;
    if (y1 > 272) y1 = 272;
    vis_w = x1 - x0;
    vis_h = y1 - y0;
    if (vis_w <= 0 || vis_h <= 0)
        return;

    g_psp_vis_rect.x = x0;
    g_psp_vis_rect.y = y0;
    g_psp_vis_rect.w = vis_w;
    g_psp_vis_rect.h = vis_h;

    for (i = 0; i < vis_w; ++i) {
        int sx = ((x0 + i - g_window_viewport.x) * g_mode_width) / g_window_viewport.w;
        if (sx < 0) sx = 0;
        if (sx >= g_mode_width) sx = g_mode_width - 1;
        g_psp_x_map[i] = (uint16_t)sx;
    }
    for (i = 0; i < vis_h; ++i) {
        int sy = ((y0 + i - g_window_viewport.y) * g_mode_height) / g_window_viewport.h;
        if (sy < 0) sy = 0;
        if (sy >= g_mode_height) sy = g_mode_height - 1;
        g_psp_y_map[i] = (uint16_t)sy;
    }
    g_full_dirty = 1;
}
#endif

void platform_video_update_viewport(void)
{
    int out_w = 0;
    int out_h = 0;
    float texture_aspect;
    float screen_aspect;
    int preserve_width;

    if (!g_renderer)
        return;

    SDL_GetRendererOutputSize(g_renderer, &out_w, &out_h);
    if (out_w <= 0 || out_h <= 0 || g_mode_width <= 0 || g_mode_height <= 0)
        return;

    if (g_scaling_mode == PLATFORM_SCALING_FULLSCREEN) {
        g_window_viewport.x = 0;
        g_window_viewport.y = 0;
        g_window_viewport.w = out_w;
        g_window_viewport.h = out_h;
#ifdef __PSP__
        psp_update_downscale_maps();
#endif
        return;
    }

    if (g_scaling_mode == PLATFORM_SCALING_INTEGER) {
        int factor_x = out_w / g_mode_width;
        int factor_y = out_h / g_mode_height;
        int factor = factor_x < factor_y ? factor_x : factor_y;
        if (factor >= 1) {
            g_window_viewport.w = g_mode_width * factor;
            g_window_viewport.h = g_mode_height * factor;
            g_window_viewport.x = (out_w - g_window_viewport.w) / 2;
            g_window_viewport.y = (out_h - g_window_viewport.h) / 2;
#ifdef __PSP__
            psp_update_downscale_maps();
#endif
            return;
        }
    }

    if (g_scaling_mode == PLATFORM_SCALING_ASPECT_CORRECT) {
        texture_aspect = (g_mode_width == 640 && g_mode_height == 480)
            ? (4.0f / 3.0f)
            : ((float)g_mode_width / ((float)g_mode_height * 1.2f));
    } else {
        texture_aspect = (float)g_mode_width / (float)g_mode_height;
    }
    screen_aspect = (float)out_w / (float)out_h;
    preserve_width = (texture_aspect > screen_aspect);

    if (g_scaling_mode == PLATFORM_SCALING_ASPECT_FILL) {
        preserve_width = !preserve_width;
    }

    if (preserve_width) {
        g_window_viewport.w = out_w;
        g_window_viewport.h = (int)((float)out_w / texture_aspect + 0.5f);
        g_window_viewport.x = 0;
        g_window_viewport.y = (out_h - g_window_viewport.h) / 2;
    } else {
        g_window_viewport.h = out_h;
        g_window_viewport.w = (int)((float)out_h * texture_aspect + 0.5f);
        g_window_viewport.x = (out_w - g_window_viewport.w) / 2;
        g_window_viewport.y = 0;
    }
#ifdef __PSP__
    psp_update_downscale_maps();
#endif
}

PlatformScalingMode platform_video_get_scaling_mode(void)
{
    return g_scaling_mode;
}

void platform_video_set_scaling_mode(PlatformScalingMode mode)
{
    if (mode < 0 || mode >= PLATFORM_SCALING_COUNT)
        mode = PLATFORM_SCALING_ASPECT_FIT;
    if (mode == g_scaling_mode)
        return;
    g_scaling_mode = mode;
    platform_video_update_viewport();
    if (g_renderer && g_texture) {
        platform_video_present();
    }
}

const char *platform_video_scaling_mode_name(PlatformScalingMode mode)
{
    switch (mode) {
    case PLATFORM_SCALING_INTEGER:
        return "Integer";
    case PLATFORM_SCALING_ASPECT_FIT:
        return "Normal";
    case PLATFORM_SCALING_ASPECT_CORRECT:
        return "4:3";
    case PLATFORM_SCALING_ASPECT_FILL:
        return "Zoom";
    case PLATFORM_SCALING_FULLSCREEN:
        return "Fullscreen";
    default:
        return "Normal";
    }
}

int platform_video_get_show_fps(void)
{
    return g_show_fps;
}

void platform_video_set_show_fps(int enabled)
{
    int next = enabled ? 1 : 0;
    if (next == g_show_fps)
        return;
    g_show_fps = next;
    g_fps_window_start_ms = 0;
    g_fps_window_frames = 0;
    g_fps_display_value = 0;
    if (g_renderer) {
        g_full_dirty = 1;
    }
}

int platform_video_supports_window_mode(void)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return 0;
#else
    return 1;
#endif
}

#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
static void init_resolution_list(void)
{
    SDL_DisplayMode desktop;
    SDL_Rect usable;
    int display_idx = 0;
    int num_modes;
    int i, j;
    int default_idx = 0;

    if (SDL_GetDisplayUsableBounds(display_idx, &usable) == 0 && usable.w > 0 && usable.h > 0) {
        if (usable.w >= 1280 && usable.h >= 960) {
            g_windowed_w = 1280;
            g_windowed_h = 960;
        } else if (usable.w >= 960 && usable.h >= 720) {
            g_windowed_w = 960;
            g_windowed_h = 720;
        } else {
            g_windowed_w = 640;
            g_windowed_h = 480;
        }
    }

    g_resolution_count = 0;
    num_modes = SDL_GetNumDisplayModes(display_idx);
    for (i = 0; i < num_modes && g_resolution_count < MAX_VIDEO_RESOLUTIONS; ++i) {
        SDL_DisplayMode dm;
        int duplicate = 0;
        if (SDL_GetDisplayMode(display_idx, i, &dm) != 0)
            continue;
        if (dm.w < 640 || dm.h < 480)
            continue;
        for (j = 0; j < g_resolution_count; ++j) {
            if (g_display_modes[j].w == dm.w && g_display_modes[j].h == dm.h) {
                duplicate = 1;
                break;
            }
        }
        if (!duplicate) {
            g_display_modes[g_resolution_count++] = dm;
        }
    }

    if (g_resolution_count == 0) {
        if (SDL_GetDesktopDisplayMode(display_idx, &desktop) == 0 && desktop.w > 0 && desktop.h > 0) {
            g_display_modes[0] = desktop;
            g_resolution_count = 1;
        } else {
            memset(&g_display_modes[0], 0, sizeof(g_display_modes[0]));
            g_display_modes[0].w = 640;
            g_display_modes[0].h = 480;
            g_resolution_count = 1;
        }
    }

    if (SDL_GetDesktopDisplayMode(display_idx, &desktop) == 0) {
        for (i = 0; i < g_resolution_count; ++i) {
            if (g_display_modes[i].w == desktop.w && g_display_modes[i].h == desktop.h) {
                default_idx = i;
                break;
            }
        }
    }
    g_resolution_index = default_idx;
}

static void apply_window_mode_and_size(void)
{
    Uint32 cur_flags;
    int is_borderless;
    int is_exclusive;

    if (!g_window || !g_window_shown)
        return;

    cur_flags = SDL_GetWindowFlags(g_window);
    is_borderless = ((cur_flags & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN_DESKTOP);
    is_exclusive = (!is_borderless && ((cur_flags & SDL_WINDOW_FULLSCREEN) != 0));

    g_applying_window_mode = 1;
    if (g_window_mode == PLATFORM_WINDOW_BORDERLESS) {
        g_pending_windowed_resize = 0;
        if (is_exclusive) {
            SDL_SetWindowFullscreen(g_window, 0);
        }
        SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    } else if (g_window_mode == PLATFORM_WINDOW_FULLSCREEN) {
        g_pending_windowed_resize = 0;
        if (is_borderless) {
            SDL_SetWindowFullscreen(g_window, 0);
        }
        if (g_resolution_count > 0) {
            SDL_SetWindowDisplayMode(g_window, &g_display_modes[g_resolution_index]);
        }
        SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN);
    } else {
        g_pending_windowed_resize = 1;
        SDL_SetWindowFullscreen(g_window, 0);
        SDL_RestoreWindow(g_window);
        SDL_SetWindowSize(g_window, g_windowed_w, g_windowed_h);
        SDL_SetWindowPosition(g_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
    g_applying_window_mode = 0;
    platform_video_update_viewport();
    if (g_renderer && g_texture) {
        platform_video_present();
    }
}

static void ensure_window_shown(void)
{
    if (!g_window || g_window_shown)
        return;
    g_window_shown = 1;
    g_applying_window_mode = 1;
    SDL_SetWindowSize(g_window, g_windowed_w, g_windowed_h);
    SDL_SetWindowPosition(g_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(g_window);
    if (g_window_mode == PLATFORM_WINDOW_BORDERLESS) {
        SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN_DESKTOP);
    } else if (g_window_mode == PLATFORM_WINDOW_FULLSCREEN) {
        if (g_resolution_count > 0) {
            SDL_SetWindowDisplayMode(g_window, &g_display_modes[g_resolution_index]);
        }
        SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN);
    }
    g_applying_window_mode = 0;
    platform_video_update_viewport();
}
#endif

PlatformWindowMode platform_video_default_window_mode(void)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return PLATFORM_WINDOW_BORDERLESS;
#else
    return platform_is_handheld() ? PLATFORM_WINDOW_BORDERLESS : PLATFORM_WINDOW_WINDOWED;
#endif
}

PlatformWindowMode platform_video_get_window_mode(void)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return PLATFORM_WINDOW_BORDERLESS;
#else
    return g_window_mode;
#endif
}

void platform_video_set_window_mode(PlatformWindowMode mode)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    (void)mode;
#else
    if (mode < 0 || mode >= PLATFORM_WINDOW_MODE_COUNT)
        mode = platform_video_default_window_mode();
    if (mode == g_window_mode)
        return;
    g_window_mode = mode;
    apply_window_mode_and_size();
#endif
}

const char *platform_video_window_mode_name(PlatformWindowMode mode)
{
    switch (mode) {
    case PLATFORM_WINDOW_BORDERLESS:
        return "Borderless";
    case PLATFORM_WINDOW_FULLSCREEN:
        return "Fullscreen";
    case PLATFORM_WINDOW_WINDOWED:
        return "Windowed";
    default:
        return "Borderless";
    }
}

int platform_video_get_resolution_count(void)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return 0;
#else
    return g_resolution_count;
#endif
}

int platform_video_get_resolution_index(void)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    return 0;
#else
    return g_resolution_index;
#endif
}

void platform_video_set_resolution_index(int index)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    (void)index;
#else
    if (g_resolution_count <= 0)
        return;
    index %= g_resolution_count;
    if (index < 0)
        index += g_resolution_count;
    if (index == g_resolution_index)
        return;
    g_resolution_index = index;
    if (g_window && g_window_shown && g_window_mode == PLATFORM_WINDOW_FULLSCREEN) {
        SDL_DisplayMode cur;
        int display_idx = SDL_GetWindowDisplayIndex(g_window);
        if (display_idx < 0)
            display_idx = 0;
        g_applying_window_mode = 1;
        SDL_SetWindowDisplayMode(g_window, &g_display_modes[g_resolution_index]);
        if (SDL_GetCurrentDisplayMode(display_idx, &cur) != 0 ||
            cur.w != g_display_modes[g_resolution_index].w ||
            cur.h != g_display_modes[g_resolution_index].h) {
            SDL_SetWindowFullscreen(g_window, 0);
            SDL_SetWindowDisplayMode(g_window, &g_display_modes[g_resolution_index]);
            SDL_SetWindowFullscreen(g_window, SDL_WINDOW_FULLSCREEN);
        }
        g_applying_window_mode = 0;
        platform_video_update_viewport();
        if (g_renderer && g_texture) {
            platform_video_present();
        }
    }
#endif
}

void platform_video_get_resolution(int *out_w, int *out_h)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    if (out_w) *out_w = 0;
    if (out_h) *out_h = 0;
#else
    int w = (g_resolution_count > 0) ? g_display_modes[g_resolution_index].w : 640;
    int h = (g_resolution_count > 0) ? g_display_modes[g_resolution_index].h : 480;
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
#endif
}

void platform_video_set_resolution(int width, int height)
{
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    (void)width;
    (void)height;
#else
    int i;
    if (width <= 0 || height <= 0 || g_resolution_count <= 0)
        return;
    for (i = 0; i < g_resolution_count; ++i) {
        if (g_display_modes[i].w == width && g_display_modes[i].h == height) {
            platform_video_set_resolution_index(i);
            return;
        }
    }
#endif
}

static void video_fps_update_and_draw(void)
{
    static const unsigned char font3x5[13][5] = {
        {7, 5, 5, 5, 7}, /* 0 */
        {2, 6, 2, 2, 7}, /* 1 */
        {7, 1, 7, 4, 7}, /* 2 */
        {7, 1, 7, 1, 7}, /* 3 */
        {5, 5, 7, 1, 1}, /* 4 */
        {7, 4, 7, 1, 7}, /* 5 */
        {7, 4, 7, 5, 7}, /* 6 */
        {7, 1, 1, 2, 2}, /* 7 */
        {7, 5, 7, 5, 7}, /* 8 */
        {7, 5, 7, 1, 7}, /* 9 */
        {7, 4, 6, 4, 4}, /* F */
        {7, 5, 7, 4, 4}, /* P */
        {7, 4, 7, 1, 7}  /* S */
    };
    uint64_t now_ms = SDL_GetTicks64();
    char buf[16];
    int len, i, r, c;
    int scale;
    int out_w = 0, out_h = 0;
    int pad_x, pad_y, bg_w, bg_h, x0, y0;
    SDL_Rect bg;

    if (!g_show_fps || !g_renderer)
        return;

    if (g_fps_window_start_ms == 0) {
        g_fps_window_start_ms = now_ms;
        g_fps_window_frames = 1;
    } else {
        uint64_t elapsed;
        ++g_fps_window_frames;
        elapsed = now_ms - g_fps_window_start_ms;
        if (elapsed >= 500u) {
            g_fps_display_value = (unsigned)((g_fps_window_frames * 1000ULL + elapsed / 2ULL) / elapsed);
            g_fps_window_start_ms = now_ms;
            g_fps_window_frames = 0;
        }
    }

    SDL_GetRendererOutputSize(g_renderer, &out_w, &out_h);
    scale = (out_h >= 900) ? 4 : (out_h >= 500 ? 3 : 2);
    snprintf(buf, sizeof(buf), "%u FPS", g_fps_display_value);
    len = (int)strlen(buf);

    pad_x = scale * 2;
    pad_y = scale * 2;
    bg_w = len * 4 * scale - scale + pad_x * 2;
    bg_h = 5 * scale + pad_y * 2;
    x0 = g_window_viewport.x + scale * 3;
    y0 = g_window_viewport.y + scale * 3;

    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 180);
    bg.x = x0;
    bg.y = y0;
    bg.w = bg_w;
    bg.h = bg_h;
    SDL_RenderFillRect(g_renderer, &bg);

    SDL_SetRenderDrawColor(g_renderer, 255, 235, 64, 255);
    {
        SDL_Rect rects[16 * 15];
        int rect_count = 0;
        for (i = 0; i < len; ++i) {
            int glyph = -1;
            char ch = buf[i];
            if (ch >= '0' && ch <= '9')
                glyph = ch - '0';
            else if (ch == 'F')
                glyph = 10;
            else if (ch == 'P')
                glyph = 11;
            else if (ch == 'S')
                glyph = 12;
            if (glyph < 0)
                continue;
            for (r = 0; r < 5; ++r) {
                unsigned char bits = font3x5[glyph][r];
                for (c = 0; c < 3; ++c) {
                    if ((bits & (4 >> c)) && rect_count < (int)(sizeof(rects) / sizeof(rects[0]))) {
                        rects[rect_count].x = x0 + pad_x + (i * 4 + c) * scale;
                        rects[rect_count].y = y0 + pad_y + r * scale;
                        rects[rect_count].w = scale;
                        rects[rect_count].h = scale;
                        ++rect_count;
                    }
                }
            }
        }
        if (rect_count > 0) {
            SDL_RenderFillRects(g_renderer, rects, rect_count);
        }
    }
    SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_NONE);
}

static int window_resize_event_watcher(void *userdata, SDL_Event *event)
{
    (void)userdata;
    if (event->type == SDL_WINDOWEVENT &&
        (event->window.event == SDL_WINDOWEVENT_RESIZED ||
         event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
        if (g_window && g_window_shown && !g_applying_window_mode) {
            Uint32 flags = SDL_GetWindowFlags(g_window);
            int is_borderless = ((flags & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN_DESKTOP);
            int is_exclusive = (!is_borderless && ((flags & SDL_WINDOW_FULLSCREEN) != 0));
            if (g_pending_windowed_resize && !is_borderless && !is_exclusive) {
                int cur_w = 0, cur_h = 0;
                g_pending_windowed_resize = 0;
                SDL_GetWindowSize(g_window, &cur_w, &cur_h);
                if (cur_w != g_windowed_w || cur_h != g_windowed_h) {
                    g_applying_window_mode = 1;
                    SDL_SetWindowSize(g_window, g_windowed_w, g_windowed_h);
                    SDL_SetWindowPosition(g_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
                    g_applying_window_mode = 0;
                }
            } else if (!is_borderless && !is_exclusive && !(flags & SDL_WINDOW_MAXIMIZED)) {
                int cur_w = 0, cur_h = 0;
                SDL_GetWindowSize(g_window, &cur_w, &cur_h);
                if (cur_w >= 640 && cur_h >= 480) {
                    g_windowed_w = cur_w;
                    g_windowed_h = cur_h;
                }
            }
            if (!g_pending_windowed_resize) {
                if (is_borderless)
                    g_window_mode = PLATFORM_WINDOW_BORDERLESS;
                else if (is_exclusive)
                    g_window_mode = PLATFORM_WINDOW_FULLSCREEN;
                else
                    g_window_mode = PLATFORM_WINDOW_WINDOWED;
            }
        }
#endif
        platform_video_update_viewport();
        platform_video_present();
    }
    return 0;
}

static void recreate_texture(int width, int height)
{
    if (!g_renderer)
        return;
#ifdef __vita__
    if (g_textures[0]) {
        SDL_DestroyTexture(g_textures[0]);
        g_textures[0] = NULL;
    }
    if (g_textures[1]) {
        SDL_DestroyTexture(g_textures[1]);
        g_textures[1] = NULL;
    }
    g_mode_width = width;
    g_mode_height = height;
    g_textures[0] = SDL_CreateTexture(
        g_renderer,
        SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING,
        width,
        height);
    g_textures[1] = SDL_CreateTexture(
        g_renderer,
        SDL_PIXELFORMAT_RGB565,
        SDL_TEXTUREACCESS_STREAMING,
        width,
        height);
    g_tex_index = 0;
    g_texture = g_textures[0];
#elif defined(__PSP__)
    if (g_psp_texture) {
        SDL_DestroyTexture(g_psp_texture);
        g_psp_texture = NULL;
    }
    g_mode_width = width;
    g_mode_height = height;
    if (width > 512) {
        g_psp_downscale = 1;
        g_psp_texture = SDL_CreateTexture(
            g_renderer,
            SDL_PIXELFORMAT_BGR565,
            SDL_TEXTUREACCESS_STREAMING,
            480,
            272);
    } else {
        g_psp_downscale = 0;
        g_psp_texture = SDL_CreateTexture(
            g_renderer,
            SDL_PIXELFORMAT_BGR565,
            SDL_TEXTUREACCESS_STREAMING,
            width,
            height);
    }
    g_texture = g_psp_texture;
#else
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
#endif
    g_palette_dirty = 1;
    g_full_dirty = 1;
    g_rect_dirty = 0;
    platform_video_update_viewport();
}

int platform_video_init(void)
{
    SDL_Rect usable;
    int win_w = 640;
    int win_h = 480;

    if (!sdl_vga_framebuffer) {
        sdl_vga_framebuffer = (unsigned char *)calloc(1, 640 * 480);
        if (!sdl_vga_framebuffer)
            return -1;
    }
#ifdef __vita__
    if (!g_rgb565_buffer) {
        g_rgb565_buffer = (uint16_t *)memalign(64, 640 * 480 * sizeof(uint16_t));
        if (!g_rgb565_buffer)
            return -1;
        memset(g_rgb565_buffer, 0, 640 * 480 * sizeof(uint16_t));
    }
#elif defined(__PSP__)
    if (!g_bgr565_buffer) {
        g_bgr565_buffer = (uint16_t *)memalign(64, 480 * 272 * sizeof(uint16_t));
        if (!g_bgr565_buffer)
            return -1;
        memset(g_bgr565_buffer, 0, 480 * 272 * sizeof(uint16_t));
    }
#else
    if (!g_rgba_buffer) {
        g_rgba_buffer = (uint32_t *)calloc(640 * 480, sizeof(uint32_t));
        if (!g_rgba_buffer)
            return -1;
    }
#endif

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");

#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
    (void)usable;
#ifdef __vita__
    win_w = 960;
    win_h = 544;
#elif defined(__PSP__)
    win_w = 480;
    win_h = 272;
#else
    win_w = 1280;
    win_h = 720;
#endif
    g_window = SDL_CreateWindow(
        "Open Death Rally",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        win_w,
        win_h,
        SDL_WINDOW_FULLSCREEN);
    g_window_shown = 1;
#else
    (void)usable;
    g_window_mode = platform_video_default_window_mode();
    init_resolution_list();
    win_w = g_windowed_w;
    win_h = g_windowed_h;

    g_window = SDL_CreateWindow(
        "Open Death Rally",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        win_w,
        win_h,
        SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    g_window_shown = 0;
#endif
    if (!g_window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return -1;
    }
#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
    SDL_SetWindowMinimumSize(g_window, 640, 480);
#if defined(DRALLY_HAS_APP_ICON) && !defined(__APPLE__)
    {
        SDL_Surface *icon_surface = SDL_CreateRGBSurfaceWithFormatFrom(
            (void *)drally_app_icon_rgba,
            DRALLY_APP_ICON_WIDTH,
            DRALLY_APP_ICON_HEIGHT,
            32,
            DRALLY_APP_ICON_WIDTH * 4,
            SDL_PIXELFORMAT_RGBA32);
        if (icon_surface) {
            SDL_SetWindowIcon(g_window, icon_surface);
            SDL_FreeSurface(icon_surface);
        }
    }
#endif
#endif

#ifdef __vita__
    /* VitaSDK's sdl2_vitagl lists opengles2 before VITA gxm; force native GXM
     * so RGB565 streaming textures map directly to VRAM with zero glTexSubImage2D
     * or software pixel-format conversion overhead. Explicitly keep render
     * batching on, since setting SDL_HINT_RENDER_DRIVER otherwise disables it
     * and forces a full sceGxmBeginScene/sceGxmEndScene pass per draw call. */
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "VITA gxm");
    SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1");
#endif
    g_renderer = SDL_CreateRenderer(
        g_window,
        -1,
#if defined(__SWITCH__) || defined(__vita__) || defined(__PSP__)
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
#else
        SDL_RENDERER_ACCELERATED
#endif
    );
    if (!g_renderer) {
        g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!g_renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        return -1;
    }
#ifdef DRALLY_VITA_DIAGNOSTICS
    {
        SDL_RendererInfo rinfo;
        if (SDL_GetRendererInfo(g_renderer, &rinfo) == 0) {
            fprintf(stderr, "[video] renderer=%s flags=0x%x\n",
                    rinfo.name ? rinfo.name : "?", rinfo.flags);
            fflush(stderr);
        }
    }
#endif

    recreate_texture(640, 480);
    SDL_AddEventWatch(window_resize_event_watcher, g_window);
    memset(g_dac_palette, 0, sizeof(g_dac_palette));
    return 0;
}

void platform_video_shutdown(void)
{
    if (g_window) {
        SDL_DelEventWatch(window_resize_event_watcher, g_window);
    }
#ifdef __vita__
    if (g_textures[0]) {
        SDL_DestroyTexture(g_textures[0]);
        g_textures[0] = NULL;
    }
    if (g_textures[1]) {
        SDL_DestroyTexture(g_textures[1]);
        g_textures[1] = NULL;
    }
    g_texture = NULL;
#elif defined(__PSP__)
    if (g_psp_texture) {
        SDL_DestroyTexture(g_psp_texture);
        g_psp_texture = NULL;
    }
    g_psp_downscale = 0;
    g_texture = NULL;
#else
    if (g_texture) {
        SDL_DestroyTexture(g_texture);
        g_texture = NULL;
    }
#endif
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = NULL;
    }
    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = NULL;
    }
    g_window_shown = 0;
#ifdef __vita__
    free(g_rgb565_buffer);
    g_rgb565_buffer = NULL;
#elif defined(__PSP__)
    free(g_bgr565_buffer);
    g_bgr565_buffer = NULL;
#else
    free(g_rgba_buffer);
    g_rgba_buffer = NULL;
#endif
    free(sdl_vga_framebuffer);
    sdl_vga_framebuffer = NULL;
}

void platform_video_set_mode(int width, int height)
{
#ifdef DRALLY_VITA_DIAGNOSTICS
    fprintf(stderr, "[mode] %dx%d\n", width, height);
    fflush(stderr);
#endif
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

static void rebuild_rgba_lut_if_needed(void)
{
    int i;
    if (!g_palette_dirty)
        return;
#ifdef __vita__
    for (i = 0; i < 256; ++i) {
        uint16_t r = (uint16_t)((g_dac_palette[i][0] >> 1) & 0x1fu);
        uint16_t g = (uint16_t)(g_dac_palette[i][1] & 0x3fu);
        uint16_t b = (uint16_t)((g_dac_palette[i][2] >> 1) & 0x1fu);
        g_rgb565_lut[i] = (uint16_t)((r << 11) | (g << 5) | b);
    }
#elif defined(__PSP__)
    for (i = 0; i < 256; ++i) {
        uint16_t r = (uint16_t)((g_dac_palette[i][0] >> 1) & 0x1fu);
        uint16_t g = (uint16_t)(g_dac_palette[i][1] & 0x3fu);
        uint16_t b = (uint16_t)((g_dac_palette[i][2] >> 1) & 0x1fu);
        g_bgr565_lut[i] = (uint16_t)((b << 11) | (g << 5) | r);
    }
#else
    for (i = 0; i < 256; ++i) {
        uint32_t r = dac6_to_8(g_dac_palette[i][0]);
        uint32_t g = dac6_to_8(g_dac_palette[i][1]);
        uint32_t b = dac6_to_8(g_dac_palette[i][2]);
        g_rgba_lut[i] = 0xff000000u | (r << 16) | (g << 8) | b;
    }
#endif
    g_palette_dirty = 0;
}

void platform_video_mark_dirty_rect(int x, int y, int w, int h)
{
    int x0 = x;
    int y0 = y;
    int x1 = x + w;
    int y1 = y + h;

    if (w <= 0 || h <= 0)
        return;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > g_mode_width) x1 = g_mode_width;
    if (y1 > g_mode_height) y1 = g_mode_height;
    if (x0 >= x1 || y0 >= y1)
        return;

    if (!g_rect_dirty) {
        g_dirty_x0 = x0;
        g_dirty_y0 = y0;
        g_dirty_x1 = x1;
        g_dirty_y1 = y1;
        g_rect_dirty = 1;
    } else {
        if (x0 < g_dirty_x0) g_dirty_x0 = x0;
        if (y0 < g_dirty_y0) g_dirty_y0 = y0;
        if (x1 > g_dirty_x1) g_dirty_x1 = x1;
        if (y1 > g_dirty_y1) g_dirty_y1 = y1;
    }
}

void platform_video_present(void)
{
#ifdef DRALLY_VITA_DIAGNOSTICS
    uint64_t t0 = SDL_GetPerformanceCounter(), t1 = t0, t2 = t0, t3 = t0, t4 = t0;
#endif
#ifdef __vita__
    void *pixels = NULL;
    int pitch = 0;
    int count;
    int row;
    const uint32_t *src32;
    uint32_t *dst32;
    const uint16_t *lut = g_rgb565_lut;

    if (!g_renderer || !g_textures[0] || !g_textures[1] || !sdl_vga_framebuffer || !g_rgb565_buffer)
        return;

    rebuild_rgba_lut_if_needed();

    /* Convert 8-bit indexed -> RGB565 in cached RAM (4 pixels/iter) before burst copy to CDRAM. */
    count = (g_mode_width * g_mode_height) >> 2;
    src32 = (const uint32_t *)sdl_vga_framebuffer;
    dst32 = (uint32_t *)g_rgb565_buffer;
    while (count--) {
        uint32_t idx = *src32++;
        uint32_t p0 = lut[idx & 0xffu];
        uint32_t p1 = lut[(idx >> 8) & 0xffu];
        uint32_t p2 = lut[(idx >> 16) & 0xffu];
        uint32_t p3 = lut[idx >> 24];
        dst32[0] = p0 | (p1 << 16);
        dst32[1] = p2 | (p3 << 16);
        dst32 += 2;
    }
#ifdef DRALLY_VITA_DIAGNOSTICS
    t1 = SDL_GetPerformanceCounter();
#endif

    g_tex_index ^= 1;
    g_texture = g_textures[g_tex_index];
    if (SDL_LockTexture(g_texture, NULL, &pixels, &pitch) == 0) {
        size_t row_bytes = (size_t)g_mode_width * sizeof(uint16_t);
        if ((size_t)pitch == row_bytes) {
            sceDmacMemcpy(pixels, g_rgb565_buffer, row_bytes * (size_t)g_mode_height);
        } else {
            for (row = 0; row < g_mode_height; ++row) {
                sceClibMemcpy((unsigned char *)pixels + row * pitch,
                              g_rgb565_buffer + row * g_mode_width,
                              row_bytes);
            }
        }
        SDL_UnlockTexture(g_texture);
    }
#ifdef DRALLY_VITA_DIAGNOSTICS
    t2 = SDL_GetPerformanceCounter();
#endif
#elif defined(__PSP__)
    const uint16_t *lut = g_bgr565_lut;

    if (!g_renderer || !g_psp_texture || !sdl_vga_framebuffer || !g_bgr565_buffer)
        return;

    rebuild_rgba_lut_if_needed();

    if (g_psp_downscale) {
        int vis_w = g_psp_vis_rect.w;
        int vis_h = g_psp_vis_rect.h;
        int stride_px = (vis_w + 3) & ~3;
        int y, x;
        SDL_Rect sr = { 0, 0, vis_w, vis_h };

        for (y = 0; y < vis_h; ++y) {
            const unsigned char *src_row = sdl_vga_framebuffer + (size_t)g_psp_y_map[y] * (size_t)g_mode_width;
            uint16_t *dst_row = g_bgr565_buffer + (size_t)y * (size_t)stride_px;
            uint32_t *dst32 = (uint32_t *)dst_row;
            const uint16_t *xmap = g_psp_x_map;
            for (x = 0; x + 3 < vis_w; x += 4) {
                uint32_t p0 = lut[src_row[xmap[x]]];
                uint32_t p1 = lut[src_row[xmap[x + 1]]];
                uint32_t p2 = lut[src_row[xmap[x + 2]]];
                uint32_t p3 = lut[src_row[xmap[x + 3]]];
                dst32[0] = p0 | (p1 << 16);
                dst32[1] = p2 | (p3 << 16);
                dst32 += 2;
            }
            for (; x < vis_w; ++x) {
                dst_row[x] = lut[src_row[xmap[x]]];
            }
        }
        SDL_UpdateTexture(g_psp_texture, &sr, g_bgr565_buffer, stride_px * (int)sizeof(uint16_t));
    } else {
        int count = (g_mode_width * g_mode_height) >> 2;
        const uint32_t *src32 = (const uint32_t *)sdl_vga_framebuffer;
        uint32_t *dst32 = (uint32_t *)g_bgr565_buffer;
        while (count--) {
            uint32_t idx = *src32++;
            uint32_t p0 = lut[idx & 0xffu];
            uint32_t p1 = lut[(idx >> 8) & 0xffu];
            uint32_t p2 = lut[(idx >> 16) & 0xffu];
            uint32_t p3 = lut[idx >> 24];
            dst32[0] = p0 | (p1 << 16);
            dst32[1] = p2 | (p3 << 16);
            dst32 += 2;
        }
        SDL_UpdateTexture(g_psp_texture, NULL, g_bgr565_buffer, g_mode_width * (int)sizeof(uint16_t));
    }
#else
    int count;
    int i;

    if (!g_renderer || !g_texture || !sdl_vga_framebuffer || !g_rgba_buffer)
        return;

#if !defined(__SWITCH__) && !defined(__vita__) && !defined(__PSP__)
    ensure_window_shown();
#endif
    rebuild_rgba_lut_if_needed();

    count = g_mode_width * g_mode_height;
    for (i = 0; i < count; ++i) {
        g_rgba_buffer[i] = g_rgba_lut[sdl_vga_framebuffer[i]];
    }

    SDL_UpdateTexture(g_texture, NULL, g_rgba_buffer, g_mode_width * (int)sizeof(uint32_t));
#endif
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
#ifdef __PSP__
    if (g_psp_downscale) {
        SDL_Rect sr = { 0, 0, g_psp_vis_rect.w, g_psp_vis_rect.h };
        SDL_RenderCopy(g_renderer, g_psp_texture, &sr, &g_psp_vis_rect);
    } else {
        SDL_RenderCopy(g_renderer, g_psp_texture, NULL, &g_window_viewport);
    }
#else
    SDL_RenderCopy(g_renderer, g_texture, NULL, &g_window_viewport);
#endif
    video_fps_update_and_draw();
#ifdef DRALLY_VITA_DIAGNOSTICS
    t3 = SDL_GetPerformanceCounter();
#endif
    SDL_RenderPresent(g_renderer);
#ifdef DRALLY_VITA_DIAGNOSTICS
    t4 = SDL_GetPerformanceCounter();
    diag_record_present(0, t0, t1, t2, t3, t4);
#endif
    g_full_dirty = 0;
    g_rect_dirty = 0;
    g_last_present_ms = SDL_GetTicks64();
}

void platform_video_present_if_dirty(void)
{
#ifdef DRALLY_VITA_DIAGNOSTICS
    uint64_t t0 = SDL_GetPerformanceCounter(), t1 = t0, t2 = t0, t3 = t0, t4 = t0;
#endif
    SDL_Rect r;
    int row, col;

#ifdef __vita__
    if (!g_renderer || !g_texture || !sdl_vga_framebuffer || !g_rgb565_buffer)
        return;
#elif defined(__PSP__)
    if (!g_renderer || !g_psp_texture || !sdl_vga_framebuffer || !g_bgr565_buffer)
        return;
#else
    if (!g_renderer || !g_texture || !sdl_vga_framebuffer || !g_rgba_buffer)
        return;
#endif

    if (g_mode_width != 640 || g_mode_height != 480) {
        platform_video_present();
        return;
    }

    if (g_palette_dirty || g_full_dirty) {
        platform_video_present();
        return;
    }

    if (!g_rect_dirty)
        return;

    r.x = g_dirty_x0;
    r.y = g_dirty_y0;
    r.w = g_dirty_x1 - g_dirty_x0;
    r.h = g_dirty_y1 - g_dirty_y0;

#ifdef __vita__
    {
        void *pixels = NULL;
        int pitch = 0;
        size_t row_bytes = (size_t)r.w * sizeof(uint16_t);
        for (row = 0; row < r.h; ++row) {
            const unsigned char *src = sdl_vga_framebuffer + (r.y + row) * g_mode_width + r.x;
            uint16_t *dst = g_rgb565_buffer + (r.y + row) * g_mode_width + r.x;
            for (col = 0; col < r.w; ++col) {
                dst[col] = g_rgb565_lut[src[col]];
            }
        }
#ifdef DRALLY_VITA_DIAGNOSTICS
        t1 = SDL_GetPerformanceCounter();
#endif
        if (SDL_LockTexture(g_texture, &r, &pixels, &pitch) == 0) {
            for (row = 0; row < r.h; ++row) {
                sceClibMemcpy((unsigned char *)pixels + row * pitch,
                              g_rgb565_buffer + (r.y + row) * g_mode_width + r.x,
                              row_bytes);
            }
            SDL_UnlockTexture(g_texture);
        }
#ifdef DRALLY_VITA_DIAGNOSTICS
        t2 = SDL_GetPerformanceCounter();
#endif
    }
#elif defined(__PSP__)
    if (g_psp_downscale) {
        int vis_w = g_psp_vis_rect.w;
        int vis_h = g_psp_vis_rect.h;
        int stride_px = (vis_w + 3) & ~3;
        int dx0 = 0, dx1 = vis_w, dy0 = 0, dy1 = vis_h;
        while (dx0 < vis_w && (int)g_psp_x_map[dx0] < r.x) ++dx0;
        while (dx1 > dx0 && (int)g_psp_x_map[dx1 - 1] >= g_dirty_x1) --dx1;
        while (dy0 < vis_h && (int)g_psp_y_map[dy0] < r.y) ++dy0;
        while (dy1 > dy0 && (int)g_psp_y_map[dy1 - 1] >= g_dirty_y1) --dy1;
        if (dx0 < dx1 && dy0 < dy1) {
            SDL_Rect ur = { dx0, dy0, dx1 - dx0, dy1 - dy0 };
            for (row = dy0; row < dy1; ++row) {
                const unsigned char *src_row = sdl_vga_framebuffer + (size_t)g_psp_y_map[row] * (size_t)g_mode_width;
                uint16_t *dst_row = g_bgr565_buffer + (size_t)row * (size_t)stride_px;
                for (col = dx0; col < dx1; ++col) {
                    dst_row[col] = g_bgr565_lut[src_row[g_psp_x_map[col]]];
                }
            }
            SDL_UpdateTexture(g_psp_texture, &ur,
                              g_bgr565_buffer + (size_t)dy0 * (size_t)stride_px + dx0,
                              stride_px * (int)sizeof(uint16_t));
        }
    } else {
        int pitch = g_mode_width * (int)sizeof(uint16_t);
        for (row = r.y; row < g_dirty_y1; ++row) {
            const unsigned char *src = sdl_vga_framebuffer + row * g_mode_width + r.x;
            uint16_t *dst = g_bgr565_buffer + row * g_mode_width + r.x;
            for (col = 0; col < r.w; ++col) {
                dst[col] = g_bgr565_lut[src[col]];
            }
        }
        SDL_UpdateTexture(g_psp_texture, &r, g_bgr565_buffer + r.y * g_mode_width + r.x, pitch);
    }
#else
    for (row = r.y; row < g_dirty_y1; ++row) {
        const unsigned char *src = sdl_vga_framebuffer + row * g_mode_width + r.x;
        uint32_t *dst = g_rgba_buffer + row * g_mode_width + r.x;
        for (col = 0; col < r.w; ++col) {
            dst[col] = g_rgba_lut[src[col]];
        }
    }

    SDL_UpdateTexture(
        g_texture,
        &r,
        g_rgba_buffer + r.y * g_mode_width + r.x,
        g_mode_width * (int)sizeof(uint32_t));
#endif
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
#ifdef __PSP__
    if (g_psp_downscale) {
        SDL_Rect sr = { 0, 0, g_psp_vis_rect.w, g_psp_vis_rect.h };
        SDL_RenderCopy(g_renderer, g_psp_texture, &sr, &g_psp_vis_rect);
    } else {
        SDL_RenderCopy(g_renderer, g_psp_texture, NULL, &g_window_viewport);
    }
#else
    SDL_RenderCopy(g_renderer, g_texture, NULL, &g_window_viewport);
#endif
    video_fps_update_and_draw();
#ifdef DRALLY_VITA_DIAGNOSTICS
    t3 = SDL_GetPerformanceCounter();
#endif
    SDL_RenderPresent(g_renderer);
#ifdef DRALLY_VITA_DIAGNOSTICS
    t4 = SDL_GetPerformanceCounter();
    diag_record_present(1, t0, t1, t2, t3, t4);
#endif
    g_rect_dirty = 0;
    g_last_present_ms = SDL_GetTicks64();
}

void platform_video_flush_dirty_if_due(void)
{
    if (g_mode_width != 640 || g_mode_height != 480)
        return;
    if (!g_rect_dirty && !g_palette_dirty && !g_full_dirty)
        return;
    if (SDL_GetTicks64() - g_last_present_ms >= 16u) {
        platform_video_present_if_dirty();
    }
}

void platform_video_window_to_fb(int win_x, int win_y, int *fb_x, int *fb_y)
{
    int win_w = 0, win_h = 0, out_w = 0, out_h = 0;
    float sx, sy, ox, oy;

    if (!g_window || !g_renderer || g_window_viewport.w <= 0 || g_window_viewport.h <= 0) {
        if (fb_x) *fb_x = -1;
        if (fb_y) *fb_y = -1;
        return;
    }

    SDL_GetWindowSize(g_window, &win_w, &win_h);
    SDL_GetRendererOutputSize(g_renderer, &out_w, &out_h);
    sx = (win_w > 0) ? ((float)out_w / (float)win_w) : 1.0f;
    sy = (win_h > 0) ? ((float)out_h / (float)win_h) : 1.0f;
    ox = (float)win_x * sx;
    oy = (float)win_y * sy;

    if (fb_x)
        *fb_x = (int)((ox - (float)g_window_viewport.x) * (float)g_mode_width / (float)g_window_viewport.w);
    if (fb_y)
        *fb_y = (int)((oy - (float)g_window_viewport.y) * (float)g_mode_height / (float)g_window_viewport.h);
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
        unsigned char c = (unsigned char)(v & 0x3f);
        if (g_dac_palette[g_dac_write_index & 0xff][g_dac_write_comp] != c) {
            g_dac_palette[g_dac_write_index & 0xff][g_dac_write_comp] = c;
            g_palette_dirty = 1;
        }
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
    unsigned char r = (unsigned char)(red & 0x3f);
    unsigned char g = (unsigned char)(green & 0x3f);
    unsigned char b = (unsigned char)(blue & 0x3f);
    if (g_dac_palette[index][0] != r ||
        g_dac_palette[index][1] != g ||
        g_dac_palette[index][2] != b) {
        g_dac_palette[index][0] = r;
        g_dac_palette[index][1] = g;
        g_dac_palette[index][2] = b;
        g_palette_dirty = 1;
    }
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
    platform_video_present();
    platform_pump_events();
}

void present_title_buffer(void)
{
    if (menu_screen_buffer && sdl_vga_framebuffer) {
        memcpy(sdl_vga_framebuffer, menu_screen_buffer, 640 * 480);
    }
    platform_video_present();
    platform_pump_events();
}

void present_lower_banks(void)
{
    /* Original VESA banks 3 and 4: offset 3 * 65536 (196608) through 307200. */
    if (menu_screen_buffer && sdl_vga_framebuffer) {
        memcpy(sdl_vga_framebuffer + 3 * 65536, menu_screen_buffer + 3 * 65536,
               640 * 480 - 3 * 65536);
        platform_video_mark_dirty_rect(0, 307, 640, 480 - 307);
    }
    platform_pump_events();
    platform_video_present_if_dirty();
}
