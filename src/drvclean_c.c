/*
 * Portable C implementation of driver cleanup callback table (src/drvclean.s).
 */
#include <stddef.h>

void (*driver_cleanup_callbacks[64])(void);

void compact_driver_cleanups(void)
{
    size_t read_idx;
    size_t write_idx = 0;

    for (read_idx = 0; read_idx < 64; ++read_idx) {
        if (driver_cleanup_callbacks[read_idx] != NULL) {
            driver_cleanup_callbacks[write_idx++] = driver_cleanup_callbacks[read_idx];
        }
    }
    while (write_idx < 64) {
        driver_cleanup_callbacks[write_idx++] = NULL;
    }
}
