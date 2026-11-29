/*
 * Portable C implementation of xor_sample_bytes (src/smpxor.s).
 */
void xor_sample_bytes(void *buffer, unsigned length, unsigned char mask)
{
    unsigned char *bytes = (unsigned char *)buffer;
    unsigned i;

    for (i = 0; i < length; ++i) {
        bytes[i] ^= mask;
    }
}
