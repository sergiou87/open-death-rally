#include "drally.h"
#include "soundcfg.h"
#include <stdlib.h>
#include <string.h>

#define MAX_HEAP_BLOCKS 4096

static void *g_heap_blocks[MAX_HEAP_BLOCKS];
static int g_runtime_initialized = 0;

unsigned query_free_memory(void)
{
    return 64u * 1024u * 1024u;
}

unsigned get_free_memory(void)
{
    return 64u * 1024u * 1024u;
}

void check_available_memory(void)
{
}

void *heap_allocate(unsigned size, int flags)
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

    next = realloc(ptr, size);
    if (!next)
        return NULL;

    for (i = 0; i < MAX_HEAP_BLOCKS; ++i) {
        if (g_heap_blocks[i] == ptr) {
            g_heap_blocks[i] = next;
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
