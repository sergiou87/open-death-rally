#ifndef FIXED_H
#define FIXED_H

#include <stdint.h>

static inline int fixed_multiply(int left, int right) {
    return (int)(uint32_t)((uint64_t)((int64_t)left * (int64_t)right) >> 16);
}

static inline int fixed_multiply_rounded(int left, int right) {
    return (int)(uint32_t)(((uint64_t)((int64_t)left * (int64_t)right) + 0x8000ULL) >> 16);
}

static inline int fixed_divide(int numerator, int denominator) {
    return (int)(((int64_t)numerator * 65536LL) / (int64_t)denominator);
}

#endif
