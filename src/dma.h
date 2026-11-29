#ifndef DMA_H
#define DMA_H

#include "dpmi.h"

extern struct DosAllocation dma_buffers[8];
extern struct DosAllocation dma_buffer_other, dma_buffer_probe;
extern unsigned char real_mode_acknowledgements[];
void *allocate_dma_buffer(unsigned char channel, unsigned size, unsigned char fill);
void release_dma_buffer(unsigned char channel);
void program_dma_transfer(unsigned char channel, unsigned char mode, unsigned address, unsigned length);
unsigned read_dma_remaining(unsigned char channel);

#pragma aux program_dma_transfer parm [eax] [edx] [esi] [ecx] modify [];
#pragma aux read_dma_remaining parm [eax] value [eax] modify [eax];

#endif
