#ifndef IPXINT_H
#define IPXINT_H

#include "netdos.h"

void invoke_ipx_real_mode(void);

#define SIMULATE_IPX(frame) do { \
    real_call_selector = FP_SEG(frame); \
    real_call_address = (frame); \
    invoke_ipx_real_mode(); \
} while (0)

/* The original saves only the low halves around the DPMI service. */
#pragma aux invoke_ipx_real_mode = \
    "pusha" \
    "mov eax,real_call_selector" \
    "mov es,ax" \
    "mov edi,real_call_address" \
    "mov ax,300h" \
    "mov bl,7ah" \
    "mov bh,0" \
    "mov cx,0" \
    "int 31h" \
    "popa" \
    modify [eax ebx ecx edx esi edi];

#endif
