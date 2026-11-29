#include <string.h>
#include "dma.h"

struct DosAllocation dma_buffers[8];
struct DosAllocation dma_buffer_other;
struct DosAllocation dma_buffer_probe;

void *allocate_dma_buffer(unsigned char channel, unsigned size, unsigned char fill)
{
    unsigned reserve, padding;
    unsigned char *result;

    if (size <= 0x8000) {
        allocate_dos_block(&dma_buffer_probe, size, 1);
        allocate_dos_block(&dma_buffer_other, size, 1);
        if ((((unsigned)dma_buffer_probe.address + size) & 0xffff) >= size) {
            dma_buffers[channel] = dma_buffer_probe;
            free_dos_block(&dma_buffer_other);
        } else {
            dma_buffers[channel] = dma_buffer_other;
            free_dos_block(&dma_buffer_probe);
        }
        memset(dma_buffers[channel].address, fill, size);
        return dma_buffers[channel].address;
    }

    reserve = size + 0x10000;
    allocate_dos_block(&dma_buffer_probe, reserve, 1);
    padding = 0x10000 - ((unsigned)dma_buffer_probe.address & 0xffff);
    free_dos_block(&dma_buffer_probe);
    allocate_dos_block(&dma_buffer_probe, padding - 16, 1);
    allocate_dos_block(&dma_buffers[channel], size, 1);
    free_dos_block(&dma_buffer_probe);
    if (((unsigned)dma_buffers[channel].address & 0xffff) == 0) {
        memset(dma_buffers[channel].address, fill, size);
        return dma_buffers[channel].address;
    }

    free_dos_block(&dma_buffers[channel]);
    allocate_dos_block(&dma_buffers[channel], reserve, 1);
    result = dma_buffers[channel].address;
    if ((unsigned)result & 0xffff) {
        padding = 0x10000 - ((unsigned)result & 0xffff);
        size += padding;
        result += padding;
    }
    memset(dma_buffers[channel].address, fill, size);
    return result;
}

void release_dma_buffer(unsigned char channel)
{
    free_dos_block(&dma_buffers[channel]);
}
