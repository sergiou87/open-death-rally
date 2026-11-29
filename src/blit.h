#ifndef BLIT_H
#define BLIT_H

#ifdef __WATCOMC__
void copy_menu_frame_words(unsigned char *destination, const unsigned char *source,
                            unsigned width, unsigned height);
void copy_race_frame_words(unsigned char *destination, const unsigned char *source,
                            unsigned width, unsigned height);
void copy_menu_frame_pixels(unsigned char *destination, const unsigned char *source,
                             unsigned width, unsigned height);
void copy_dwords(void *destination, const void *source, unsigned count);
void fill_dwords(void *destination, unsigned value, unsigned count);
void fill_words(void *destination, unsigned value, unsigned count);
#else
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static inline void copy_menu_frame_words(unsigned char *destination, const unsigned char *source,
                                         unsigned width, unsigned height)
{
    unsigned char dwords_per_row = (unsigned char)((width & 0xFFu) >> 2);
    unsigned char rows = (unsigned char)height;
    unsigned masked_width = width & ~3u;
    do {
        unsigned char cols = dwords_per_row;
        do {
            memcpy(destination, source, 4);
            destination += 4;
            source += 4;
        } while (--cols != 0);
        destination = destination + 640 - masked_width;
    } while (--rows != 0);
}
static inline void copy_race_frame_words(unsigned char *destination, const unsigned char *source,
                                         unsigned width, unsigned height)
{
    unsigned char dwords_per_row = (unsigned char)((width & 0xFFu) >> 2);
    unsigned char rows = (unsigned char)height;
    unsigned masked_width = width & ~3u;
    do {
        unsigned char cols = dwords_per_row;
        do {
            memcpy(destination, source, 4);
            destination += 4;
            source += 4;
        } while (--cols != 0);
        destination = destination + 512 - masked_width;
    } while (--rows != 0);
}
static inline void copy_menu_frame_pixels(unsigned char *destination, const unsigned char *source,
                                          unsigned width, unsigned height)
{
    unsigned row = height;
    do {
        unsigned col = width;
        do {
            unsigned char pixel = *source++;
            if (pixel != 0)
                *destination = pixel;
            destination++;
        } while (--col != 0);
        destination = destination + 640 - width;
    } while (--row != 0);
}
static inline void copy_dwords(void *destination, const void *source, unsigned count)
{
    unsigned char *dst = (unsigned char *)destination;
    const unsigned char *src = (const unsigned char *)source;
    while (count-- != 0) {
        memcpy(dst, src, 4);
        dst += 4;
        src += 4;
    }
}
static inline void fill_dwords(void *destination, unsigned value, unsigned count)
{
    unsigned char *dst = (unsigned char *)destination;
    uint32_t v = (uint32_t)value;
    while (count-- != 0) {
        memcpy(dst, &v, 4);
        dst += 4;
    }
}
static inline void fill_words(void *destination, unsigned value, unsigned count)
{
    unsigned char *dst = (unsigned char *)destination;
    uint16_t v = (uint16_t)value;
    while (count-- != 0) {
        memcpy(dst, &v, 2);
        dst += 2;
    }
}
#endif

/* Original kernels pack row/column counters into CL/CH. */
#define DWORD_RECTANGLE_CODE(row_step) \
    "shr dl,2" \
    "row:" \
    "mov ch,dl" \
    "column:" \
    "mov eax,[esi]" \
    "mov [ebx],eax" \
    "add ebx,4" \
    "add esi,4" \
    "dec ch" \
    "jnz column" \
    row_step \
    "shl dl,2" \
    "sub ebx,edx" \
    "shr dl,2" \
    "dec cl" \
    "jnz row"
#ifdef __WATCOMC__
#pragma aux copy_menu_frame_words = DWORD_RECTANGLE_CODE("add ebx,640") \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx edx esi];
#pragma aux copy_race_frame_words = DWORD_RECTANGLE_CODE("add ebx,512") \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx edx esi];
#endif

/* The transparent rectangle kernel uses a full-width column counter. */
#ifdef __WATCOMC__
#pragma aux copy_menu_frame_pixels = \
    "row:" \
    "mov edi,edx" \
    "column:" \
    "mov al,[esi]" \
    "or al,al" \
    "jz transparent" \
    "mov [ebx],al" \
    "transparent:" \
    "inc ebx" \
    "inc esi" \
    "dec edi" \
    "jnz column" \
    "add ebx,640" \
    "sub ebx,edx" \
    "dec ecx" \
    "jnz row" \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx esi edi];
#endif

/* Plain dword block copy, used for the VGA bank presenters. */
#ifdef __WATCOMC__
#pragma aux copy_dwords = \
    "rep movsd" \
    parm [edi] [esi] [ecx] modify [ecx esi edi];
#endif

/* Block fills; the original spells the prefix REPNE and keeps EAX intact. */
#ifdef __WATCOMC__
#pragma aux fill_dwords = \
    "repne stosd" \
    parm [edi] [eax] [ecx] modify exact [ecx edi];
#pragma aux fill_words = \
    "repne stosw" \
    parm [edi] [eax] [ecx] modify exact [ecx edi];
#endif

#endif
