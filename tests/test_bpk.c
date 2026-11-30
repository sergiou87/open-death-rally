#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "x86_harness.h"

/* Provide BPK globals matching src/bpkdata.c */
#pragma pack(push, 1)
struct BpkDictionaryEntry {
    unsigned short prefix;
    unsigned char suffix;
};
#pragma pack(pop)

struct BpkDictionaryEntry bpk_dictionary[4096];
unsigned short bpk_code_masks[4] = {0x1ff, 0x3ff, 0x7ff, 0xfff};
unsigned bpk_stack_depth = 0;
unsigned bpk_bit_offset = 0;
unsigned bpk_code_width = 9;
unsigned short bpk_code_limit = 0x200;
unsigned short bpk_previous_code = 0;
unsigned short bpk_walk_code = 0;
unsigned short bpk_input_code = 0;
unsigned short bpk_next_code = 0x102;
unsigned char bpk_first_character = 0;
unsigned char bpk_previous_character = 0;
const unsigned char *bpk_input = 0;
unsigned char *bpk_output = 0;
unsigned bpk_output_count = 0;
int bpk_decoded_count = 0;
int bpk_skip_count = 0;
int bpk_output_limit = 0;
unsigned char bpk_slice_finished = 0;

/* Include C implementation (suppress duplicate struct def via macro or separate) */
extern void bpk_decode(void *destination, const void *packed);
extern void bpk_decode_slice(int size, int skip, void *destination, const void *packed);

/* Simple BPK LZW encoder (9..12 bits, LSB-first, CLEAR=0x101, EOF=0x100, ROL3 pre-transform) */
static size_t bpk_encode(uint8_t *out, const uint8_t *in, size_t len, int force_clear_at) {
    memset(out, 0, len * 2 + 64);
    size_t bit_pos = 0;
    #define EMIT(code, width) do { \
        uint32_t _c = (uint32_t)(code); \
        for (int _b = 0; _b < (width); _b++) { \
            if ((_c >> _b) & 1u) out[bit_pos >> 3] |= (uint8_t)(1u << (bit_pos & 7)); \
            bit_pos++; \
        } \
    } while (0)

    if (len == 0) {
        EMIT(0x100, 9);
        return (bit_pos + 7) / 8 + 4;
    }

    static int16_t dict_prefix[4096];
    static uint8_t dict_suffix[4096];
    int width = 9;
    int limit = 0x200;
    int next_code = 0x102;

    EMIT(0x101, width);
    uint8_t first = (uint8_t)((in[0] << 3) | (in[0] >> 5));
    int cur = first;

    for (size_t i = 1; i < len; i++) {
        uint8_t ch = (uint8_t)((in[i] << 3) | (in[i] >> 5));
        int found = -1;
        for (int c = 0x102; c < next_code; c++) {
            if (dict_prefix[c] == cur && dict_suffix[c] == ch) {
                found = c;
                break;
            }
        }
        if (found >= 0) {
            cur = found;
        } else {
            EMIT(cur, width);
            if (next_code < 4096) {
                dict_prefix[next_code] = (int16_t)cur;
                dict_suffix[next_code] = ch;
                next_code++;
                if (next_code > limit && width < 12) {
                    width++;
                    limit <<= 1;
                }
            }
            cur = ch;
            if ((force_clear_at > 0 && next_code >= force_clear_at) || next_code >= 4095) {
                EMIT(cur, width);
                if (i + 1 < len) {
                    EMIT(0x101, width);
                    width = 9;
                    limit = 0x200;
                    next_code = 0x102;
                    i++;
                    cur = (uint8_t)((in[i] << 3) | (in[i] >> 5));
                } else {
                    EMIT(0x100, width);
                    return (bit_pos + 7) / 8 + 4;
                }
            }
        }
    }
    EMIT(cur, width);
    EMIT(0x100, width);
    #undef EMIT
    return (bit_pos + 7) / 8 + 4;
}

/* Memory layout for BPK globals in Unicorn at X86_DATA_ADDR */
enum {
    G_DICT      = 0x00000, /* 4096 * 3 = 12288 bytes */
    G_MASKS     = 0x04000, /* 8 bytes */
    G_STACK_D   = 0x04010,
    G_BIT_OFF   = 0x04014,
    G_WIDTH     = 0x04018,
    G_LIMIT     = 0x0401C,
    G_PREV_C    = 0x04020,
    G_WALK_C    = 0x04024,
    G_IN_C      = 0x04028,
    G_NEXT_C    = 0x0402C,
    G_FIRST_CH  = 0x04030,
    G_PREV_CH   = 0x04034,
    G_INPUT     = 0x04038,
    G_OUTPUT    = 0x0403C,
    G_OUT_CNT   = 0x04040,
    G_DEC_CNT   = 0x04044,
    G_SKIP_CNT  = 0x04048,
    G_OUT_LIM   = 0x0404C,
    G_FINISHED  = 0x04050,
    BUF_IN      = 0x10000,
    BUF_OUT     = 0x50000,
};

static void load_bpk_asm(x86_ctx_t *ctx) {
    char ld[2048];
    snprintf(ld, sizeof(ld),
        "-e _bpk_decode@8 "
        "--defsym _bpk_dictionary=0x%x "
        "--defsym _bpk_code_masks=0x%x "
        "--defsym _bpk_stack_depth=0x%x "
        "--defsym _bpk_bit_offset=0x%x "
        "--defsym _bpk_code_width=0x%x "
        "--defsym _bpk_code_limit=0x%x "
        "--defsym _bpk_previous_code=0x%x "
        "--defsym _bpk_walk_code=0x%x "
        "--defsym _bpk_input_code=0x%x "
        "--defsym _bpk_next_code=0x%x "
        "--defsym _bpk_first_character=0x%x "
        "--defsym _bpk_previous_character=0x%x "
        "--defsym _bpk_input=0x%x "
        "--defsym _bpk_output=0x%x "
        "--defsym _bpk_output_count=0x%x "
        "--defsym _bpk_decoded_count=0x%x "
        "--defsym _bpk_skip_count=0x%x "
        "--defsym _bpk_output_limit=0x%x "
        "--defsym _bpk_slice_finished=0x%x",
        X86_DATA_ADDR + G_DICT, X86_DATA_ADDR + G_MASKS,
        X86_DATA_ADDR + G_STACK_D, X86_DATA_ADDR + G_BIT_OFF,
        X86_DATA_ADDR + G_WIDTH, X86_DATA_ADDR + G_LIMIT,
        X86_DATA_ADDR + G_PREV_C, X86_DATA_ADDR + G_WALK_C,
        X86_DATA_ADDR + G_IN_C, X86_DATA_ADDR + G_NEXT_C,
        X86_DATA_ADDR + G_FIRST_CH, X86_DATA_ADDR + G_PREV_CH,
        X86_DATA_ADDR + G_INPUT, X86_DATA_ADDR + G_OUTPUT,
        X86_DATA_ADDR + G_OUT_CNT, X86_DATA_ADDR + G_DEC_CNT,
        X86_DATA_ADDR + G_SKIP_CNT, X86_DATA_ADDR + G_OUT_LIM,
        X86_DATA_ADDR + G_FINISHED);
    x86_load_asm(ctx, "src/bpk.s", NULL, ld);
    uint16_t masks[4] = {0x1ff, 0x3ff, 0x7ff, 0xfff};
    uc_mem_write(ctx->uc, X86_DATA_ADDR + G_MASKS, masks, sizeof(masks));
}

static void test_bpk_decode(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_bpk_asm(&ctx);
    uint32_t fn = x86_sym("_bpk_decode@8");

    enum { MAX_RAW = 16384, MAX_PKT = 36000 };
    static uint8_t raw[MAX_RAW], pkt[MAX_PKT], out_asm[MAX_RAW + 64], out_c[MAX_RAW + 64];
    uint64_t tested = 0;

    /* Cases:
     * 0: empty
     * 1..256: every single byte 0..255
     * 257: KwKwK heavy run (2000 identical bytes)
     * 258: all 256 bytes repeated 4x
     * 259: 9->10->11->12 bit width transitions (8000 semi-random bytes)
     * 260: mid-stream CLEAR reset (force_clear_at=300)
     * 261: mid-stream CLEAR reset at 10-bit boundary (force_clear_at=520)
     * 262..279: varied random lengths & patterns
     */
    uint32_t rng = 0xDEADBEEFu;
    for (int tc = 0; tc < 280; tc++) {
        size_t len = 0;
        int clear_at = 0;
        if (tc == 0) {
            len = 0;
        } else if (tc <= 256) {
            len = 1;
            raw[0] = (uint8_t)(tc - 1);
        } else if (tc == 257) {
            len = 2000;
            memset(raw, 0x5A, len);
        } else if (tc == 258) {
            len = 1024;
            for (size_t i = 0; i < len; i++) raw[i] = (uint8_t)(i & 0xff);
        } else if (tc == 259) {
            len = 14000;
            for (size_t i = 0; i < len; i++) {
                rng = rng * 1664525u + 1013904223u;
                raw[i] = (uint8_t)((rng >> 24) & 0xff);
            }
        } else if (tc == 260) {
            len = 1500;
            clear_at = 300;
            for (size_t i = 0; i < len; i++) raw[i] = (uint8_t)((i * 7 + (i >> 4)) & 0x1f);
        } else if (tc == 261) {
            len = 3000;
            clear_at = 520;
            for (size_t i = 0; i < len; i++) {
                rng = rng * 1664525u + 1013904223u;
                raw[i] = (uint8_t)((rng >> 26) & 0x1f);
            }
        } else {
            rng = rng * 1664525u + 1013904223u;
            len = 1 + (rng % 1500);
            for (size_t i = 0; i < len; i++) {
                rng = rng * 1664525u + 1013904223u;
                raw[i] = (uint8_t)((rng >> 24) % ((tc & 1) ? 8 : 256));
            }
        }

        size_t pkt_len = bpk_encode(pkt, raw, len, clear_at);
        memset(out_asm, 0xEE, len + 32);
        memset(out_c, 0xEE, len + 32);
        uc_mem_write(ctx.uc, X86_DATA_ADDR + BUF_IN, pkt, pkt_len);
        uc_mem_write(ctx.uc, X86_DATA_ADDR + BUF_OUT, out_asm, len + 32);

        uint32_t args[2] = { X86_DATA_ADDR + BUF_OUT, X86_DATA_ADDR + BUF_IN };
        x86_regs_t r = {0};
        x86_call_func(&ctx, fn, &r, args, 2);
        uc_mem_read(ctx.uc, X86_DATA_ADDR + BUF_OUT, out_asm, len + 32);

        bpk_decode(out_c, pkt);
        uint32_t asm_out_cnt = 0;
        uc_mem_read(ctx.uc, X86_DATA_ADDR + G_OUT_CNT, &asm_out_cnt, 4);

        if (memcmp(out_asm, out_c, len + 32) != 0 ||
            (len > 0 && memcmp(out_c, raw, len) != 0) ||
            asm_out_cnt != bpk_output_count) {
            fprintf(stderr, "FAIL bpk_decode(tc=%d, len=%zu, asm_cnt=%u, c_cnt=%u)\n",
                    tc, len, asm_out_cnt, bpk_output_count);
            exit(1);
        }
        tested++;
    }

    x86_close(&ctx);
    printf("PASS bpk_decode: %llu cases (all 256 bytes, KwKwK, 9..12-bit, CLEAR) matched\n",
           (unsigned long long)tested);
}

static void test_bpk_decode_slice(void) {
    x86_ctx_t ctx;
    x86_init(&ctx);
    load_bpk_asm(&ctx);
    uint32_t fn = x86_sym("_bpk_decode_slice@16");

    enum { RAW_LEN = 12000, MAX_PKT = 36000 };
    static uint8_t raw[RAW_LEN], pkt[MAX_PKT], out_asm[RAW_LEN + 64], out_c[RAW_LEN + 64];
    uint32_t rng = 0x13572468u;
    for (int i = 0; i < RAW_LEN; i++) {
        rng = rng * 1664525u + 1013904223u;
        raw[i] = (i >= 100 && i < 250) ? 0x33 : (uint8_t)((rng >> 24) & 0xff);
    }
    size_t pkt_len = bpk_encode(pkt, raw, RAW_LEN, 4096); /* crosses 9->10->11->12-bit saturation */
    uc_mem_write(ctx.uc, X86_DATA_ADDR + BUF_IN, pkt, pkt_len);

    int skips[] = {0, 1, 7, 99, 100, 249, 500, 1500, 4500, 5999, 6000, 6500};
    int sizes[] = {0, 1, 4, 16, 100, 768, 2500};
    uint64_t tested = 0;

    for (size_t isk = 0; isk < sizeof(skips)/sizeof(skips[0]); isk++) {
        for (size_t isz = 0; isz < sizeof(sizes)/sizeof(sizes[0]); isz++) {
            int skip = skips[isk];
            int size = sizes[isz];
            memset(out_asm, 0xDD, sizeof(out_asm));
            memset(out_c, 0xDD, sizeof(out_c));
            uc_mem_write(ctx.uc, X86_DATA_ADDR + BUF_OUT, out_asm, sizeof(out_asm));

            uint32_t args[4] = {
                (uint32_t)size, (uint32_t)skip,
                X86_DATA_ADDR + BUF_OUT, X86_DATA_ADDR + BUF_IN
            };
            x86_regs_t r = {0};
            x86_call_func(&ctx, fn, &r, args, 4);
            uc_mem_read(ctx.uc, X86_DATA_ADDR + BUF_OUT, out_asm, sizeof(out_asm));

            bpk_decode_slice(size, skip, out_c, pkt);
            uint32_t asm_out_cnt = 0;
            int32_t asm_dec_cnt = 0;
            uc_mem_read(ctx.uc, X86_DATA_ADDR + G_OUT_CNT, &asm_out_cnt, 4);
            uc_mem_read(ctx.uc, X86_DATA_ADDR + G_DEC_CNT, &asm_dec_cnt, 4);
            if (memcmp(out_asm, out_c, sizeof(out_asm)) != 0 ||
                asm_out_cnt != bpk_output_count ||
                asm_dec_cnt != bpk_decoded_count) {
                fprintf(stderr, "FAIL bpk_decode_slice(size=%d, skip=%d, out=%u/%u, dec=%d/%d)\n",
                        size, skip, asm_out_cnt, bpk_output_count, asm_dec_cnt, bpk_decoded_count);
                exit(1);
            }
            tested++;
        }
    }
    x86_close(&ctx);
    printf("PASS bpk_decode_slice: %llu cases matched byte-for-byte\n", (unsigned long long)tested);
}

int main(void) {
    test_bpk_decode();
    test_bpk_decode_slice();
    return 0;
}
