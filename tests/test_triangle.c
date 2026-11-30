#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"

unsigned char *race_frame_buffer = NULL;

extern void draw_solid_triangle(int color, int y3, int x3,
                                int y2, int x2, int y1, int x1);
extern void draw_shaded_triangle(int shade3, int y3, int x3,
                                 int shade2, int y2, int x2,
                                 int shade1, int y1, int x1);
extern void draw_shadow_triangle(const unsigned char *table, int y3, int x3,
                                 int y2, int x2, int y1, int x1);

enum {
    FB_SZ      = 512 * 220,
    G_WS       = 0x00000, /* _triangle_workspace: 4012 * 4 = 16048 bytes */
    G_FB_PTR   = 0x10000, /* _race_frame_buffer pointer (4 bytes) */
    G_SHADE_T  = 0x10100, /* 256-byte shadow LUT */
    G_FB_DATA  = 0x20000, /* frame buffer */
};

static void load_triangle_asm(x86_ctx_t *ctx, int kind, const char *entry) {
    char as_flags[64], ld_flags[512];
    snprintf(as_flags, sizeof(as_flags), "--defsym TRIANGLE=%d", kind);
    snprintf(ld_flags, sizeof(ld_flags),
        "-e %s "
        "--defsym _triangle_workspace=0x%x "
        "--defsym _race_frame_buffer=0x%x",
        entry, X86_DATA_ADDR + G_WS, X86_DATA_ADDR + G_FB_PTR);
    x86_load_asm(ctx, "src/triangle.s", as_flags, ld_flags);
    uint32_t fb_addr = X86_DATA_ADDR + G_FB_DATA;
    uc_mem_write(ctx->uc, X86_DATA_ADDR + G_FB_PTR, &fb_addr, 4);
}

static void test_draw_solid_triangle(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_triangle_asm(&ctx, 0, "_draw_solid_triangle@28");
    uint32_t fn = x86_sym("_draw_solid_triangle@28");

    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ];
    race_frame_buffer = fb_c;

    /* Handcrafted edge cases + 150 random triangles (incl. clipping, degenerate, flat-top/bottom, negative coords) */
    int cases[][7] = {
        /* color, y3, x3, y2, x2, y1, x1 */
        { 0x42, 10, 10, 50, 100, 100, 30 },
        { 0xFF, 100, 30, 50, 100, 10, 10 },
        { 0x01, 50, 50, 50, 150, 120, 100 },  /* flat top */
        { 0x7F, 10, 100, 80, 50, 80, 150 },   /* flat bottom */
        { 0x80, 50, 10, 50, 100, 50, 200 },   /* all same y */
        { 0x33, -20, -30, 50, 150, 220, 350 },/* clips all 4 sides */
        { 0x44, -50, 10, -20, 50, -5, 100 },  /* completely above screen */
        { 0x55, 205, 10, 220, 50, 250, 100 }, /* completely below screen */
        { 0x66, 10, -50, 50, -10, 100, -5 },  /* completely left */
        { 0x77, 10, 325, 50, 350, 100, 330 }, /* completely right */
        { 0xAA, 0, 0, 200, 320, 0, 320 },     /* full screen right-top half */
        { 0xBB, 10, 318, 20, 322, 30, 319 },  /* straddles x=320 boundary */
        { 0xCC, 50, 50, 50, 50, 50, 50 },     /* single degenerate point */
        { 0xDD, 10, 80, 50, 80, 90, 80 },     /* collinear vertical line */
        { 0xEE, 10, 10, 50, 50, 90, 90 },     /* collinear diagonal line */
    };

    uint64_t tested = 0;
    uint32_t rng = 0x517CC1B7u;
    int total = (int)(sizeof(cases)/sizeof(cases[0])) + 150;

    for (int t = 0; t < total; t++) {
        int c, y3, x3, y2, x2, y1, x1;
        if (t < (int)(sizeof(cases)/sizeof(cases[0]))) {
            c = cases[t][0]; y3 = cases[t][1]; x3 = cases[t][2];
            y2 = cases[t][3]; x2 = cases[t][4]; y1 = cases[t][5]; x1 = cases[t][6];
        } else {
            rng = rng * 1664525u + 1013904223u; c  = (int)((rng >> 24) & 0xff);
            rng = rng * 1664525u + 1013904223u; y1 = (int)(rng % 280) - 40;
            rng = rng * 1664525u + 1013904223u; x1 = (int)(rng % 400) - 40;
            rng = rng * 1664525u + 1013904223u; y2 = (int)(rng % 280) - 40;
            rng = rng * 1664525u + 1013904223u; x2 = (int)(rng % 400) - 40;
            rng = rng * 1664525u + 1013904223u; y3 = (int)(rng % 280) - 40;
            rng = rng * 1664525u + 1013904223u; x3 = (int)(rng % 400) - 40;
        }

        memset(fb_asm, 0x11, FB_SZ);
        memset(fb_c, 0x11, FB_SZ);
        uc_mem_write(ctx.uc, X86_DATA_ADDR + G_FB_DATA, fb_asm, FB_SZ);

        uint32_t args[7] = {
            (uint32_t)c, (uint32_t)y3, (uint32_t)x3,
            (uint32_t)y2, (uint32_t)x2, (uint32_t)y1, (uint32_t)x1
        };
        x86_regs_t r = {0};
        x86_call_func(&ctx, fn, &r, args, 7);
        uc_mem_read(ctx.uc, X86_DATA_ADDR + G_FB_DATA, fb_asm, FB_SZ);

        draw_solid_triangle(c, y3, x3, y2, x2, y1, x1);
        if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
            fprintf(stderr, "FAIL draw_solid_triangle(t=%d: c=%d (%d,%d)(%d,%d)(%d,%d))\n",
                    t, c, x1, y1, x2, y2, x3, y3);
            exit(1);
        }
        tested++;
    }

    x86_close(&ctx);
    printf("PASS draw_solid_triangle: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void test_draw_shaded_triangle(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_triangle_asm(&ctx, 1, "_draw_shaded_triangle@36");
    uint32_t fn = x86_sym("_draw_shaded_triangle@36");

    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ];
    race_frame_buffer = fb_c;

    uint64_t tested = 0;
    uint32_t rng = 0x9E3779B9u;

    for (int t = 0; t < 160; t++) {
        int s1, y1, x1, s2, y2, x2, s3, y3, x3;
        if (t == 0) {
            s1 = 0; y1 = 10; x1 = 20; s2 = 128; y2 = 60; x2 = 180; s3 = 255; y3 = 120; x3 = 50;
        } else if (t == 1) {
            /* flat top */
            s1 = 10; y1 = 40; x1 = 30; s2 = 200; y2 = 40; x2 = 150; s3 = 100; y3 = 100; x3 = 90;
        } else if (t == 2) {
            /* flat bottom */
            s1 = 250; y1 = 20; x1 = 100; s2 = 10; y2 = 90; x2 = 40; s3 = 120; y3 = 90; x3 = 160;
        } else if (t == 3) {
            /* vertical clip top & bottom */
            s1 = 30; y1 = -20; x1 = 50; s2 = 150; y2 = 100; x2 = 250; s3 = 220; y3 = 220; x3 = 100;
        } else if (t == 4) {
            /* collinear vertical (dx == 0) */
            s1 = 0; y1 = 10; x1 = 100; s2 = 128; y2 = 50; x2 = 100; s3 = 255; y3 = 90; x3 = 100;
        } else if (t == 5) {
            /* single degenerate point */
            s1 = 42; y1 = 50; x1 = 50; s2 = 42; y2 = 50; x2 = 50; s3 = 42; y3 = 50; x3 = 50;
        } else if (t == 6) {
            /* completely above screen (ty[1] <= 0) */
            s1 = 10; y1 = -50; x1 = 20; s2 = 100; y2 = -20; x2 = 80; s3 = 200; y3 = -5; x3 = 140;
        } else if (t == 7) {
            /* completely below screen (ty[0] >= 200) */
            s1 = 10; y1 = 205; x1 = 20; s2 = 100; y2 = 220; x2 = 80; s3 = 200; y3 = 250; x3 = 140;
        } else {
            rng = rng * 1664525u + 1013904223u; s1 = (int)((rng >> 24) & 0xff);
            rng = rng * 1664525u + 1013904223u; y1 = (int)(rng % 260) - 30;
            rng = rng * 1664525u + 1013904223u; x1 = (int)(rng % 320);
            rng = rng * 1664525u + 1013904223u; s2 = (int)((rng >> 24) & 0xff);
            rng = rng * 1664525u + 1013904223u; y2 = (int)(rng % 260) - 30;
            rng = rng * 1664525u + 1013904223u; x2 = (int)(rng % 320);
            rng = rng * 1664525u + 1013904223u; s3 = (int)((rng >> 24) & 0xff);
            rng = rng * 1664525u + 1013904223u; y3 = (int)(rng % 260) - 30;
            rng = rng * 1664525u + 1013904223u; x3 = (int)(rng % 320);
        }

        memset(fb_asm, 0x22, FB_SZ);
        memset(fb_c, 0x22, FB_SZ);
        uc_mem_write(ctx.uc, X86_DATA_ADDR + G_FB_DATA, fb_asm, FB_SZ);

        uint32_t args[9] = {
            (uint32_t)s3, (uint32_t)y3, (uint32_t)x3,
            (uint32_t)s2, (uint32_t)y2, (uint32_t)x2,
            (uint32_t)s1, (uint32_t)y1, (uint32_t)x1
        };
        x86_regs_t r = {0};
        x86_call_func(&ctx, fn, &r, args, 9);
        uc_mem_read(ctx.uc, X86_DATA_ADDR + G_FB_DATA, fb_asm, FB_SZ);

        draw_shaded_triangle(s3, y3, x3, s2, y2, x2, s1, y1, x1);
        if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
            fprintf(stderr, "FAIL draw_shaded_triangle(t=%d)\n", t);
            exit(1);
        }
        tested++;
    }

    x86_close(&ctx);
    printf("PASS draw_shaded_triangle: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

static void test_draw_shadow_triangle(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_triangle_asm(&ctx, 2, "_draw_shadow_triangle@28");
    uint32_t fn = x86_sym("_draw_shadow_triangle@28");

    static uint8_t fb_asm[FB_SZ], fb_c[FB_SZ], lut[256];
    for (int i = 0; i < 256; i++) lut[i] = (uint8_t)((i * 73 + 19) & 0xff);
    uc_mem_write(ctx.uc, X86_DATA_ADDR + G_SHADE_T, lut, sizeof(lut));
    race_frame_buffer = fb_c;

    uint64_t tested = 0;
    uint32_t rng = 0xCAFE1234u;

    for (int t = 0; t < 160; t++) {
        int y1, x1, y2, x2, y3, x3;
        if (t == 0) {
            /* Full screen covers all 256 pixel values */
            y1 = 0; x1 = 0; y2 = 0; x2 = 320; y3 = 200; x3 = 320;
        } else if (t == 1) {
            /* Straddles right_limit=319 */
            y1 = 10; x1 = 315; y2 = 20; x2 = 325; y3 = 30; x3 = 318;
        } else if (t == 2) {
            /* Completely above screen (ty[1] <= 0) */
            y1 = -50; x1 = 20; y2 = -20; x2 = 80; y3 = -5; x3 = 140;
        } else if (t == 3) {
            /* All same y (ty[0] == ty[1]) */
            y1 = 50; x1 = 10; y2 = 50; x2 = 100; y3 = 50; x3 = 200;
        } else {
            rng = rng * 1664525u + 1013904223u; y1 = (int)(rng % 280) - 40;
            rng = rng * 1664525u + 1013904223u; x1 = (int)(rng % 400) - 40;
            rng = rng * 1664525u + 1013904223u; y2 = (int)(rng % 280) - 40;
            rng = rng * 1664525u + 1013904223u; x2 = (int)(rng % 400) - 40;
            rng = rng * 1664525u + 1013904223u; y3 = (int)(rng % 280) - 40;
            rng = rng * 1664525u + 1013904223u; x3 = (int)(rng % 400) - 40;
        }

        for (int i = 0; i < FB_SZ; i++) fb_asm[i] = (uint8_t)(i & 0xff);
        memcpy(fb_c, fb_asm, FB_SZ);
        uc_mem_write(ctx.uc, X86_DATA_ADDR + G_FB_DATA, fb_asm, FB_SZ);

        uint32_t args[7] = {
            X86_DATA_ADDR + G_SHADE_T, (uint32_t)y3, (uint32_t)x3,
            (uint32_t)y2, (uint32_t)x2, (uint32_t)y1, (uint32_t)x1
        };
        x86_regs_t r = {0};
        x86_call_func(&ctx, fn, &r, args, 7);
        uc_mem_read(ctx.uc, X86_DATA_ADDR + G_FB_DATA, fb_asm, FB_SZ);

        draw_shadow_triangle(lut, y3, x3, y2, x2, y1, x1);
        if (memcmp(fb_asm, fb_c, FB_SZ) != 0) {
            fprintf(stderr, "FAIL draw_shadow_triangle(t=%d)\n", t);
            exit(1);
        }
        tested++;
    }

    x86_close(&ctx);
    printf("PASS draw_shadow_triangle: %llu cases (incl. all 256 LUT entries) matched byte-for-byte\n",
           (unsigned long long)tested);
}

int main(void) {
    test_draw_solid_triangle();
    test_draw_shaded_triangle();
    test_draw_shadow_triangle();
    return 0;
}
