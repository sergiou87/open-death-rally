#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"
#include "../src/drvclean_c.c"

static uint8_t c_call_log[256];
static uint32_t c_call_cnt = 0;
static void stub0(void) { c_call_log[c_call_cnt++] = 0; }
static void stub1(void) { c_call_log[c_call_cnt++] = 1; }
static void stub2(void) { c_call_log[c_call_cnt++] = 2; }
static void stub3(void) { c_call_log[c_call_cnt++] = 3; }
static void (* const stubs[4])(void) = { stub0, stub1, stub2, stub3 };

static uint32_t ptr_to_u32(void (*fn)(void)) {
    if (!fn) return 0;
    for (uint32_t i = 0; i < 4; i++) {
        if (fn == stubs[i]) return 0x00180000u + i * 0x40u;
    }
    fprintf(stderr, "unknown stub\n");
    exit(1);
}

static void test_compact_driver_cleanups(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    char ld_flags[256];
    snprintf(ld_flags, sizeof(ld_flags),
             "-e compact_driver_cleanups_ --defsym _driver_cleanup_callbacks=0x%x",
             X86_DATA_ADDR);
    x86_load_asm(&ctx, "src/drvclean.s", "--defsym OPERATION=0", ld_flags);
    uint32_t fn = x86_sym("compact_driver_cleanups_");

    uint32_t tbl_asm[64], tbl_c[64];
    uint64_t tested = 0;

    /* Test empty, full, single-slot at every position 0..63, and randomized sparse/dense patterns */
    uint32_t rng = 0xCAFEBABEu;
    for (int t = 0; t < 200; t++) {
        memset(tbl_asm, 0, sizeof(tbl_asm));
        memset(driver_cleanup_callbacks, 0, sizeof(driver_cleanup_callbacks));

        if (t == 0) {
            /* all zeros */
        } else if (t == 1) {
            for (int i = 0; i < 64; i++) {
                driver_cleanup_callbacks[i] = stubs[i & 3];
                tbl_asm[i] = ptr_to_u32(stubs[i & 3]);
            }
        } else if (t < 66) {
            int pos = t - 2;
            driver_cleanup_callbacks[pos] = stubs[pos & 3];
            tbl_asm[pos] = ptr_to_u32(stubs[pos & 3]);
        } else {
            for (int i = 0; i < 64; i++) {
                rng = rng * 1664525u + 1013904223u;
                if ((rng >> 28) < 5) {
                    void (*s)(void) = stubs[(rng >> 20) & 3];
                    driver_cleanup_callbacks[i] = s;
                    tbl_asm[i] = ptr_to_u32(s);
                }
            }
        }

        uc_mem_write(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));
        x86_regs_t r = {0};
        x86_call_func(&ctx, fn, &r, NULL, 0);
        uc_mem_read(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));

        compact_driver_cleanups();
        for (int i = 0; i < 64; i++) tbl_c[i] = ptr_to_u32(driver_cleanup_callbacks[i]);

        if (memcmp(tbl_asm, tbl_c, sizeof(tbl_asm)) != 0) {
            fprintf(stderr, "FAIL compact_driver_cleanups(case=%d)\n", t);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS compact_driver_cleanups: %llu cases matched\n", (unsigned long long)tested);
}

static void load_all_drvclean(x86_ctx_t *ctx) {
    char cmd[2048];
    snprintf(cmd, sizeof(cmd),
             "i686-elf-as --32 --defsym OPERATION=0 src/drvclean.s -o /tmp/odr_dc0.o && "
             "i686-elf-as --32 --defsym OPERATION=1 src/drvclean.s -o /tmp/odr_dc1.o && "
             "i686-elf-as --32 --defsym OPERATION=2 src/drvclean.s -o /tmp/odr_dc2.o && "
             "i686-elf-as --32 --defsym OPERATION=3 src/drvclean.s -o /tmp/odr_dc3.o && "
             "i686-elf-ld -m elf_i386 -Ttext=0x%x -e compact_driver_cleanups_ "
             "--defsym _driver_cleanup_callbacks=0x%x "
             "/tmp/odr_dc0.o /tmp/odr_dc1.o /tmp/odr_dc2.o /tmp/odr_dc3.o -o /tmp/odr_file.elf && "
             "i686-elf-objcopy -O binary /tmp/odr_file.elf /tmp/odr_file.bin",
             X86_CODE_ADDR, X86_DATA_ADDR);
    if (system(cmd) != 0) { fprintf(stderr, "link drvclean failed\n"); exit(1); }
    x86_load_bin(ctx, "/tmp/odr_file.bin", X86_CODE_ADDR);
}

static void test_register_driver_cleanup(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_all_drvclean(&ctx);
    uint32_t fn = x86_sym("register_driver_cleanup_");

    uint32_t tbl_asm[64], tbl_c[64];
    uint64_t tested = 0;

    /* Test registering into empty, partially filled, duplicate, and with trailing gaps */
    for (int fill = 0; fill <= 64; fill += (fill < 60 ? 3 : 1)) {
        for (int s = 0; s < 5; s++) {
            void (*target)(void) = (s < 4) ? stubs[s] : NULL;
            memset(tbl_asm, 0, sizeof(tbl_asm));
            memset(driver_cleanup_callbacks, 0, sizeof(driver_cleanup_callbacks));
            for (int i = 0; i < fill; i++) {
                void (*cb)(void) = stubs[i % 3]; /* stub3 is always new */
                driver_cleanup_callbacks[i] = cb;
                tbl_asm[i] = ptr_to_u32(cb);
            }
            /* Also test a gap after a null terminator (compact must move it up) */
            if (fill + 2 < 64) {
                driver_cleanup_callbacks[fill + 2] = stubs[2];
                tbl_asm[fill + 2] = ptr_to_u32(stubs[2]);
            }

            uc_mem_write(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));
            x86_regs_t r = {0};
            r.eax = ptr_to_u32(target);
            x86_call_func(&ctx, fn, &r, NULL, 0);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));

            register_driver_cleanup(target);
            for (int i = 0; i < 64; i++) tbl_c[i] = ptr_to_u32(driver_cleanup_callbacks[i]);

            if (memcmp(tbl_asm, tbl_c, sizeof(tbl_asm)) != 0) {
                fprintf(stderr, "FAIL register_driver_cleanup(fill=%d,s=%d)\n", fill, s);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS register_driver_cleanup: %llu cases matched\n", (unsigned long long)tested);
}

static void test_unregister_driver_cleanup(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_all_drvclean(&ctx);
    uint32_t fn = x86_sym("unregister_driver_cleanup_");

    uint32_t tbl_asm[64], tbl_c[64];
    uint64_t tested = 0;

    for (int fill = 0; fill <= 64; fill += (fill < 60 ? 3 : 1)) {
        for (int s = 0; s < 5; s++) {
            void (*target)(void) = (s < 4) ? stubs[s] : NULL;
            memset(tbl_asm, 0, sizeof(tbl_asm));
            memset(driver_cleanup_callbacks, 0, sizeof(driver_cleanup_callbacks));
            for (int i = 0; i < fill; i++) {
                void (*cb)(void) = stubs[i % 3];
                driver_cleanup_callbacks[i] = cb;
                tbl_asm[i] = ptr_to_u32(cb);
            }
            if (fill + 2 < 64) {
                driver_cleanup_callbacks[fill + 2] = stubs[3];
                tbl_asm[fill + 2] = ptr_to_u32(stubs[3]);
            }

            uc_mem_write(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));
            x86_regs_t r = {0};
            r.eax = ptr_to_u32(target);
            x86_call_func(&ctx, fn, &r, NULL, 0);
            uc_mem_read(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));

            unregister_driver_cleanup(target);
            for (int i = 0; i < 64; i++) tbl_c[i] = ptr_to_u32(driver_cleanup_callbacks[i]);

            if (memcmp(tbl_asm, tbl_c, sizeof(tbl_asm)) != 0) {
                fprintf(stderr, "FAIL unregister_driver_cleanup(fill=%d,s=%d)\n", fill, s);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS unregister_driver_cleanup: %llu cases matched\n", (unsigned long long)tested);
}

static void test_run_driver_cleanups(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_all_drvclean(&ctx);
    uint32_t fn = x86_sym("run_driver_cleanups_");

    /* Place 4 tiny x86 stubs at 0x00180000 + i*0x10 that log i to X86_DATA_ADDR+0x1000 */
    const uint32_t log_addr = X86_DATA_ADDR + 0x1000;
    const uint32_t cnt_addr = X86_DATA_ADDR + 0x1100;
    for (uint32_t i = 0; i < 4; i++) {
        char sbuf[512];
        snprintf(sbuf, sizeof(sbuf),
            "mov eax, dword ptr [0x%x]\n"
            "mov byte ptr [0x%x + eax], %u\n"
            "inc eax\n"
            "mov dword ptr [0x%x], eax\n"
            "ret\n", cnt_addr, log_addr, i, cnt_addr);
        FILE *f = fopen("/tmp/odr_stub.s", "w");
        fprintf(f, ".intel_syntax noprefix\n.text\n.globl _start\n_start:\n%s", sbuf);
        fclose(f);
        char cmd[512];
        snprintf(cmd, sizeof(cmd),
            "i686-elf-as --32 /tmp/odr_stub.s -o /tmp/odr_stub.o && "
            "i686-elf-ld -m elf_i386 -Ttext=0x%x /tmp/odr_stub.o -o /tmp/odr_stub.elf && "
            "i686-elf-objcopy -O binary /tmp/odr_stub.elf /tmp/odr_stub.bin",
            0x00180000u + i * 0x40u);
        if (system(cmd) != 0) exit(1);
        x86_load_bin(&ctx, "/tmp/odr_stub.bin", 0x00180000u + i * 0x40u);
    }

    uint32_t tbl_asm[64], tbl_c[64];
    uint8_t asm_log[256];
    uint32_t asm_cnt;
    uint32_t rng = 0x12345678u;
    uint64_t tested = 0;

    for (int t = 0; t < 100; t++) {
        memset(tbl_asm, 0, sizeof(tbl_asm));
        memset(driver_cleanup_callbacks, 0, sizeof(driver_cleanup_callbacks));
        if (t > 0) {
            for (int i = 0; i < 64; i++) {
                rng = rng * 1664525u + 1013904223u;
                if ((rng >> 28) < 6) {
                    void (*s)(void) = stubs[(rng >> 20) & 3];
                    driver_cleanup_callbacks[i] = s;
                    tbl_asm[i] = ptr_to_u32(s);
                }
            }
        }

        uint32_t zero = 0;
        memset(asm_log, 0, sizeof(asm_log));
        uc_mem_write(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));
        uc_mem_write(ctx.uc, log_addr, asm_log, sizeof(asm_log));
        uc_mem_write(ctx.uc, cnt_addr, &zero, 4);

        x86_regs_t r = {0};
        x86_call_func(&ctx, fn, &r, NULL, 0);
        uc_mem_read(ctx.uc, X86_DATA_ADDR, tbl_asm, sizeof(tbl_asm));
        uc_mem_read(ctx.uc, log_addr, asm_log, sizeof(asm_log));
        uc_mem_read(ctx.uc, cnt_addr, &asm_cnt, 4);

        c_call_cnt = 0;
        memset(c_call_log, 0, sizeof(c_call_log));
        run_driver_cleanups();
        for (int i = 0; i < 64; i++) tbl_c[i] = ptr_to_u32(driver_cleanup_callbacks[i]);

        if (asm_cnt != c_call_cnt || memcmp(asm_log, c_call_log, asm_cnt) != 0 ||
            memcmp(tbl_asm, tbl_c, sizeof(tbl_asm)) != 0) {
            fprintf(stderr, "FAIL run_driver_cleanups(case=%d): asm_cnt=%u c_cnt=%u\n",
                    t, asm_cnt, c_call_cnt);
            exit(1);
        }
        tested++;
    }
    x86_close(&ctx);
    printf("PASS run_driver_cleanups: %llu cases matched (call order + table)\n",
           (unsigned long long)tested);
}

int main(void) {
    test_compact_driver_cleanups();
    test_register_driver_cleanup();
    test_unregister_driver_cleanup();
    test_run_driver_cleanups();
    return 0;
}
