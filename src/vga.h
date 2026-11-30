#ifndef VGA_H
#define VGA_H

/* VGA hardware ports and linear framebuffer */
extern unsigned char *sdl_vga_framebuffer;
#define VGA_FRAMEBUFFER         (sdl_vga_framebuffer)
#define VGA_DAC_READ_INDEX      0x3c7
#define VGA_DAC_WRITE_INDEX     0x3c8
#define VGA_DAC_DATA            0x3c9
#define VGA_INPUT_STATUS_1      0x3da

/* Screen and VGA bank geometry */
#define SCREEN_WIDTH            320
#define SCREEN_HEIGHT           200
#define SCREEN_SIZE             (SCREEN_WIDTH * SCREEN_HEIGHT)
#define SCREEN_DWORDS           (SCREEN_SIZE / 4)
#define MENU_SCREEN_WIDTH       640
#define MENU_SCREEN_HEIGHT      480
#define MENU_SCREEN_SIZE        (MENU_SCREEN_WIDTH * MENU_SCREEN_HEIGHT)
#define VGA_BANK_SIZE           65536
#define VGA_BANK_DWORDS         0x4000
#define VGA_LAST_BANK_DWORDS    0x2c00
#define PALETTE_COLORS          256
#define PALETTE_BYTES           (PALETTE_COLORS * 3)

#endif
