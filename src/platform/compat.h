#ifndef DRALLY_PLATFORM_COMPAT_H
#define DRALLY_PLATFORM_COMPAT_H

#include <ctype.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#else
#include <strings.h>
#include <unistd.h>
#endif

#ifndef __stdcall
#define __stdcall
#endif

#ifndef __interrupt
#define __interrupt
#endif

#ifndef _settextposition
#define _settextposition(r, c) ((void)0)
#endif

void driver_fatal_error(int code, ...);
void register_driver_cleanup(void (*fn)(void));
void unregister_driver_cleanup(void (*fn)(void));
void run_driver_cleanups(void);
long query_free_memory(void);
void set_video_mode_640x480(void);
void platform_video_present(void);

#ifndef O_BINARY
#define O_BINARY 0
#endif

#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif

#ifndef max
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif

#ifndef _WIN32
static inline int stricmp(const char *a, const char *b)
{
    return strcasecmp(a, b);
}

static inline int strnicmp(const char *a, const char *b, size_t n)
{
    return strncasecmp(a, b, n);
}

#if !defined(__NEWLIB__) || (defined(__MISC_VISIBLE) && !__MISC_VISIBLE)
static inline char *strupr(char *s)
{
    char *p = s;
    while (*p) {
        *p = (char)toupper((unsigned char)*p);
        ++p;
    }
    return s;
}

static inline char *strlwr(char *s)
{
    char *p = s;
    while (*p) {
        *p = (char)tolower((unsigned char)*p);
        ++p;
    }
    return s;
}

static inline char *itoa(int value, char *str, int base)
{
    if (base == 10) {
        sprintf(str, "%d", value);
    } else if (base == 16) {
        sprintf(str, "%x", (unsigned)value);
    } else if (base == 8) {
        sprintf(str, "%o", (unsigned)value);
    } else {
        sprintf(str, "%d", value);
    }
    return str;
}
#endif
#endif

/* Watcom-compatible 15-bit RNG (RAND_MAX == 32767).
 * Game physics (skidmark.c, racecore.c) and S3M vibrato (s3mplay.c) assume 0..32767. */
void platform_srand(unsigned int seed);
int platform_rand(void);
#define srand(s) platform_srand((unsigned int)(s))
#define rand() platform_rand()

/* Emulated VGA DAC & Gameport I/O ports (implemented in platform layer). */
int platform_inp(unsigned port);
void platform_outp(unsigned port, int value);
#define inp(port) platform_inp((unsigned)(port))
#define outp(port, val) platform_outp((unsigned)(port), (int)(val))

/* Portable timing & console shims. */
void platform_delay_ms(unsigned ms);
#define delay(ms) platform_delay_ms((unsigned)(ms))

unsigned platform_bios_ticks(void);
int platform_kbhit(void);
int platform_getch(void);
#define kbhit() platform_kbhit()
#define getch() platform_getch()
#define putch(c) putchar(c)

/* Portable file I/O wrappers that resolve relative to --data directory. */
FILE *platform_fopen(const char *path, const char *mode);
int platform_open(const char *path, int oflag, ...);
long platform_filelength(int fd);
#define filelength(fd) platform_filelength(fd)

#ifndef DRALLY_PLATFORM_FS_IMPL
#define fopen(path, mode) platform_fopen((path), (mode))
#define open platform_open
#endif

#endif /* DRALLY_PLATFORM_COMPAT_H */
