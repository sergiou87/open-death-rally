#ifndef DPMI_H
#define DPMI_H

/* DPMI (INT 31h) function codes */
#define DPMI_ALLOC_DOS_MEMORY       0x0100
#define DPMI_FREE_DOS_MEMORY        0x0101
#define DPMI_RESIZE_DOS_MEMORY      0x0102
#define DPMI_GET_REAL_INT_VECTOR    0x0200
#define DPMI_SET_REAL_INT_VECTOR    0x0201
#define DPMI_GET_PROT_INT_VECTOR    0x0204
#define DPMI_SET_PROT_INT_VECTOR    0x0205
#define DPMI_SIMULATE_REAL_INT      0x0300
#define DPMI_GET_FREE_MEMORY_INFO   0x0500
#define DPMI_ALLOC_MEMORY_BLOCK     0x0501
#define DPMI_FREE_MEMORY_BLOCK      0x0502
#define DPMI_RESIZE_MEMORY_BLOCK    0x0503
#define DPMI_LOCK_LINEAR_REGION     0x0600
#define DPMI_UNLOCK_LINEAR_REGION   0x0601

/* BIOS video (INT 10h) and DOS multiplex (INT 2Fh) function codes */
#define BIOS_VGA_GET_DISPLAY_COMB   0x1a00
#define WIN_BEGIN_CRITICAL_SECTION  0x1681
#define WIN_END_CRITICAL_SECTION    0x1682
#define DOS_IPX_INSTALL_CHECK       0x7a00

union REGS;
struct SREGS;

extern union REGS driver_regs;
extern struct SREGS driver_segments;
void clear_driver_registers(void);
void driver_interrupt(unsigned char vector);
void driver_interrupt_extended(unsigned char vector);
void driver_real_interrupt(unsigned char vector);
void require_vga_display(void);
void driver_fatal_error(int code, ...);

struct DriverAllocation {
    void *address;
    unsigned size;
    unsigned handle;
    unsigned short selector;
    unsigned char locked;
};

extern struct DriverAllocation driver_arena;
void allocate_driver_block(struct DriverAllocation *block, unsigned size, unsigned char lock);
void free_driver_block(struct DriverAllocation *block);
void resize_driver_block(struct DriverAllocation *block, unsigned size);
void initialize_native_driver(void);
void finalize_native_driver(void);
void run_driver_cleanups(void);
void register_driver_cleanup(void (*callback)(void));
void unregister_driver_cleanup(void (*callback)(void));

#pragma pack(push, 1)
struct RealModeCallFrame {
    unsigned edi, esi, ebp, reserved, ebx, edx, ecx, eax;
    short flags;
    unsigned short es, ds, fs, gs, ip, cs, sp, ss;
};

struct DosAllocation {
    void *address;
    unsigned size;
    unsigned short selector;
    unsigned short segment;
    unsigned char locked;
};

struct HeapAllocation {
    unsigned char kind;
    void *address;
    unsigned size;
    unsigned handle;
    unsigned short selector;
    unsigned short dos_segment;
    unsigned char locked;
};
#pragma pack(pop)

extern struct RealModeCallFrame driver_call_frame;

void allocate_dos_block(struct DosAllocation *block, unsigned size, unsigned char lock);
void free_dos_block(struct DosAllocation *block);
void resize_dos_block(struct DosAllocation *block, unsigned size);

struct DpmiMemoryInfo {
    unsigned long largest_free_block;
    unsigned long maximum_unlocked_pages;
    unsigned long maximum_locked_pages;
    unsigned long linear_pages;
    unsigned long unlocked_pages;
    unsigned long free_pages;
    unsigned long physical_pages;
    unsigned long free_linear_pages;
    unsigned long paging_file_pages;
    unsigned long reserved[3];
};

long query_free_memory(void);

#endif
