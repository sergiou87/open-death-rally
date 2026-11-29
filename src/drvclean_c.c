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

void register_driver_cleanup(void (*callback)(void))
{
    size_t i;

    for (i = 0; i < 64; ++i) {
        if (driver_cleanup_callbacks[i] == NULL) {
            driver_cleanup_callbacks[i] = callback;
            break;
        }
        if (driver_cleanup_callbacks[i] == callback) {
            break;
        }
    }
    compact_driver_cleanups();
}

void unregister_driver_cleanup(void (*callback)(void))
{
    size_t i;

    for (i = 0; i < 64; ++i) {
        if (driver_cleanup_callbacks[i] == NULL) {
            break;
        }
        if (driver_cleanup_callbacks[i] == callback) {
            driver_cleanup_callbacks[i] = NULL;
            break;
        }
    }
    compact_driver_cleanups();
}

void run_driver_cleanups(void)
{
    int i;

    for (i = 63; i >= 0; --i) {
        if (driver_cleanup_callbacks[i] != NULL) {
            driver_cleanup_callbacks[i]();
            driver_cleanup_callbacks[i] = NULL;
        }
    }
}
