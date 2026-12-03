#define DRALLY_PLATFORM_FS_IMPL
#include "platform.h"
#include "bpa.h"
#include "drally.h"
#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#undef fopen
#undef open

#ifdef _WIN32
#include <io.h>
#else
#include <dirent.h>
#include <unistd.h>
#endif

static char g_data_dir[1024] = ".";

void platform_set_data_dir(const char *path)
{
    size_t len;

    if (!path || !*path) {
        strcpy(g_data_dir, ".");
        return;
    }
    strncpy(g_data_dir, path, sizeof(g_data_dir) - 1);
    g_data_dir[sizeof(g_data_dir) - 1] = '\0';

    len = strlen(g_data_dir);
    while (len > 1 && (g_data_dir[len - 1] == '/' || g_data_dir[len - 1] == '\\')) {
        g_data_dir[--len] = '\0';
    }
}

const char *platform_get_data_dir(void)
{
    return g_data_dir;
}

static void normalize_separators(char *dst, size_t dst_size, const char *src)
{
    size_t i = 0;
    while (*src && i + 1 < dst_size) {
        char c = *src++;
        if (c == '\\')
            c = '/';
        dst[i++] = c;
    }
    dst[i] = '\0';
}

/* Strip leading DOS drive letters (e.g. "D:\") or leading "./" from game paths. */
static const char *strip_dos_prefix(const char *p)
{
    if (isalpha((unsigned char)p[0]) && p[1] == ':') {
        p += 2;
        while (*p == '/' || *p == '\\')
            ++p;
    }
    while (p[0] == '.' && (p[1] == '/' || p[1] == '\\')) {
        p += 2;
    }
    return p;
}

#ifndef _WIN32
static int find_entry_case_insensitive(const char *dir_path, const char *name,
                                       char *matched, size_t matched_size)
{
    DIR *dir = opendir(dir_path);
    struct dirent *ent;

    if (!dir)
        return 0;
    while ((ent = readdir(dir)) != NULL) {
        if (strcasecmp(ent->d_name, name) == 0) {
            strncpy(matched, ent->d_name, matched_size - 1);
            matched[matched_size - 1] = '\0';
            closedir(dir);
            return 1;
        }
    }
    closedir(dir);
    return 0;
}
#endif

int platform_resolve_data_path(const char *rel_path, char *out_buf, size_t out_size, int for_write)
{
    char norm[1024];
    char cur[1024];
    char *tok;
    char *saveptr = NULL;
    struct stat st;

    if (!rel_path || !*rel_path || !out_buf || out_size == 0)
        return 0;

    /* If already an absolute POSIX (or Switch sdmc:/ / Vita ux0:/) path and exists (or writing), use directly. */
    if (rel_path[0] == '/'
#ifdef __SWITCH__
        || strncmp(rel_path, "sdmc:/", 6) == 0
#endif
#ifdef __vita__
        || strncmp(rel_path, "ux0:/", 5) == 0
        || strncmp(rel_path, "uma0:/", 6) == 0
        || strncmp(rel_path, "imc0:/", 6) == 0
        || strncmp(rel_path, "app0:/", 6) == 0
#endif
#ifdef __PSP__
        || strncmp(rel_path, "ms0:/", 5) == 0
        || strncmp(rel_path, "ef0:/", 5) == 0
#endif
    ) {
        snprintf(out_buf, out_size, "%s", rel_path);
        return (stat(out_buf, &st) == 0) || for_write;
    }

    normalize_separators(norm, sizeof(norm), strip_dos_prefix(rel_path));
    if (!norm[0])
        return 0;

    /* Fast path: exact match inside data dir. */
    snprintf(out_buf, out_size, "%s/%s", g_data_dir, norm);
    if (stat(out_buf, &st) == 0)
        return 1;

#ifndef _WIN32
    /* Case-insensitive component walk inside g_data_dir (for Linux/Switch/Vita/macOS). */
    snprintf(cur, sizeof(cur), "%s", g_data_dir);
    tok = strtok_r(norm, "/", &saveptr);
    while (tok) {
        char matched[256];
        char next[1024];

        if (find_entry_case_insensitive(cur, tok, matched, sizeof(matched))) {
            snprintf(next, sizeof(next), "%s/%s", cur, matched);
        } else if (for_write) {
            char lower_tok[256];
            strncpy(lower_tok, tok, sizeof(lower_tok) - 1);
            lower_tok[sizeof(lower_tok) - 1] = '\0';
            strlwr(lower_tok);
            snprintf(next, sizeof(next), "%s/%s", cur, lower_tok);
        } else {
            snprintf(next, sizeof(next), "%s/%s", cur, tok);
        }
        snprintf(cur, sizeof(cur), "%s", next);
        tok = strtok_r(NULL, "/", &saveptr);
    }

    snprintf(out_buf, out_size, "%s", cur);
    if (stat(out_buf, &st) == 0 || for_write)
        return 1;
#else
    if (for_write) {
        char lower[1024];
        normalize_separators(lower, sizeof(lower), strip_dos_prefix(rel_path));
        strlwr(lower);
        snprintf(out_buf, out_size, "%s/%s", g_data_dir, lower);
        return 1;
    }
#endif

    /* Fallback: try CWD directly as well. */
    normalize_separators(norm, sizeof(norm), strip_dos_prefix(rel_path));
    if (stat(norm, &st) == 0) {
        snprintf(out_buf, out_size, "%s", norm);
        return 1;
    }
    return 0;
}

FILE *platform_fopen(const char *path, const char *mode)
{
    char resolved[1024];
    int for_write = (mode && (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+')));

    if (platform_resolve_data_path(path, resolved, sizeof(resolved), for_write)) {
        return fopen(resolved, mode);
    }
    return fopen(path, mode);
}

int platform_open(const char *path, int oflag, ...)
{
    char resolved[1024];
    int for_write = ((oflag & (O_WRONLY | O_RDWR | O_CREAT | O_TRUNC)) != 0);
    int mode = 0644;

    if (oflag & O_CREAT) {
        va_list ap;
        va_start(ap, oflag);
        mode = va_arg(ap, int);
        va_end(ap);
    }

    if (platform_resolve_data_path(path, resolved, sizeof(resolved), for_write)) {
        return open(resolved, oflag, mode);
    }
    return open(path, oflag, mode);
}

long platform_filelength(int fd)
{
    struct stat st;
    if (fstat(fd, &st) != 0)
        return -1L;
    return (long)st.st_size;
}

long get_file_length(const char *path)
{
    FILE *fp = platform_fopen(path, "rb");
    long len;

    if (!fp)
        return -1L;
    fseek(fp, 0, SEEK_END);
    len = ftell(fp);
    fclose(fp);
    return len;
}

long get_menu_file_length(const char *path)
{
    return get_file_length(path);
}

static unsigned int read_u32_le(const unsigned char *p)
{
    return (unsigned int)p[0]
         | ((unsigned int)p[1] << 8)
         | ((unsigned int)p[2] << 16)
         | ((unsigned int)p[3] << 24);
}

static void decrypt_bpa_name(char *name)
{
    int i;
    for (i = 0; i < 13 && name[i] != '\0'; ++i) {
        name[i] = (char)((unsigned char)name[i] - (117 - 3 * i));
    }
}

typedef struct BpaCachedEntry {
    char name[14];
    unsigned int offset;
    unsigned int size;
} BpaCachedEntry;

typedef struct BpaCachedArchive {
    char archive_name[64];
    FILE *fp;
    unsigned int count;
    unsigned int last_used;
    BpaCachedEntry entries[255];
} BpaCachedArchive;

#define BPA_CACHE_SLOTS 4
static BpaCachedArchive g_bpa_cache[BPA_CACHE_SLOTS];
static unsigned int g_bpa_use_clock = 0;

static BpaCachedArchive *bpa_cache_get(const char *archive_name)
{
    int i;
    int free_slot = -1;
    int lru_slot = 0;
    unsigned char header[4 + 255 * 17];
    FILE *fp;
    unsigned int count;
    unsigned int offset;
    BpaCachedArchive *slot;

    if (!archive_name || !*archive_name)
        return NULL;

    for (i = 0; i < BPA_CACHE_SLOTS; ++i) {
        if (g_bpa_cache[i].fp && stricmp(g_bpa_cache[i].archive_name, archive_name) == 0) {
            g_bpa_cache[i].last_used = ++g_bpa_use_clock;
            return &g_bpa_cache[i];
        }
        if (!g_bpa_cache[i].fp && free_slot < 0)
            free_slot = i;
        if (g_bpa_cache[i].last_used < g_bpa_cache[lru_slot].last_used)
            lru_slot = i;
    }

    fp = platform_fopen(archive_name, "rb");
    if (!fp)
        return NULL;
#ifdef DRALLY_VITA_DIAGNOSTICS
    fprintf(stderr, "[bpa] open %s\n", archive_name);
    fflush(stderr);
#endif

    if (fread(header, 1, 4, fp) != 4) {
        fclose(fp);
        return NULL;
    }
    count = read_u32_le(header);
    if (count > 255)
        count = 255;

    if (count > 0 && fread(header + 4, 17, count, fp) != count) {
        fclose(fp);
        return NULL;
    }

    slot = &g_bpa_cache[free_slot >= 0 ? free_slot : lru_slot];
    if (slot->fp) {
        fclose(slot->fp);
        slot->fp = NULL;
    }

    strncpy(slot->archive_name, archive_name, sizeof(slot->archive_name) - 1);
    slot->archive_name[sizeof(slot->archive_name) - 1] = '\0';
    slot->fp = fp;
    slot->count = count;
    slot->last_used = ++g_bpa_use_clock;

    offset = 4 + 255 * 17;
    for (i = 0; i < (int)count; ++i) {
        const unsigned char *raw = header + 4 + i * 17;
        unsigned int size = read_u32_le(raw + 13);
        memcpy(slot->entries[i].name, raw, 13);
        slot->entries[i].name[13] = '\0';
        decrypt_bpa_name(slot->entries[i].name);
        slot->entries[i].offset = offset;
        slot->entries[i].size = size;
        offset += size;
    }

    return slot;
}

void bpa_read(const char *archive_name, void *dest, const char *entry_name)
{
    BpaCachedArchive *arc;
    unsigned int i;

    arc = bpa_cache_get(archive_name);
    if (!arc) {
        fprintf(stderr, "bpa_read: cannot open archive '%s' (for '%s')\n",
                archive_name ? archive_name : "(null)",
                entry_name ? entry_name : "(null)");
        return;
    }

    for (i = 0; i < arc->count; ++i) {
        if (stricmp(arc->entries[i].name, entry_name) == 0) {
            if (dest && arc->entries[i].size > 0) {
                fseek(arc->fp, (long)arc->entries[i].offset, SEEK_SET);
                (void)fread(dest, 1, arc->entries[i].size, arc->fp);
            }
            return;
        }
    }

    fprintf(stderr, "bpa_read: entry '%s' not found in '%s'\n", entry_name, archive_name);
}
