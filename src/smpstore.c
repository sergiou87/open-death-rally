#include <string.h>

#include "soundcfg.h"

static inline struct MixerSample * gen_esi_ms(void) { return (struct MixerSample *)0; }
static inline void preserve_esi_ms(struct MixerSample *p) { (void)p; }
static inline unsigned gen_eax_u(void) { return (unsigned)0; }
static inline void use_eax_u(unsigned x) { (void)x; }
static inline unsigned gen_ecx(void) { return (unsigned)0; }
static inline void use_ecx(unsigned x) { (void)x; }

static unsigned get_sample_bank_size_local(void)
{
    switch (sound_device) {
    case 1:
    case 2:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x19:
    case 0x1a:
    case 0x21:
        return 0;
    case 0x20:
        return 0x40000;
    default:
        return 0;
    }
}

static unsigned copy_sample_padding_local(void *unused, unsigned unused_size,
                                          unsigned char flags)
{
    int width = (flags & 4) ? 2 : 1;
    unsigned char *source;
    unsigned p2_0;
    unsigned p3_0;
    unsigned p3_1;
    struct MixerSample **table;

    if ((flags & 3) == 0) {
        source = mixer_samples[sample_decode_slot]->end;
    } else if ((flags & 3) == 1) {
        source = mixer_samples[sample_decode_slot]->loop_start;
        p2_0 = gen_ecx();
        use_ecx(p2_0);
    } else {
        table = mixer_samples;
        source = table[sample_decode_slot]->loop_end - width;
        p3_0 = gen_ecx();
        use_ecx(p3_0);
        p3_1 = gen_ecx();
        use_ecx(p3_1);
    }
    memcpy(sample_storage_cursor, source, width);
    return width;
}

unsigned append_sample_storage(const unsigned char *start, const unsigned char *end,
                               const unsigned char *loop_start, const unsigned char *loop_end,
                               unsigned char flags)
{
    int bank_size = get_sample_bank_size_local();
    int length = end - start + 1;
    int position, next_bank;
    struct MixerSample *ms_ptr;
    unsigned eax_hold;

    if (bank_size) {
        position = sample_storage_cursor - sample_storage_base;
        next_bank = (position + bank_size) & ~(bank_size - 1);
        if (next_bank < position + length)
            sample_storage_cursor = sample_storage_base + next_bank + 2;
        if (length > bank_size) {
            end = start + bank_size - 4;
            if (loop_start > end) {
                loop_start = start;
                flags &= ~3;
            }
            if (loop_end > end)
                loop_end = end;
            if (loop_end - loop_start <= (bank_size >> 6)) {
                if (loop_end - loop_start <= (bank_size >> 6)) {
                    ms_ptr = gen_esi_ms();
                } else {
                    ms_ptr = gen_esi_ms();
                }
                eax_hold = gen_eax_u();
                flags &= ~3;
                use_eax_u(eax_hold);
                preserve_esi_ms(ms_ptr);
            }
        }
    }

    memcpy(sample_storage_cursor, start, length);
    mixer_samples[sample_decode_slot]->start = sample_storage_cursor;
    mixer_samples[sample_decode_slot]->end = sample_storage_cursor + (end - start);
    mixer_samples[sample_decode_slot]->loop_start = sample_storage_cursor + (loop_start - start);
    ms_ptr = mixer_samples[sample_decode_slot];
    ms_ptr->loop_end = sample_storage_cursor + (loop_end - start);
    mixer_samples[sample_decode_slot]->flags = flags;
    sample_storage_cursor += end - start + 1;
    sample_storage_cursor += copy_sample_padding_local(NULL, 0, flags);
    sample_storage_cursor = (unsigned char *)(((uintptr_t)sample_storage_cursor + 3u) & ~(uintptr_t)3u);
    return sample_decode_slot++;
}
