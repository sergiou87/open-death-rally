#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include "drally.h"
#include <i86.h>
#include <string.h>
#include "dpmi.h"

void *allocate_memory(unsigned size)
{
    void *memory = heap_allocate(size, 0);

    if (memory == NULL) {
        shutdown_runtime();
        restore_text_mode();
        printf("DEATH RALLY Error: Cannot allocate memory!\n");
        printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
        if (multiplayer_enabled) {
            shutdown_multiplayer();
        }
        exit(0x70);
    }
    return memory;
}

void free_memory(void *memory)
{
    heap_free(memory);
}

long query_free_memory(void)
{
    struct DpmiMemoryInfo memory;
    union REGS regs;
    struct SREGS segments;

    regs.x.eax = DPMI_GET_FREE_MEMORY_INFO;
    memset(&segments, 0, sizeof(segments));
    segments.es = FP_SEG(&memory);
    regs.x.edi = FP_OFF(&memory);
    int386x(INT_DPMI, &regs, &regs, &segments);
    return memory.largest_free_block;
}

void log_memory_stats(void)
{
    char line[80];
    char num[80];
    FILE *fp;

    strcpy(line, "-----------------------------------------------------");
    fp = fopen("dr.log", "a");
    fwrite(line, 1, strlen(line), fp);
    fputc('\n', fp);
    fclose(fp);
    itoa(query_free_memory(), num, 10);
    strcpy(line, "Memory available enginess\x84: ");
    strcat(line, num);
    fp = fopen("dr.log", "a");
    fwrite(line, 1, strlen(line), fp);
    fputc('\n', fp);
    fclose(fp);
}

void log_debug_printf(const char *fmt, ...)
{
    va_list args;
    char buf[128];
    FILE *fp;

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);
    fp = fopen("dr.log", "a");
    fwrite(buf, 1, strlen(buf), fp);
    fclose(fp);
}
