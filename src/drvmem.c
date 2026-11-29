void _dm_bar(void);
#pragma aux _dm_bar = "" modify exact [];
#include <i86.h>
#include <string.h>
#include "drally.h"
#include "dpmi.h"
#include "drvpool.h"

void initialize_runtime(void)
{
    initialize_native_driver();
    memset(&driver_regs, 0, sizeof(driver_regs));
    memset(&driver_segments, 0, sizeof(driver_segments));
    driver_regs.w.ax = BIOS_VGA_GET_DISPLAY_COMB;
    driver_interrupt(INT_BIOS_VIDEO);
    if (driver_regs.h.al != 0x1a || driver_regs.h.bl <= 6
        || (driver_regs.h.bl >= 9 && driver_regs.h.bl <= 12))
        driver_fatal_error(0x10);
    allocate_driver_block(&driver_arena, 65536, 0);
    memset(driver_arena.address, 0, 65536);
    driver_windows_mode = 0;
}

void shutdown_runtime(void)
{
    struct HeapAllocation *records;
    struct DriverAllocation *block;
    int index;
    run_driver_cleanups();
    records = driver_arena.address;
    for (;;) {
        index = 0;
        while (records[index].kind == 0 && index < 65536 / sizeof(*records))
            ++index;
        if (index >= 65536 / sizeof(*records))
            break;
        heap_free(records[index].address);
    }
    block = &driver_arena;
    if (block->locked) {
        driver_regs.w.bx = (unsigned)block->address >> 16;
        driver_regs.w.cx = (unsigned)block->address;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_interrupt(0x31);
    }
    driver_regs.w.di = block->handle;
    driver_regs.w.si = block->handle >> 16;
    driver_regs.w.ax = DPMI_FREE_MEMORY_BLOCK;
    driver_interrupt(0x31);
    if (driver_regs.x.cflag)
        driver_fatal_error(5);
    driver_regs.w.bx = block->selector;
    driver_regs.w.ax = 1;
    driver_interrupt(0x31);
    if (driver_regs.x.cflag)
        driver_fatal_error(9);
    block->handle = 0;
    block->selector = 0;
    block->address = 0;
    block->size = 0;
    block->locked = 0;
    finalize_native_driver();
}

void *heap_allocate(unsigned size, unsigned char lock)
{
    struct HeapAllocation *records = driver_arena.address;
    int index = 0;
    while (records[index].kind != 0 && index < 65536 / sizeof(*records))
        ++index;
    if (index == 65536 / sizeof(*records))
        driver_fatal_error(0x0d);
    if (size >= 0x100000)
        size = (size | 0xfff) + 1;
    driver_regs.w.ax = DPMI_ALLOC_MEMORY_BLOCK;
    driver_regs.w.bx = size >> 16;
    driver_regs.w.cx = size;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (!driver_regs.x.cflag) {
        records[index].handle = ((unsigned)driver_regs.w.si << 16) + driver_regs.w.di;
        records[index].address = (void *)(((unsigned)driver_regs.w.bx << 16) + driver_regs.w.cx);
        records[index].kind = 1;
    } else {
        driver_regs.w.ax = DPMI_ALLOC_DOS_MEMORY;
        driver_regs.w.bx = (size + 15) >> 4;
        int386(INT_DPMI, &driver_regs, &driver_regs);
        if (driver_regs.x.cflag)
            driver_fatal_error(0x0d);
        records[index].dos_segment = driver_regs.w.ax;
        records[index].address = (void *)((unsigned)driver_regs.w.ax << 4);
        records[index].selector = driver_regs.w.dx;
        records[index].kind = 2;
    }
    records[index].size = size;
    if (lock) {
        driver_regs.w.ax = DPMI_LOCK_LINEAR_REGION;
        driver_regs.w.bx = (unsigned)records[index].address >> 16;
        driver_regs.w.cx = (unsigned)records[index].address & 0xffff;
        driver_regs.w.si = records[index].size >> 16;
        driver_regs.w.di = records[index].size & 0xffff;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
    records[index].locked = lock;
    return records[index].address;
}

void heap_free(void *memory)
{
    struct HeapAllocation *records = driver_arena.address;
    int index = 0;
    while (records[index].address != memory && index < 65536 / sizeof(*records))
        ++index;
    if (index == 65536 / sizeof(*records) || records[index].kind == 0)
        driver_fatal_error(0x0e);
    if (records[index].locked) {
        driver_regs.w.bx = (unsigned)records[index].address >> 16;
        driver_regs.w.cx = (unsigned)records[index].address;
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_regs.w.si = records[index].size >> 16;
        driver_regs.w.di = records[index].size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
        records[index].locked = 0;
    }
    switch (records[index].kind) {
    case 1:
        driver_regs.w.di = records[index].handle;
        driver_regs.w.si = records[index].handle >> 16;
        driver_regs.w.ax = DPMI_FREE_MEMORY_BLOCK;
        int386(INT_DPMI, &driver_regs, &driver_regs);
        break;
    case 2:
        driver_regs.w.ax = DPMI_FREE_DOS_MEMORY;
        driver_regs.w.dx = records[index].selector;
        int386(INT_DPMI, &driver_regs, &driver_regs);
        break;
    }
    if (driver_regs.x.cflag)
        driver_fatal_error(0x0e);
    records[index].kind = 0;
}
void heap_free_all(void)
{
    struct HeapAllocation *records = driver_arena.address;
    int index;
    for (;;) {
        index = 0;
        while (records[index].kind == 0 && index < 65536 / sizeof(*records))
            ++index;
        if (index >= 65536 / sizeof(*records))
            return;
        heap_free(records[index].address);
    }
}

void *heap_resize(void *memory, unsigned size)
{
    struct HeapAllocation *records = driver_arena.address;
    int index = 0;
    while (records[index].address != memory && index < 65536 / sizeof(*records))
        ++index;
    if (index == 65536 / sizeof(*records) || records[index].kind == 0)
        driver_fatal_error(0x0f);
    if (records[index].locked) {
        driver_regs.w.bx = (unsigned)records[index].address >> 16;
        driver_regs.w.cx = (unsigned)records[index].address;
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_regs.w.si = records[index].size >> 16;
        driver_regs.w.di = records[index].size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
    switch (records[index].kind) {
    case 1:
        driver_regs.w.ax = DPMI_RESIZE_MEMORY_BLOCK;
        driver_regs.w.di = records[index].handle;
        driver_regs.w.si = records[index].handle >> 16;
        driver_regs.w.bx = size >> 16;
        driver_regs.w.cx = size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
        break;
    case 2:
        driver_regs.w.ax = DPMI_RESIZE_DOS_MEMORY;
        driver_regs.w.bx = (size + 15) >> 4;
        driver_regs.w.dx = records[index].selector;
        int386(INT_DPMI, &driver_regs, &driver_regs);
        break;
    }
    if (driver_regs.x.cflag)
        driver_fatal_error(0x0f);
    records[index].size = size;
    if (records[index].locked) {
        driver_regs.w.ax = DPMI_LOCK_LINEAR_REGION;
        driver_regs.w.bx = (unsigned)records[index].address >> 16;
        driver_regs.w.cx = (unsigned)records[index].address;
        driver_regs.w.si = records[index].size >> 16;
        driver_regs.w.di = records[index].size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
    return records[index].address;
}

void *initialize_driver_pool(unsigned size, unsigned char flags)
{
    driver_pool_current = heap_allocate(size, flags);
    driver_pool_base = driver_pool_current;
    driver_pool_end = driver_pool_current + size;
    return driver_pool_base;
}

void *allocate_driver_pool(unsigned size)
{
    unsigned char *memory;
    if (driver_pool_current + size > driver_pool_end)
        driver_fatal_error(0x17);
    memory = driver_pool_current;
    driver_pool_current += size;
    driver_pool_current += (4 - ((unsigned)driver_pool_current & 3)) & 3;
    return memory;
}

void finish_driver_pool(void)
{
    if (driver_pool_current == driver_pool_base)
        heap_free(driver_pool_base);
    else
        heap_resize(driver_pool_base, driver_pool_current - driver_pool_base);
}

void allocate_driver_block(struct DriverAllocation *block, unsigned size, unsigned char lock)
{
    if (size >= 0x100000)
        size = (size | 0xfff) + 1;
    driver_regs.w.ax = DPMI_ALLOC_MEMORY_BLOCK;
    driver_regs.w.bx = size >> 16;
    driver_regs.w.cx = size;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(4);
    block->handle = ((unsigned)driver_regs.w.si << 16) + driver_regs.w.di;
    block->address = (void *)(((unsigned)driver_regs.w.bx << 16) + driver_regs.w.cx);
    block->size = size;
    driver_regs.w.ax = 0;
    driver_regs.w.cx = 1;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(8);
    block->selector = driver_regs.w.ax;
    driver_regs.w.ax = 7;
    driver_regs.w.bx = block->selector;
    driver_regs.w.dx = (unsigned)block->address;
    driver_regs.w.cx = (unsigned)block->address >> 16;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(0x0a);
    driver_regs.w.ax = 8;
    driver_regs.w.dx = size;
    driver_regs.w.bx = block->selector;
    driver_regs.w.cx = size >> 16;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(0x0b);
    block->locked = lock;
    if (lock) {
        driver_regs.w.ax = DPMI_LOCK_LINEAR_REGION;
        driver_regs.w.bx = (unsigned)block->address >> 16;
        driver_regs.w.cx = (unsigned)block->address & 0xffff;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size & 0xffff;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
}

void free_driver_block(struct DriverAllocation *block)
{
    if (block->locked) {
        driver_regs.w.bx = (unsigned)block->address >> 16;
        driver_regs.w.cx = (unsigned)block->address;
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
    driver_regs.w.ax = DPMI_FREE_MEMORY_BLOCK;
    driver_regs.w.di = block->handle;
    driver_regs.w.si = block->handle >> 16;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(5);
    driver_regs.w.ax = 1;
    driver_regs.w.bx = block->selector;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(9);
    block->selector = 0; _dm_bar();
    block->address = 0; _dm_bar();
    block->size = 0; _dm_bar();
    block->locked = 0; _dm_bar();
    block->handle = 0;
}

void preserve_resize_address(unsigned address);
#pragma aux preserve_resize_address = "" parm nomemory [edi] modify exact [edi];
void resize_driver_block(struct DriverAllocation *block, unsigned size)
{
    unsigned address, expected, high;
    struct DriverAllocation *p0, *p1, *p2, *p3, *p4, *p5;
    if (block->locked) {
        driver_regs.w.bx = (unsigned)block->address >> 16;
        driver_regs.w.cx = (unsigned)block->address;
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
    driver_regs.w.di = block->handle;
    driver_regs.w.ax = DPMI_RESIZE_MEMORY_BLOCK;
    driver_regs.w.si = block->handle >> 16;
    driver_regs.w.bx = size >> 16;
    driver_regs.w.cx = size;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(6);
    if (((unsigned)driver_regs.w.si << 16) + driver_regs.w.di != block->handle)
        goto bad_resize;
    expected = (unsigned)block->address;
    if ((address = ((unsigned)driver_regs.w.bx << 16) + driver_regs.w.cx) != expected) {
        p0 = block;
        high = size;
        if (address != expected) { p1 = p0; } else { p1 = p0; }
        if (address != expected) { p2 = p1; } else { p2 = p1; }
        if (address != expected) { p3 = p2; } else { p3 = p2; }
        if (address != expected) { p4 = p3; } else { p4 = p3; }
        if (address != expected) { p5 = p4; } else { p5 = p4; }
        block = p5;
        preserve_resize_address(expected);
        size = high;
bad_resize:
        driver_fatal_error(7);
    }
    block->size = size;
    driver_regs.w.ax = 8;
    driver_regs.w.bx = block->selector;
    driver_regs.w.dx = size;
    driver_regs.w.cx = size >> 16;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(0x0b);
    if (block->locked) {
        driver_regs.w.ax = DPMI_LOCK_LINEAR_REGION;
        driver_regs.w.cx = (unsigned)block->address;
        high = (unsigned)block->address >> 16;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        driver_regs.w.bx = high;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
}

void allocate_dos_block(struct DosAllocation *block, unsigned size, unsigned char lock)
{
    unsigned hi;
    unsigned char locked, locked_copy;
    driver_regs.w.ax = DPMI_ALLOC_DOS_MEMORY;
    driver_regs.w.bx = (size + 15) >> 4;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(1);
    block->segment = driver_regs.w.ax;
    block->address = (void *)((unsigned)driver_regs.w.ax << 4);
    block->selector = driver_regs.w.dx;
    block->size = size;
    block->locked = lock;
    if (lock) {
        locked = lock;
        if (!lock) hi = 1;
        if (!locked) {
            locked_copy = locked;
            hi = 2;
        } else {
            locked_copy = locked;
        }
        if (!locked_copy) hi = 3;
        driver_regs.w.ax = DPMI_LOCK_LINEAR_REGION;
        hi = (unsigned)block->address >> 16;
        driver_regs.w.bx = hi;
        driver_regs.w.cx = (unsigned)block->address;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
}

void free_dos_block(struct DosAllocation *block)
{
    if (block->locked) {
        driver_regs.w.bx = (unsigned)block->address >> 16;
        driver_regs.w.cx = (unsigned)block->address;
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
    driver_regs.w.ax = DPMI_FREE_DOS_MEMORY;
    driver_regs.w.dx = block->selector;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(2);
    block->address = 0; _dm_bar();
    block->selector = 0; _dm_bar();
    block->size = 0; _dm_bar();
    block->segment = 0;
}

void resize_dos_block(struct DosAllocation *block, unsigned size)
{
    if (block->locked) {
        driver_regs.w.bx = (unsigned)block->address >> 16;
        driver_regs.w.cx = (unsigned)block->address;
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
    driver_regs.w.ax = DPMI_RESIZE_DOS_MEMORY;
    driver_regs.w.bx = (size + 15) >> 4;
    driver_regs.w.dx = block->selector;
    int386(INT_DPMI, &driver_regs, &driver_regs);
    if (driver_regs.x.cflag)
        driver_fatal_error(3);
    block->size = size;
    if (block->locked) {
        driver_regs.w.ax = DPMI_UNLOCK_LINEAR_REGION;
        driver_regs.w.bx = (unsigned)block->address >> 16;
        driver_regs.w.cx = (unsigned)block->address;
        driver_regs.w.si = block->size >> 16;
        driver_regs.w.di = block->size;
        int386(INT_DPMI, &driver_regs, &driver_regs);
    }
}

void clear_driver_registers(void)
{
    memset(&driver_regs, 0, sizeof(driver_regs));
    memset(&driver_segments, 0, sizeof(driver_segments));
}

void driver_interrupt(unsigned char vector)
{
    int386(vector, &driver_regs, &driver_regs);
}

void driver_interrupt_extended(unsigned char vector)
{
    int386x(vector, &driver_regs, &driver_regs, &driver_segments);
}

void driver_real_interrupt(unsigned char vector)
{
    memset(&driver_call_frame, 0, sizeof(driver_call_frame));
    driver_call_frame.eax = driver_regs.x.eax;
    driver_call_frame.ebx = driver_regs.x.ebx;
    driver_call_frame.ecx = driver_regs.x.ecx;
    driver_call_frame.edx = driver_regs.x.edx;
    driver_call_frame.esi = driver_regs.x.esi;
    driver_call_frame.edi = driver_regs.x.edi;
    driver_call_frame.ds = driver_segments.ds;
    driver_call_frame.es = driver_segments.es;
    driver_call_frame.fs = driver_segments.fs;
    driver_call_frame.gs = driver_segments.gs;
    driver_regs.x.eax = DPMI_SIMULATE_REAL_INT;
    driver_regs.x.ebx = vector;
    driver_regs.x.ecx = 0;
    driver_regs.x.edx = 0;
    driver_regs.x.esi = 0;
    driver_regs.x.edi = FP_OFF(&driver_call_frame);
    driver_segments.ds = 0;
    driver_segments.es = FP_SEG(&driver_call_frame);
    driver_segments.fs = 0;
    driver_segments.gs = 0;
    int386x(INT_DPMI, &driver_regs, &driver_regs, &driver_segments);
    driver_regs.x.eax = driver_call_frame.eax;
    driver_regs.x.ebx = driver_call_frame.ebx;
    driver_regs.x.ecx = driver_call_frame.ecx;
    driver_regs.x.edx = driver_call_frame.edx;
    driver_regs.x.esi = driver_call_frame.esi;
    driver_regs.x.edi = driver_call_frame.edi;
    driver_segments.ds = driver_call_frame.ds;
    driver_segments.es = driver_call_frame.es;
    driver_segments.fs = driver_call_frame.fs;
    driver_segments.gs = driver_call_frame.gs;
    driver_regs.x.cflag = driver_call_frame.flags & 1;
}

void require_vga_display(void)
{
    driver_regs.w.ax = BIOS_VGA_GET_DISPLAY_COMB;
    int386(INT_BIOS_VIDEO, &driver_regs, &driver_regs);
    if (driver_regs.h.al != 0x1a || driver_regs.h.bl <= 6
        || (driver_regs.h.bl >= 9 && driver_regs.h.bl <= 12))
        driver_fatal_error(0x10);
}
