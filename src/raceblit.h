#ifndef RACEBLIT_H
#define RACEBLIT_H

/* Original race-buffer (512-wide) rectangle kernels. */
#ifdef __WATCOMC__
void copy_race_glyph(unsigned char *destination, const unsigned char *source,
                       unsigned width, unsigned height);
#pragma aux copy_race_glyph = \
    "row:" \
    "mov ch,dl" \
    "column:" \
    "mov al,[esi]" \
    "or al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec ch" \
    "jnz column" \
    "add ebx,512" \
    "sub ebx,edx" \
    "dec cl" \
    "jnz row" \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx esi];
#else
#include <stdint.h>
#include <string.h>

extern unsigned char *race_frame_buffer;
extern unsigned char *race_car_graphics;
extern unsigned char *burn_graphics;

static inline void copy_race_glyph(unsigned char *destination, const unsigned char *source,
                                   unsigned width, unsigned height)
{
    unsigned char rows = (unsigned char)height;
    do {
        unsigned char cols = (unsigned char)width;
        do {
            unsigned char pixel = *source++;
            if (pixel != 0)
                *destination = pixel;
            destination++;
        } while (--cols != 0);
        destination = destination + 512 - width;
    } while (--rows != 0);
}
#endif

#ifdef __WATCOMC__
void clear_bright_pixels(unsigned char *destination, unsigned width, unsigned height,
                         int value);
#pragma aux clear_bright_pixels = \
    "test edx,edx" \
    "jz done" \
    "row:" \
    "mov ecx,edx" \
    "column:" \
    "cmp byte ptr [ebx],64" \
    "jl keep" \
    "mov [ebx],al" \
    "keep:" \
    "inc ebx" \
    "dec ecx" \
    "jnz column" \
    "add ebx,512" \
    "sub ebx,edx" \
    "dec edi" \
    "jnz row" \
    "done:" \
    parm [ebx] [edx] [edi] [eax] modify [ebx ecx edi];
#else
static inline void clear_bright_pixels(unsigned char *destination, unsigned width, unsigned height,
                                       int value)
{
    unsigned row;
    if (width == 0)
        return;
    row = height;
    do {
        unsigned col = width;
        do {
            if ((signed char)*destination >= 64)
                *destination = (unsigned char)value;
            destination++;
        } while (--col != 0);
        destination = destination + 512 - width;
    } while (--row != 0);
}
#endif

#ifdef __WATCOMC__
void fill_race_rectangle(unsigned char *destination, unsigned width, unsigned height,
                         int value);
#pragma aux fill_race_rectangle = \
    "test edx,edx" \
    "jz done" \
    "row:" \
    "mov ecx,edx" \
    "column:" \
    "mov [ebx],al" \
    "inc ebx" \
    "dec ecx" \
    "jnz column" \
    "add ebx,512" \
    "sub ebx,edx" \
    "dec edi" \
    "jnz row" \
    "done:" \
    parm [ebx] [edx] [edi] [eax] modify [ebx ecx edi];
#else
static inline void fill_race_rectangle(unsigned char *destination, unsigned width, unsigned height,
                                       int value)
{
    unsigned row;
    if (width == 0)
        return;
    row = height;
    do {
        memset(destination, (unsigned char)value, width);
        destination += 512;
    } while (--row != 0);
}
#endif

/* Clipped 40x40 car and 16x16 burn sprites, used twice each by draw_race_cars. */
#ifdef __WATCOMC__
void draw_race_car_sprite(int x, int y, int offset);
#pragma aux draw_race_car_sprite = \
    "shl ebx,9" \
    "add ebx,eax" \
    "sub ebx,10260" \
    "add ebx,96" \
    "add ebx,race_frame_buffer" \
    "add esi,race_car_graphics" \
    "mov edx,40" \
    "row:" \
    "mov eax,race_frame_buffer" \
    "cmp ebx,eax" \
    "jg visible" \
    "add esi,40" \
    "add ebx,512" \
    "jmp next" \
    "visible:" \
    "mov ecx,40" \
    "column:" \
    "mov al,[esi]" \
    "test al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec ecx" \
    "jnz column" \
    "add ebx,472" \
    "next:" \
    "mov eax,race_frame_buffer" \
    "add eax,102400" \
    "cmp ebx,eax" \
    "jge done" \
    "dec edx" \
    "jnz row" \
    "done:" \
    parm [eax] [ebx] [esi] modify [eax ebx ecx edx esi];
#else
static inline void draw_race_car_sprite(int x, int y, int offset)
{
    int pos = (int)((uint32_t)y << 9) + x - 10260 + 96;
    const unsigned char *src = race_car_graphics + offset;
    int row;
    for (row = 0; row < 40; row++) {
        if (pos > 0) {
            unsigned char *dst = race_frame_buffer + pos;
            int col;
            for (col = 0; col < 40; col++) {
                unsigned char pixel = *src++;
                if (pixel != 0)
                    dst[col] = pixel;
            }
        } else {
            src += 40;
        }
        pos += 512;
        if (pos >= 102400)
            break;
    }
}
#endif

#ifdef __WATCOMC__
void draw_burn_sprite(int x, int y, int offset);
#pragma aux draw_burn_sprite = \
    "shl ebx,9" \
    "add ebx,eax" \
    "sub ebx,4104" \
    "add ebx,96" \
    "add ebx,race_frame_buffer" \
    "add esi,burn_graphics" \
    "mov edx,16" \
    "row:" \
    "mov eax,race_frame_buffer" \
    "cmp ebx,eax" \
    "jg visible" \
    "add esi,16" \
    "add ebx,512" \
    "jmp next" \
    "visible:" \
    "mov ecx,16" \
    "column:" \
    "mov al,[esi]" \
    "test al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec ecx" \
    "jnz column" \
    "add ebx,496" \
    "next:" \
    "mov eax,race_frame_buffer" \
    "add eax,102400" \
    "cmp ebx,eax" \
    "jge done" \
    "dec edx" \
    "jnz row" \
    "done:" \
    parm [eax] [ebx] [esi] modify [eax ebx ecx edx esi];
#else
static inline void draw_burn_sprite(int x, int y, int offset)
{
    int pos = (int)((uint32_t)y << 9) + x - 4104 + 96;
    const unsigned char *src = burn_graphics + offset;
    int row;
    for (row = 0; row < 16; row++) {
        if (pos > 0) {
            unsigned char *dst = race_frame_buffer + pos;
            int col;
            for (col = 0; col < 16; col++) {
                unsigned char pixel = *src++;
                if (pixel != 0)
                    dst[col] = pixel;
            }
        } else {
            src += 16;
        }
        pos += 512;
        if (pos >= 102400)
            break;
    }
}
#endif

/* Clipped track decoration sprite, used by draw_track_objects. */
extern unsigned char *track_scene_textures;
#ifdef __WATCOMC__
void draw_track_decoration_sprite(int x, int y, const void *decoration);
#pragma aux draw_track_decoration_sprite = \
    "shl ebx,9" \
    "add ebx,eax" \
    "add ebx,96" \
    "add ebx,race_frame_buffer" \
    "mov esi,track_scene_textures" \
    "add esi,[edi+8]" \
    "mov edx,[edi+4]" \
    "row:" \
    "mov eax,race_frame_buffer" \
    "cmp ebx,eax" \
    "jg visible" \
    "add esi,[edi]" \
    "add ebx,512" \
    "jmp next" \
    "visible:" \
    "mov ecx,[edi]" \
    "column:" \
    "mov al,[esi]" \
    "test al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec ecx" \
    "jnz column" \
    "add ebx,512" \
    "sub ebx,[edi]" \
    "next:" \
    "mov eax,race_frame_buffer" \
    "add eax,102400" \
    "cmp ebx,eax" \
    "jge done" \
    "dec edx" \
    "jnz row" \
    "done:" \
    parm [eax] [ebx] [edi] modify [eax ebx ecx edx esi];
#else
static inline void draw_track_decoration_sprite(int x, int y, const void *decoration)
{
    int32_t width, height, offset;
    int pos = (int)((uint32_t)y << 9) + x + 96;
    const unsigned char *src;
    uint32_t row;

    memcpy(&width, (const unsigned char *)decoration + 0, 4);
    memcpy(&height, (const unsigned char *)decoration + 4, 4);
    memcpy(&offset, (const unsigned char *)decoration + 8, 4);
    src = track_scene_textures + offset;
    row = (uint32_t)height;
    do {
        if (pos > 0) {
            unsigned char *dst = race_frame_buffer + pos;
            uint32_t col = (uint32_t)width;
            do {
                unsigned char pixel = *src++;
                if (pixel != 0)
                    *dst = pixel;
                dst++;
            } while (--col != 0);
        } else {
            src += width;
        }
        pos += 512;
        if (pos >= 102400)
            break;
    } while (--row != 0);
}
#endif

/* 4x4 particle tile copy, used four times by update_picture_particles. */
#ifdef __WATCOMC__
void copy_particle_rows(unsigned char *destination, const unsigned char *source,
                        unsigned destination_stride, unsigned source_stride);
#pragma aux copy_particle_rows = \
    "mov eax,[esi]" \
    "mov [ebx],eax" \
    "add ebx,edx" \
    "add esi,ecx" \
    "mov eax,[esi]" \
    "mov [ebx],eax" \
    "add ebx,edx" \
    "add esi,ecx" \
    "mov eax,[esi]" \
    "mov [ebx],eax" \
    "add ebx,edx" \
    "add esi,ecx" \
    "mov eax,[esi]" \
    "mov [ebx],eax" \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx esi];
#else
static inline void copy_particle_rows(unsigned char *destination, const unsigned char *source,
                                      unsigned destination_stride, unsigned source_stride)
{
    int row;
    for (row = 0; row < 4; row++) {
        memcpy(destination, source, 4);
        if (row < 3) {
            destination += destination_stride;
            source += source_stride;
        }
    }
}
#endif

#endif
