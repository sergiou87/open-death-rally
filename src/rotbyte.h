#ifndef ROTBYTE_H
#define ROTBYTE_H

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
