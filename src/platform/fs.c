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

static int is_absolute_path(const char *p)
{
    if (!p || !*p)
        return 0;
    if (p[0] == '/' || p[0] == '\\')
        return 1;
    if (isalpha((unsigned char)p[0]) && p[1] == ':')
        return 1;
    return 0;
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

    /* If already an absolute POSIX path and exists (or writing), use directly. */
    if (rel_path[0] == '/') {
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
        } else {
            snprintf(next, sizeof(next), "%s/%s", cur, tok);
        }
        snprintf(cur, sizeof(cur), "%s", next);
        tok = strtok_r(NULL, "/", &saveptr);
    }

    snprintf(out_buf, out_size, "%s", cur);
    if (stat(out_buf, &st) == 0)
        return 1;
#endif

    if (for_write) {
        /* Default to lowercase filename in data dir when creating new files (e.g. dr.cfg, saves). */
        char lower[1024];
        normalize_separators(lower, sizeof(lower), strip_dos_prefix(rel_path));
        strlwr(lower);
        snprintf(out_buf, out_size, "%s/%s", g_data_dir, lower);
        return 1;
    }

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
    mode_t mode = 0644;

    if (oflag & O_CREAT) {
        va_list ap;
        va_start(ap, oflag);
        mode = (mode_t)va_arg(ap, int);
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

int get_file_length(const char *path)
{
    FILE *fp = platform_fopen(path, "rb");
    long len;

    if (!fp)
        return -1;
    fseek(fp, 0, SEEK_END);
    len = ftell(fp);
    fclose(fp);
    return (int)len;
}

int get_menu_file_length(const char *path)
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

void bpa_read(const char *archive_name, void *dest, const char *entry_name)
{
    FILE *fp;
    unsigned char count_buf[4];
    unsigned int count;
    unsigned int i;
    unsigned int offset;

    fp = platform_fopen(archive_name, "rb");
    if (!fp) {
        fprintf(stderr, "bpa_read: cannot open archive '%s' (for '%s')\n",
                archive_name ? archive_name : "(null)",
                entry_name ? entry_name : "(null)");
        return;
    }

    if (fread(count_buf, 1, 4, fp) != 4) {
        fclose(fp);
        return;
    }
    count = read_u32_le(count_buf);
    if (count > 255)
        count = 255;

    offset = 4 + 255 * 17;
    for (i = 0; i < count; ++i) {
        unsigned char raw[17];
        char name[14];
        unsigned int size;

        if (fread(raw, 1, 17, fp) != 17)
            break;
        memcpy(name, raw, 13);
        name[13] = '\0';
        decrypt_bpa_name(name);
        size = read_u32_le(raw + 13);

        if (stricmp(name, entry_name) == 0) {
            fseek(fp, (long)offset, SEEK_SET);
            if (dest && size > 0) {
                (void)fread(dest, 1, size, fp);
            }
            fclose(fp);
            return;
        }
        offset += size;
    }

    fprintf(stderr, "bpa_read: entry '%s' not found in '%s'\n", entry_name, archive_name);
    fclose(fp);
}

int bpa_entry_size(const char *archive_name, const char *entry_name)
{
    FILE *fp;
    unsigned char count_buf[4];
    unsigned int count;
    unsigned int i;

    fp = platform_fopen(archive_name, "rb");
    if (!fp)
        return -1;

    if (fread(count_buf, 1, 4, fp) != 4) {
        fclose(fp);
        return -1;
    }
    count = read_u32_le(count_buf);
    if (count > 255)
        count = 255;

    for (i = 0; i < count; ++i) {
        unsigned char raw[17];
        char name[14];
        unsigned int size;

        if (fread(raw, 1, 17, fp) != 17)
            break;
        memcpy(name, raw, 13);
        name[13] = '\0';
        decrypt_bpa_name(name);
        size = read_u32_le(raw + 13);

        if (stricmp(name, entry_name) == 0) {
            fclose(fp);
            return (int)size;
        }
    }

    fclose(fp);
    return -1;
}
