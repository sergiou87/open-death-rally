#ifndef FIXED_H
#define FIXED_H

int fixed_multiply(int left, int right);
int fixed_multiply_rounded(int left, int right);
int fixed_divide(int numerator, int denominator);

#pragma aux fixed_multiply = \
    "imul edx" \
    "shrd eax,edx,16" \
    parm [eax] [edx] value [eax] modify [edx];
#pragma aux fixed_multiply_rounded = \
    "imul edx" \
    "add eax,8000h" \
    "adc edx,0" \
    "shrd eax,edx,16" \
    parm [eax] [edx] value [eax] modify [edx];
#pragma aux fixed_divide = \
    "xor eax,eax" \
    "shrd eax,edx,16" \
    "sar edx,16" \
    "idiv ebx" \
    parm [edx] [ebx] value [eax] modify [edx];

#endif
