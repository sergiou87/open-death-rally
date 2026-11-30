#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"

static uint64_t rng_state = 0xDEADBEEF87654321ULL;
static uint8_t next_u8(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint8_t)rng_state;
}

static void fill_pattern(uint8_t *buf, size_t n) {
    for (size_t i = 0; i < n; i++) buf[i] = next_u8();
}

static void clear_speedometer_ray_c(unsigned char *destination, int target_x, int start_x,
                                    int height, int value)
{
    unsigned char ch = (unsigned char)value;
    unsigned char rows = (unsigned char)height;
    int16_t delta = (int16_t)((uint16_t)((uint8_t)((uint8_t)target_x - (uint8_t)start_x)) << 8);
    int16_t step = (int16_t)((int32_t)delta / (int16_t)height);
    uint16_t accum = 0;

    do {
        int dx;
        accum = (uint16_t)(accum + (uint16_t)step);
        dx = (int)(signed char)(accum >> 8);
        if ((signed char)destination[dx] >= 64)
            destination[dx] = ch;
        destination++;
        if ((signed char)destination[dx] >= 64)
            destination[dx] = ch;
        destination += 511;
    } while (--rows != 0);
}

static void test_clear_speedometer_ray(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "mov ch, cl\n"
        "mov cl, bl\n"
        "sub al, dl\n"
        "shl ax, 8\n"
        "cwd\n"
        "idiv bx\n"
        "mov si, ax\n"
        "xor eax, eax\n"
        "1:\n"
        "add ax, si\n"
        "cwd\n"
        "shl edx, 16\n"
        "cwd\n"
        "mov dl, ah\n"
        "cmp byte ptr [edi+edx], 64\n"
        "jl 2f\n"
        "mov [edi+edx], ch\n"
        "2:\n"
        "inc edi\n"
        "cmp byte ptr [edi+edx], 64\n"
        "jl 3f\n"
        "mov [edi+edx], ch\n"
        "3:\n"
        "add edi, 511\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { FB_SZ = 512 * 64 };
    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ];
    const int targets[] = { 0, 5, 15, 30, 56, 60, 127 };
    const int starts[]  = { 0, 10, 30, 45, 56 };
    const int heights[] = { 1, 2, 3, 5, 10, 27, 40 };
    uint64_t tested = 0;

    for (size_t ti = 0; ti < sizeof(targets) / sizeof(targets[0]); ti++) {
        for (size_t si = 0; si < sizeof(starts) / sizeof(starts[0]); si++) {
            for (size_t hi = 0; hi < sizeof(heights) / sizeof(heights[0]); hi++) {
                int tx = targets[ti], sx = starts[si], h = heights[hi];
                int val = (int)next_u8();
                fill_pattern(fb_asm, FB_SZ);
                memcpy(fb_c, fb_asm, FB_SZ);
                uc_mem_write(ctx.uc, X86_DATA_ADDR, fb_asm, FB_SZ);

                x86_regs_t r = {0};
                r.edi = X86_DATA_ADDR + 256;
                r.eax = (uint32_t)tx;
                r.edx = (uint32_t)sx;
                r.ebx = (uint32_t)h;
                r.ecx = (uint32_t)val;
                x86_run_inline(&ctx, &r);
                uc_mem_read(ctx.uc, X86_DATA_ADDR, fb_asm, FB_SZ);

                clear_speedometer_ray_c(fb_c + 256, tx, sx, h, val);
                if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
                    fprintf(stderr, "FAIL clear_speedometer_ray(tx=%d, sx=%d, h=%d)\n", tx, sx, h);
                    exit(1);
                }
                tested++;
            }
        }
    }
    x86_close(&ctx);
    printf("PASS clear_speedometer_ray: %llu cases matched byte-for-byte\n",
           (unsigned long long)tested);
}

static void copy_warp_block_c(const unsigned char *source, unsigned char *destination) {
    memcpy(destination, source, 2);
    memcpy(destination + 320, source + 512, 2);
}

static void test_copy_warp_block(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "cld\n"
        "movsw\n"
        "add edi, 318\n"
        "add esi, 510\n"
        "movsw\n", NULL);

    enum { DST_SZ = 320 * 4, SRC_SZ = 512 * 4 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ], src[SRC_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint32_t src_addr = dst_addr + DST_SZ;
    uint64_t tested = 0;

    for (unsigned off = 0; off < 64; off++) {
        fill_pattern(dst_asm, DST_SZ);
        memcpy(dst_c, dst_asm, DST_SZ);
        fill_pattern(src, SRC_SZ);
        uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);
        uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);

        x86_regs_t r = {0};
        r.esi = src_addr + off;
        r.edi = dst_addr + off;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);

        copy_warp_block_c(src + off, dst_c + off);
        if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
            fprintf(stderr, "FAIL copy_warp_block(off=%u)\n", off);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS copy_warp_block: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void clear_warp_block_c(unsigned char *destination) {
    memset(destination, 0, 2);
    memset(destination + 320, 0, 2);
}

static void test_clear_warp_block(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "cld\n"
        "xor ax, ax\n"
        "stosw\n"
        "add edi, 318\n"
        "stosw\n", NULL);

    enum { DST_SZ = 320 * 4 };
    static uint8_t dst_asm[DST_SZ], dst_c[DST_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint64_t tested = 0;

    for (unsigned off = 0; off < 64; off++) {
        fill_pattern(dst_asm, DST_SZ);
        memcpy(dst_c, dst_asm, DST_SZ);
        uc_mem_write(ctx.uc, dst_addr, dst_asm, DST_SZ);

        x86_regs_t r = {0};
        r.edi = dst_addr + off;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, dst_addr, dst_asm, DST_SZ);

        clear_warp_block_c(dst_c + off);
        if (memcmp(dst_asm, dst_c, DST_SZ) != 0) {
            fprintf(stderr, "FAIL clear_warp_block(off=%u)\n", off);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS clear_warp_block: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void blit_interlaced_frame_c(uint8_t *vga, int margin, int x0, int y0,
                                    const uint8_t *src, int dst_off) {
    uint8_t *dst = vga + dst_off + x0;
    uint8_t rows = (uint8_t)((201 - y0) >> 1);
    uint32_t cols = (uint32_t)((320 - margin + x0) >> 1);
    do {
        uint32_t c = cols;
        do {
            *dst = *src;
            src += 2;
            dst += 2;
        } while (--c != 0);
        dst += 320 + margin;
        src += 704 + margin;
    } while (--rows != 0);
}

static void test_blit_interlaced_frame(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    uc_err err = uc_mem_map(ctx.uc, 0xA0000, 0x20000, UC_PROT_READ | UC_PROT_WRITE);
    if (err != UC_ERR_OK) { fprintf(stderr, "uc_mem_map 0xA0000 failed\n"); exit(1); }
    x86_asm_snippet(&ctx,
        "mov ecx, 201\n"
        "sub ecx, edi\n"
        "mov edi, 320\n"
        "add ebx, edx\n"
        "sub edi, eax\n"
        "add ebx, 0xa0000\n"
        "add edi, edx\n"
        "sar ecx, 1\n"
        "sar edi, 1\n"
        "1:\n"
        "mov edx, edi\n"
        "2:\n"
        "mov ch, [esi]\n"
        "mov [ebx], ch\n"
        "inc esi\n"
        "inc esi\n"
        "inc ebx\n"
        "inc ebx\n"
        "dec edx\n"
        "jnz 2b\n"
        "add ebx, 320\n"
        "add ebx, eax\n"
        "add esi, 704\n"
        "add esi, eax\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { VGA_SZ = 0x20000, SRC_SZ = 512 * 260 };
    static uint8_t vga_asm[VGA_SZ], vga_c[VGA_SZ], src[SRC_SZ];
    uint32_t src_addr = X86_DATA_ADDR;
    uint64_t tested = 0;

    int margins[] = {0, 2, 16, 64, 128};
    int x0s[] = {0, 1};
    int y0s[] = {0, 1, 50, 100, 198, 199};
    int dst_offs[] = {0, 320, 640};

    fill_pattern(src, SRC_SZ);
    uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);

    for (size_t im = 0; im < sizeof(margins)/sizeof(margins[0]); im++)
    for (size_t ix = 0; ix < sizeof(x0s)/sizeof(x0s[0]); ix++)
    for (size_t iy = 0; iy < sizeof(y0s)/sizeof(y0s[0]); iy++)
    for (size_t id = 0; id < sizeof(dst_offs)/sizeof(dst_offs[0]); id++) {
        int margin = margins[im], x0 = x0s[ix], y0 = y0s[iy], dst_off = dst_offs[id];
        fill_pattern(vga_asm, VGA_SZ);
        memcpy(vga_c, vga_asm, VGA_SZ);
        uc_mem_write(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

        x86_regs_t r = {0};
        r.eax = (uint32_t)margin;
        r.edx = (uint32_t)x0;
        r.edi = (uint32_t)y0;
        r.esi = src_addr;
        r.ebx = (uint32_t)dst_off;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

        blit_interlaced_frame_c(vga_c, margin, x0, y0, src, dst_off);
        if (memcmp(vga_asm, vga_c, VGA_SZ) != 0) {
            fprintf(stderr, "FAIL blit_interlaced_frame(m=%d,x0=%d,y0=%d,do=%d)\n",
                    margin, x0, y0, dst_off);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS blit_interlaced_frame: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void clear_zoom_left_c(uint8_t *vga, int row, int x) {
    uint8_t *dst = vga + (row - 0xa0000) + x;
    int16_t cur = (int16_t)x;
    for (int count = 0; count < 10; ++count) {
        if (cur >= 0) *dst = 0;
        ++dst;
        ++cur;
    }
}

static void test_clear_zoom_left(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    uc_mem_map(ctx.uc, 0xA0000, 0x20000, UC_PROT_READ | UC_PROT_WRITE);
    x86_asm_snippet(&ctx,
        "add ebx, edx\n"
        "mov cl, 10\n"
        "xor al, al\n"
        "1:\n"
        "or dx, dx\n"
        "jl 2f\n"
        "mov [ebx], al\n"
        "2:\n"
        "inc ebx\n"
        "inc dx\n"
        "dec cl\n"
        "jnz 1b\n", NULL);

    enum { VGA_SZ = 4096 };
    static uint8_t vga_asm[VGA_SZ], vga_c[VGA_SZ];
    uint64_t tested = 0;

    for (int x = -15; x <= 20; x++) {
        int row = 0xA0000 + 320;
        fill_pattern(vga_asm, VGA_SZ);
        memcpy(vga_c, vga_asm, VGA_SZ);
        uc_mem_write(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

        x86_regs_t r = {0};
        r.ebx = (uint32_t)row;
        r.edx = (uint32_t)x;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

        clear_zoom_left_c(vga_c, row, x);
        if (memcmp(vga_asm, vga_c, VGA_SZ) != 0) {
            fprintf(stderr, "FAIL clear_zoom_left(x=%d)\n", x);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS clear_zoom_left: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void scale_zoom_row_c(uint8_t *vga, int dest, const uint8_t *source, int step) {
    uint8_t *dst = vga + (dest - 0xa0000);
    uint8_t frac = (uint8_t)((step >> 8) & 0xff);
    uint8_t inc = (uint8_t)(step & 0xff);
    for (int count = 0; count < 256; ++count) {
        unsigned sum = (unsigned)frac + (unsigned)inc;
        frac = (uint8_t)sum;
        *dst = source[count];
        if (sum > 0xff) ++dst;
    }
}

static void test_scale_zoom_row(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    uc_mem_map(ctx.uc, 0xA0000, 0x20000, UC_PROT_READ | UC_PROT_WRITE);
    x86_asm_snippet(&ctx,
        "mov ecx, 256\n"
        "1:\n"
        "mov al, [ebx]\n"
        "add dh, dl\n"
        "mov [edi], al\n"
        "adc edi, 0\n"
        "inc ebx\n"
        "dec ecx\n"
        "jnz 1b\n", NULL);

    enum { VGA_SZ = 1024, SRC_SZ = 256 };
    static uint8_t vga_asm[VGA_SZ], vga_c[VGA_SZ], src[SRC_SZ];
    uint32_t src_addr = X86_DATA_ADDR;
    for (int i = 0; i < SRC_SZ; i++) src[i] = (uint8_t)i;
    uc_mem_write(ctx.uc, src_addr, src, SRC_SZ);

    uint8_t dhs[] = {0, 1, 127, 128, 254, 255};
    uint64_t tested = 0;

    for (size_t ih = 0; ih < sizeof(dhs); ih++) {
        for (int dl = 0; dl < 256; dl++) {
            int step = ((int)dhs[ih] << 8) | dl;
            int dest = 0xA0000 + 64;
            fill_pattern(vga_asm, VGA_SZ);
            memcpy(vga_c, vga_asm, VGA_SZ);
            uc_mem_write(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

            x86_regs_t r = {0};
            r.edi = (uint32_t)dest;
            r.ebx = src_addr;
            r.edx = (uint32_t)step;
            x86_run_inline(&ctx, &r);
            uc_mem_read(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

            scale_zoom_row_c(vga_c, dest, src, step);
            if (memcmp(vga_asm, vga_c, VGA_SZ) != 0) {
                fprintf(stderr, "FAIL scale_zoom_row(step=0x%04x)\n", step);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS scale_zoom_row: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void clear_zoom_right_c(uint8_t *vga, int row, int x) {
    uint8_t *dst = vga + (row - 0xa0000) + x;
    int16_t cur = (int16_t)x;
    for (int count = 0; count < 10; ++count) {
        if (cur > 255) break;
        *dst = 0;
        ++dst;
        ++cur;
    }
}

static void test_clear_zoom_right(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    uc_mem_map(ctx.uc, 0xA0000, 0x20000, UC_PROT_READ | UC_PROT_WRITE);
    x86_asm_snippet(&ctx,
        "add ebx, edx\n"
        "mov cl, 10\n"
        "xor al, al\n"
        "1:\n"
        "cmp dx, 255\n"
        "jg 2f\n"
        "mov [ebx], al\n"
        "inc ebx\n"
        "inc dx\n"
        "dec cl\n"
        "jnz 1b\n"
        "2:\n", NULL);

    enum { VGA_SZ = 4096 };
    static uint8_t vga_asm[VGA_SZ], vga_c[VGA_SZ];
    uint64_t tested = 0;

    for (int x = 240; x <= 270; x++) {
        int row = 0xA0000 + 320;
        fill_pattern(vga_asm, VGA_SZ);
        memcpy(vga_c, vga_asm, VGA_SZ);
        uc_mem_write(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

        x86_regs_t r = {0};
        r.ebx = (uint32_t)row;
        r.edx = (uint32_t)x;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, 0xA0000, vga_asm, VGA_SZ);

        clear_zoom_right_c(vga_c, row, x);
        if (memcmp(vga_asm, vga_c, VGA_SZ) != 0) {
            fprintf(stderr, "FAIL clear_zoom_right(x=%d)\n", x);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS clear_zoom_right: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void copy_outro_block_c(const uint8_t *source, uint8_t *destination) {
    memcpy(destination, source, 2);
    memcpy(destination + 320, source + 320, 2);
}

static void test_copy_outro_block(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "cld\n"
        "movsw\n"
        "add edi, 318\n"
        "add esi, 318\n"
        "movsw\n", NULL);

    enum { BUF_SZ = 320 * 4 };
    static uint8_t dst_asm[BUF_SZ], dst_c[BUF_SZ], src[BUF_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint32_t src_addr = dst_addr + BUF_SZ;
    uint64_t tested = 0;

    for (unsigned off = 0; off < 64; off++) {
        fill_pattern(dst_asm, BUF_SZ);
        memcpy(dst_c, dst_asm, BUF_SZ);
        fill_pattern(src, BUF_SZ);
        uc_mem_write(ctx.uc, dst_addr, dst_asm, BUF_SZ);
        uc_mem_write(ctx.uc, src_addr, src, BUF_SZ);

        x86_regs_t r = {0};
        r.esi = src_addr + off;
        r.edi = dst_addr + off;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, dst_addr, dst_asm, BUF_SZ);

        copy_outro_block_c(src + off, dst_c + off);
        if (memcmp(dst_asm, dst_c, BUF_SZ) != 0) {
            fprintf(stderr, "FAIL copy_outro_block(off=%u)\n", off);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS copy_outro_block: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void clear_outro_block_c(uint8_t *destination) {
    memset(destination, 0, 2);
    memset(destination + 320, 0, 2);
}

static void test_clear_outro_block(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    x86_asm_snippet(&ctx,
        "cld\n"
        "xor ax, ax\n"
        "stosw\n"
        "add edi, 318\n"
        "stosw\n", NULL);

    enum { BUF_SZ = 320 * 4 };
    static uint8_t dst_asm[BUF_SZ], dst_c[BUF_SZ];
    uint32_t dst_addr = X86_DATA_ADDR;
    uint64_t tested = 0;

    for (unsigned off = 0; off < 64; off++) {
        fill_pattern(dst_asm, BUF_SZ);
        memcpy(dst_c, dst_asm, BUF_SZ);
        uc_mem_write(ctx.uc, dst_addr, dst_asm, BUF_SZ);

        x86_regs_t r = {0};
        r.edi = dst_addr + off;
        x86_run_inline(&ctx, &r);
        uc_mem_read(ctx.uc, dst_addr, dst_asm, BUF_SZ);

        clear_outro_block_c(dst_c + off);
        if (memcmp(dst_asm, dst_c, BUF_SZ) != 0) {
            fprintf(stderr, "FAIL clear_outro_block(off=%u)\n", off);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS clear_outro_block: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

int main(void) {
    test_clear_speedometer_ray();
    test_copy_warp_block();
    test_clear_warp_block();
    test_blit_interlaced_frame();
    test_clear_zoom_left();
    test_scale_zoom_row();
    test_clear_zoom_right();
    test_copy_outro_block();
    test_clear_outro_block();
    return 0;
}
