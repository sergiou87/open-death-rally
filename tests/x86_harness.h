#ifndef X86_HARNESS_H
#define X86_HARNESS_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unicorn/unicorn.h>

#define X86_CODE_ADDR     0x00100000u
#define X86_CODE_SIZE     0x00100000u
#define X86_SENTINEL_ADDR 0x001F0000u
#define X86_STACK_BASE    0x00200000u
#define X86_STACK_SIZE    0x00100000u
#define X86_STACK_TOP     0x002F0000u
#define X86_DATA_ADDR     0x00400000u
#define X86_DATA_SIZE     0x00800000u

typedef struct {
    uc_engine *uc;
    uint32_t code_end;
} x86_ctx_t;

typedef struct {
    uint32_t eax, ebx, ecx, edx, esi, edi, ebp, esp;
} x86_regs_t;

static inline void x86_die(const char *msg, uc_err err) {
    fprintf(stderr, "FATAL: %s (uc_err=%d: %s)\n", msg, err, uc_strerror(err));
    exit(1);
}

static inline void x86_init(x86_ctx_t *ctx) {
    uc_err err = uc_open(UC_ARCH_X86, UC_MODE_32, &ctx->uc);
    if (err != UC_ERR_OK) x86_die("uc_open", err);
    if ((err = uc_mem_map(ctx->uc, X86_CODE_ADDR, X86_CODE_SIZE, UC_PROT_ALL)) != UC_ERR_OK)
        x86_die("map code", err);
    if ((err = uc_mem_map(ctx->uc, X86_STACK_BASE, X86_STACK_SIZE, UC_PROT_ALL)) != UC_ERR_OK)
        x86_die("map stack", err);
    if ((err = uc_mem_map(ctx->uc, X86_DATA_ADDR, X86_DATA_SIZE, UC_PROT_ALL)) != UC_ERR_OK)
        x86_die("map data", err);
    /* Write HLT at sentinel */
    uint8_t hlt = 0xF4;
    uc_mem_write(ctx->uc, X86_SENTINEL_ADDR, &hlt, 1);
    ctx->code_end = X86_CODE_ADDR;
}

static inline void x86_close(x86_ctx_t *ctx) {
    if (ctx->uc) {
        uc_close(ctx->uc);
        ctx->uc = NULL;
    }
}

static inline size_t x86_load_bin(x86_ctx_t *ctx, const char *bin_path, uint32_t addr) {
    FILE *f = fopen(bin_path, "rb");
    if (!f) {
        fprintf(stderr, "FATAL: cannot open %s\n", bin_path);
        exit(1);
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf || fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        fprintf(stderr, "FATAL: read failed %s\n", bin_path);
        exit(1);
    }
    fclose(f);
    uc_err err = uc_mem_write(ctx->uc, addr, buf, (size_t)sz);
    free(buf);
    if (err != UC_ERR_OK) x86_die("uc_mem_write bin", err);
    ctx->code_end = addr + (uint32_t)sz;
    return (size_t)sz;
}

/* Assemble an Intel-syntax snippet at X86_CODE_ADDR and load it into Unicorn. */
static inline size_t x86_asm_snippet(x86_ctx_t *ctx, const char *intel_asm, const char *extra_ld_flags) {
    const char *s_path = "/tmp/odr_snip.s";
    const char *o_path = "/tmp/odr_snip.o";
    const char *e_path = "/tmp/odr_snip.elf";
    const char *b_path = "/tmp/odr_snip.bin";

    FILE *f = fopen(s_path, "w");
    if (!f) { perror("fopen snip"); exit(1); }
    fprintf(f, ".intel_syntax noprefix\n.text\n.globl _start\n_start:\n%s\n", intel_asm);
    fclose(f);

    char cmd[2048];
    snprintf(cmd, sizeof(cmd),
             "i686-elf-as --32 %s -o %s && "
             "i686-elf-ld -m elf_i386 -Ttext=0x%x %s %s -o %s && "
             "i686-elf-objcopy -O binary %s %s",
             s_path, o_path, X86_CODE_ADDR,
             extra_ld_flags ? extra_ld_flags : "",
             o_path, e_path, e_path, b_path);
    int rc = system(cmd);
    if (rc != 0) {
        fprintf(stderr, "FATAL: assemble failed (rc=%d)\n", rc);
        exit(1);
    }
    return x86_load_bin(ctx, b_path, X86_CODE_ADDR);
}

static inline void x86_set_regs(x86_ctx_t *ctx, const x86_regs_t *r) {
    uc_reg_write(ctx->uc, UC_X86_REG_EAX, &r->eax);
    uc_reg_write(ctx->uc, UC_X86_REG_EBX, &r->ebx);
    uc_reg_write(ctx->uc, UC_X86_REG_ECX, &r->ecx);
    uc_reg_write(ctx->uc, UC_X86_REG_EDX, &r->edx);
    uc_reg_write(ctx->uc, UC_X86_REG_ESI, &r->esi);
    uc_reg_write(ctx->uc, UC_X86_REG_EDI, &r->edi);
    uc_reg_write(ctx->uc, UC_X86_REG_EBP, &r->ebp);
    uc_reg_write(ctx->uc, UC_X86_REG_ESP, &r->esp);
    uint32_t eflags = 0x202; /* IF=1, DF=0 */
    uc_reg_write(ctx->uc, UC_X86_REG_EFLAGS, &eflags);
}

static inline void x86_get_regs(x86_ctx_t *ctx, x86_regs_t *r) {
    uc_reg_read(ctx->uc, UC_X86_REG_EAX, &r->eax);
    uc_reg_read(ctx->uc, UC_X86_REG_EBX, &r->ebx);
    uc_reg_read(ctx->uc, UC_X86_REG_ECX, &r->ecx);
    uc_reg_read(ctx->uc, UC_X86_REG_EDX, &r->edx);
    uc_reg_read(ctx->uc, UC_X86_REG_ESI, &r->esi);
    uc_reg_read(ctx->uc, UC_X86_REG_EDI, &r->edi);
    uc_reg_read(ctx->uc, UC_X86_REG_EBP, &r->ebp);
    uc_reg_read(ctx->uc, UC_X86_REG_ESP, &r->esp);
}

/* Run inline code from X86_CODE_ADDR to ctx->code_end. */
static inline void x86_run_inline(x86_ctx_t *ctx, x86_regs_t *r) {
    r->esp = X86_STACK_TOP;
    x86_set_regs(ctx, r);
    uc_err err = uc_emu_start(ctx->uc, X86_CODE_ADDR, ctx->code_end, 0, 0);
    if (err != UC_ERR_OK) x86_die("uc_emu_start inline", err);
    x86_get_regs(ctx, r);
}

/* Call a function at entry_addr that returns with RET / RET N.
 * Stack arguments (if any) are pushed before calling: args[0] at [esp+4], args[1] at [esp+8], etc. */
static inline void x86_call_func(x86_ctx_t *ctx, uint32_t entry_addr, x86_regs_t *r,
                                 const uint32_t *stack_args, int nargs) {
    uint32_t esp = X86_STACK_TOP - (uint32_t)(nargs + 1) * 4u;
    uint32_t ret_addr = X86_SENTINEL_ADDR;
    uc_mem_write(ctx->uc, esp, &ret_addr, 4);
    for (int i = 0; i < nargs; i++) {
        uc_mem_write(ctx->uc, esp + (uint32_t)(i + 1) * 4u, &stack_args[i], 4);
    }
    r->esp = esp;
    x86_set_regs(ctx, r);
    uc_err err = uc_emu_start(ctx->uc, entry_addr, X86_SENTINEL_ADDR, 0, 0);
    if (err != UC_ERR_OK) x86_die("uc_emu_start func", err);
    x86_get_regs(ctx, r);
}

/* Assemble an .s file (with optional extra as/ld flags) at X86_CODE_ADDR and load into Unicorn. */
static inline size_t x86_load_asm(x86_ctx_t *ctx, const char *s_path,
                                  const char *extra_as_flags, const char *extra_ld_flags) {
    const char *o_path = "/tmp/odr_file.o";
    const char *e_path = "/tmp/odr_file.elf";
    const char *b_path = "/tmp/odr_file.bin";

    char cmd[2048];
    snprintf(cmd, sizeof(cmd),
             "i686-elf-as --32 %s %s -o %s && "
             "i686-elf-ld -m elf_i386 -Ttext=0x%x %s %s -o %s && "
             "i686-elf-objcopy -O binary %s %s",
             extra_as_flags ? extra_as_flags : "", s_path, o_path,
             X86_CODE_ADDR, extra_ld_flags ? extra_ld_flags : "",
             o_path, e_path, e_path, b_path);
    int rc = system(cmd);
    if (rc != 0) {
        fprintf(stderr, "FATAL: assemble %s failed (rc=%d)\n", s_path, rc);
        exit(1);
    }
    return x86_load_bin(ctx, b_path, X86_CODE_ADDR);
}

/* Look up a symbol address in the most recently loaded /tmp/odr_file.elf via i686-elf-nm. */
static inline uint32_t x86_sym(const char *sym_name) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "i686-elf-nm /tmp/odr_file.elf");
    FILE *p = popen(cmd, "r");
    if (!p) { perror("popen nm"); exit(1); }
    char line[512];
    while (fgets(line, sizeof(line), p)) {
        unsigned long addr = 0;
        char type = 0;
        char name[256] = {0};
        if (sscanf(line, "%lx %c %255s", &addr, &type, name) == 3) {
            if (strcmp(name, sym_name) == 0) {
                pclose(p);
                return (uint32_t)addr;
            }
        }
    }
    pclose(p);
    fprintf(stderr, "FATAL: symbol '%s' not found in /tmp/odr_file.elf\n", sym_name);
    exit(1);
}

#endif
