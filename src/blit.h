#ifndef BLIT_H
#define BLIT_H

void copy_menu_frame_words(unsigned char *destination, const unsigned char *source,
                            unsigned width, unsigned height);
void copy_race_frame_words(unsigned char *destination, const unsigned char *source,
                            unsigned width, unsigned height);
void copy_menu_frame_pixels(unsigned char *destination, const unsigned char *source,
                             unsigned width, unsigned height);
void copy_dwords(void *destination, const void *source, unsigned count);
void fill_dwords(void *destination, unsigned value, unsigned count);
void fill_words(void *destination, unsigned value, unsigned count);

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
#pragma aux copy_menu_frame_words = DWORD_RECTANGLE_CODE("add ebx,640") \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx edx esi];
#pragma aux copy_race_frame_words = DWORD_RECTANGLE_CODE("add ebx,512") \
    parm [ebx] [esi] [edx] [ecx] modify [eax ebx ecx edx esi];

/* The transparent rectangle kernel uses a full-width column counter. */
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

/* Plain dword block copy, used for the VGA bank presenters. */
#pragma aux copy_dwords = \
    "rep movsd" \
    parm [edi] [esi] [ecx] modify [ecx esi edi];

/* Block fills; the original spells the prefix REPNE and keeps EAX intact. */
#pragma aux fill_dwords = \
    "repne stosd" \
    parm [edi] [eax] [ecx] modify exact [ecx edi];
#pragma aux fill_words = \
    "repne stosw" \
    parm [edi] [eax] [ecx] modify exact [ecx edi];

#endif
