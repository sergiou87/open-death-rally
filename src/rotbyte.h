#ifndef ROTBYTE_H
#define ROTBYTE_H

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

#endif
