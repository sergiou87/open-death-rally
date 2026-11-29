#ifndef ROTBYTE_H
#define ROTBYTE_H

#ifdef __WATCOMC__
void rotate_byte_left(unsigned char *value, unsigned count);
void rotate_byte_right(unsigned char *value, unsigned count);

/* The original primitive preserves a wide read/write around the low-byte rotate. */
#pragma aux rotate_byte_left = \
    "mov eax,[ebx]" \
    "rol al,cl" \
    "mov [ebx],eax" \
    parm [ebx] [ecx] modify [eax];
#pragma aux rotate_byte_right = \
    "mov eax,[ebx]" \
    "ror al,cl" \
    "mov [ebx],eax" \
    parm [ebx] [ecx] modify [eax];
#else
static inline void rotate_byte_left(unsigned char *value, unsigned count) {
    unsigned shift = count & 7u;
    unsigned v = *value;
    *value = (unsigned char)(shift ? ((v << shift) | (v >> (8u - shift))) : v);
}

static inline void rotate_byte_right(unsigned char *value, unsigned count) {
    unsigned shift = count & 7u;
    unsigned v = *value;
    *value = (unsigned char)(shift ? ((v >> shift) | (v << (8u - shift))) : v);
}
#endif

#endif
