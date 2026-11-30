#include "drally.h"
#include "drvpool.h"
#include "soundcfg.h"
#include <stdlib.h>
#include <string.h>

#define MAX_HEAP_BLOCKS 4096

static void *g_heap_blocks[MAX_HEAP_BLOCKS];
static unsigned g_heap_sizes[MAX_HEAP_BLOCKS];
static int g_runtime_initialized = 0;

long get_free_memory(void)
{
    return 64L * 1024L * 1024L;
}

void check_available_memory(void)
{
}

void *heap_allocate(unsigned size, unsigned char flags)
{
    void *ptr;
    int i;

    if (size == 0)
        size = 1;
    ptr = calloc(1, size);
    if (!ptr)
        return NULL;

    for (i = 0; i < MAX_HEAP_BLOCKS; ++i) {
        if (g_heap_blocks[i] == NULL) {
            g_heap_blocks[i] = ptr;
            g_heap_sizes[i] = size;
            break;
        }
    }
    (void)flags;
    return ptr;
}

void heap_free(void *ptr)
{
    int i;

    if (!ptr)
        return;
    for (i = 0; i < MAX_HEAP_BLOCKS; ++i) {
        if (g_heap_blocks[i] == ptr) {
            g_heap_blocks[i] = NULL;
            g_heap_sizes[i] = 0;
            break;
        }
    }
    free(ptr);
}

void heap_free_all(void)
{
    int i;

    for (i = 0; i < MAX_HEAP_BLOCKS; ++i) {
        if (g_heap_blocks[i] != NULL) {
            free(g_heap_blocks[i]);
            g_heap_blocks[i] = NULL;
            g_heap_sizes[i] = 0;
        }
    }
}

void *heap_resize(void *ptr, unsigned size)
{
    void *next;
    int i;

    if (!ptr)
        return heap_allocate(size, 0);
    if (size == 0)
        size = 1;

    /* Shrinking must stay in place so interior pointers (e.g. mixer_samples[]) stay valid. */
    for (i = 0; i < MAX_HEAP_BLOCKS; ++i) {
        if (g_heap_blocks[i] == ptr) {
            if (size <= g_heap_sizes[i])
                return ptr;
            break;
        }
    }

    next = realloc(ptr, size);
    if (!next)
        return NULL;

    for (i = 0; i < MAX_HEAP_BLOCKS; ++i) {
        if (g_heap_blocks[i] == ptr) {
            g_heap_blocks[i] = next;
            g_heap_sizes[i] = size;
            break;
        }
    }
    return next;
}

void initialize_runtime(void)
{
    if (g_runtime_initialized)
        return;
    memset(g_heap_blocks, 0, sizeof(g_heap_blocks));
    g_runtime_initialized = 1;
}

void shutdown_runtime(void)
{
    if (!g_runtime_initialized)
        return;
    run_driver_cleanups();
    heap_free_all();
    g_runtime_initialized = 0;
}

/* Driver memory pool (originally drvpool.c in DOS) */
static unsigned char *g_drv_pool_base = NULL;
static unsigned g_drv_pool_cursor = 0;
static unsigned g_drv_pool_size = 0;
unsigned char driver_windows_mode = 0;

void *initialize_driver_pool(unsigned size, unsigned char flags)
{
    unsigned base_size = size ? size : 65536u;
    /* Scale pool on 64-bit where pointer arrays and 8-byte alignment need more room. */
    if (sizeof(void *) > 4)
        base_size *= 2u;
    g_drv_pool_size = base_size;
    g_drv_pool_base = (unsigned char *)heap_allocate(g_drv_pool_size, flags);
    g_drv_pool_cursor = 0;
    return g_drv_pool_base;
}

void *allocate_driver_pool(unsigned size)
{
    void *ptr;
    unsigned aligned = (size + 7u) & ~7u;
    if (!g_drv_pool_base || g_drv_pool_cursor + aligned > g_drv_pool_size)
        return heap_allocate(size ? size : 1, 0);
    ptr = g_drv_pool_base + g_drv_pool_cursor;
    g_drv_pool_cursor += aligned;
    return ptr;
}

void finish_driver_pool(void)
{
    if (!g_drv_pool_base)
        return;
    if (g_drv_pool_cursor == 0) {
        heap_free(g_drv_pool_base);
        g_drv_pool_base = NULL;
        g_drv_pool_size = 0;
    } else {
        heap_resize(g_drv_pool_base, g_drv_pool_cursor);
    }
}
