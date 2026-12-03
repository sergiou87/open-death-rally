#include "platform.h"
#include "vga.h"
#include <SDL.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#undef fopen
#undef open

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <direct.h>
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFDIR) != 0)
#endif
#ifndef S_ISREG
#define S_ISREG(m) (((m) & _S_IFREG) != 0)
#endif
#else
#include <dirent.h>
#include <limits.h>
#include <unistd.h>
#endif

#if defined(__SWITCH__)
#define FIXED_CONSOLE_DATA_DIR "sdmc:/drally"
#elif defined(__vita__)
#define FIXED_CONSOLE_DATA_DIR "ux0:/data/drally"
#elif defined(__PSP__)
#define FIXED_CONSOLE_DATA_DIR "ms0:/drally"
#endif

/* Minimum set of original Death Rally archives required by this port.
 * Checking presence + non-empty size (no SHA-256 or exact byte size) allows
 * both US and European releases to load cleanly. */
static const char *const k_required_files[] = {
    "ENGINE.BPA",
    "IBFILES.BPA",
    "MENU.BPA",
    "MUSICS.BPA",
    "TR0.BPA",
    "TR1.BPA",
    "TR2.BPA",
    "TR3.BPA",
    "TR4.BPA",
    "TR5.BPA",
    "TR6.BPA",
    "TR7.BPA",
    "TR8.BPA",
    "TR9.BPA"
};
#define REQUIRED_FILE_COUNT ((int)(sizeof(k_required_files) / sizeof(k_required_files[0])))

#ifndef FIXED_CONSOLE_DATA_DIR
static const char *const k_cfg_header = "Open Death Rally paths 1";
#endif

/* -------------------------------------------------------------------------
 * Minimal 8x8 ASCII bitmap font (codes 32..126, 8 bytes/glyph, MSB left)
 * ------------------------------------------------------------------------- */
static const unsigned char k_font8x8[95][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x18,0x3c,0x3c,0x18,0x18,0x00,0x18,0x00}, /* '!' */
    {0x6c,0x6c,0x24,0x00,0x00,0x00,0x00,0x00}, /* '"' */
    {0x6c,0x6c,0xfe,0x6c,0xfe,0x6c,0x6c,0x00}, /* '#' */
    {0x18,0x7e,0xc0,0x7c,0x06,0xfc,0x18,0x00}, /* '$' */
    {0x00,0xc6,0xcc,0x18,0x30,0x66,0xc6,0x00}, /* '%' */
    {0x38,0x6c,0x38,0x76,0xdc,0xcc,0x76,0x00}, /* '&' */
    {0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00}, /* '\'' */
    {0x0c,0x18,0x30,0x30,0x30,0x18,0x0c,0x00}, /* '(' */
    {0x30,0x18,0x0c,0x0c,0x0c,0x18,0x30,0x00}, /* ')' */
    {0x00,0x66,0x3c,0xff,0x3c,0x66,0x00,0x00}, /* '*' */
    {0x00,0x18,0x18,0x7e,0x18,0x18,0x00,0x00}, /* '+' */
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30}, /* ',' */
    {0x00,0x00,0x00,0x7e,0x00,0x00,0x00,0x00}, /* '-' */
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, /* '.' */
    {0x06,0x0c,0x18,0x30,0x60,0xc0,0x80,0x00}, /* '/' */
    {0x7c,0xc6,0xce,0xde,0xf6,0xe6,0x7c,0x00}, /* '0' */
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7e,0x00}, /* '1' */
    {0x7c,0xc6,0x06,0x1c,0x30,0x66,0xfe,0x00}, /* '2' */
    {0x7c,0xc6,0x06,0x3c,0x06,0xc6,0x7c,0x00}, /* '3' */
    {0x1c,0x3c,0x6c,0xcc,0xfe,0x0c,0x1e,0x00}, /* '4' */
    {0xfe,0xc0,0xfc,0x06,0x06,0xc6,0x7c,0x00}, /* '5' */
    {0x38,0x60,0xc0,0xfc,0xc6,0xc6,0x7c,0x00}, /* '6' */
    {0xfe,0xc6,0x0c,0x18,0x30,0x30,0x30,0x00}, /* '7' */
    {0x7c,0xc6,0xc6,0x7c,0xc6,0xc6,0x7c,0x00}, /* '8' */
    {0x7c,0xc6,0xc6,0x7e,0x06,0x0c,0x78,0x00}, /* '9' */
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x00}, /* ':' */
    {0x00,0x18,0x18,0x00,0x00,0x18,0x18,0x30}, /* ';' */
    {0x0c,0x18,0x30,0x60,0x30,0x18,0x0c,0x00}, /* '<' */
    {0x00,0x00,0x7e,0x00,0x00,0x7e,0x00,0x00}, /* '=' */
    {0x60,0x30,0x18,0x0c,0x18,0x30,0x60,0x00}, /* '>' */
    {0x7c,0xc6,0x0c,0x18,0x18,0x00,0x18,0x00}, /* '?' */
    {0x7c,0xc6,0xde,0xde,0xde,0xc0,0x78,0x00}, /* '@' */
    {0x38,0x6c,0xc6,0xfe,0xc6,0xc6,0xc6,0x00}, /* 'A' */
    {0xfc,0x66,0x66,0x7c,0x66,0x66,0xfc,0x00}, /* 'B' */
    {0x3c,0x66,0xc0,0xc0,0xc0,0x66,0x3c,0x00}, /* 'C' */
    {0xf8,0x6c,0x66,0x66,0x66,0x6c,0xf8,0x00}, /* 'D' */
    {0xfe,0x62,0x68,0x78,0x68,0x62,0xfe,0x00}, /* 'E' */
    {0xfe,0x62,0x68,0x78,0x68,0x60,0xf0,0x00}, /* 'F' */
    {0x3c,0x66,0xc0,0xc0,0xce,0x66,0x3a,0x00}, /* 'G' */
    {0xc6,0xc6,0xc6,0xfe,0xc6,0xc6,0xc6,0x00}, /* 'H' */
    {0x3c,0x18,0x18,0x18,0x18,0x18,0x3c,0x00}, /* 'I' */
    {0x1e,0x0c,0x0c,0x0c,0xcc,0xcc,0x78,0x00}, /* 'J' */
    {0xe6,0x66,0x6c,0x78,0x6c,0x66,0xe6,0x00}, /* 'K' */
    {0xf0,0x60,0x60,0x60,0x62,0x66,0xfe,0x00}, /* 'L' */
    {0xc6,0xee,0xfe,0xfe,0xd6,0xc6,0xc6,0x00}, /* 'M' */
    {0xc6,0xe6,0xf6,0xde,0xce,0xc6,0xc6,0x00}, /* 'N' */
    {0x38,0x6c,0xc6,0xc6,0xc6,0x6c,0x38,0x00}, /* 'O' */
    {0xfc,0x66,0x66,0x7c,0x60,0x60,0xf0,0x00}, /* 'P' */
    {0x7c,0xc6,0xc6,0xc6,0xd6,0xde,0x7c,0x06}, /* 'Q' */
    {0xfc,0x66,0x66,0x7c,0x6c,0x66,0xe6,0x00}, /* 'R' */
    {0x7c,0xc6,0x60,0x38,0x0c,0xc6,0x7c,0x00}, /* 'S' */
    {0x7e,0x5a,0x18,0x18,0x18,0x18,0x3c,0x00}, /* 'T' */
    {0xc6,0xc6,0xc6,0xc6,0xc6,0xc6,0x7c,0x00}, /* 'U' */
    {0xc6,0xc6,0xc6,0xc6,0xc6,0x6c,0x38,0x00}, /* 'V' */
    {0xc6,0xc6,0xc6,0xd6,0xfe,0xee,0xc6,0x00}, /* 'W' */
    {0xc6,0xc6,0x6c,0x38,0x6c,0xc6,0xc6,0x00}, /* 'X' */
    {0x66,0x66,0x66,0x3c,0x18,0x18,0x3c,0x00}, /* 'Y' */
    {0xfe,0xc6,0x8c,0x18,0x32,0x66,0xfe,0x00}, /* 'Z' */
    {0x3c,0x30,0x30,0x30,0x30,0x30,0x3c,0x00}, /* '[' */
    {0xc0,0x60,0x30,0x18,0x0c,0x06,0x02,0x00}, /* '\\' */
    {0x3c,0x0c,0x0c,0x0c,0x0c,0x0c,0x3c,0x00}, /* ']' */
    {0x10,0x38,0x6c,0xc6,0x00,0x00,0x00,0x00}, /* '^' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0xff}, /* '_' */
    {0x30,0x18,0x0c,0x00,0x00,0x00,0x00,0x00}, /* '`' */
    {0x00,0x00,0x78,0x0c,0x7c,0xcc,0x76,0x00}, /* 'a' */
    {0xe0,0x60,0x7c,0x66,0x66,0x66,0xdc,0x00}, /* 'b' */
    {0x00,0x00,0x7c,0xc6,0xc0,0xc6,0x7c,0x00}, /* 'c' */
    {0x1c,0x0c,0x7c,0xcc,0xcc,0xcc,0x76,0x00}, /* 'd' */
    {0x00,0x00,0x7c,0xc6,0xfe,0xc0,0x7c,0x00}, /* 'e' */
    {0x38,0x6c,0x60,0xf8,0x60,0x60,0xf0,0x00}, /* 'f' */
    {0x00,0x00,0x76,0xcc,0xcc,0x7c,0x0c,0xf8}, /* 'g' */
    {0xe0,0x60,0x6c,0x76,0x66,0x66,0xe6,0x00}, /* 'h' */
    {0x18,0x00,0x38,0x18,0x18,0x18,0x3c,0x00}, /* 'i' */
    {0x06,0x00,0x0e,0x06,0x06,0x66,0x66,0x3c}, /* 'j' */
    {0xe0,0x60,0x66,0x6c,0x78,0x6c,0xe6,0x00}, /* 'k' */
    {0x38,0x18,0x18,0x18,0x18,0x18,0x3c,0x00}, /* 'l' */
    {0x00,0x00,0xcc,0xfe,0xfe,0xd6,0xc6,0x00}, /* 'm' */
    {0x00,0x00,0xf8,0xcc,0xcc,0xcc,0xcc,0x00}, /* 'n' */
    {0x00,0x00,0x7c,0xc6,0xc6,0xc6,0x7c,0x00}, /* 'o' */
    {0x00,0x00,0xdc,0x66,0x66,0x7c,0x60,0xf0}, /* 'p' */
    {0x00,0x00,0x76,0xcc,0xcc,0x7c,0x0c,0x1e}, /* 'q' */
    {0x00,0x00,0xdc,0x76,0x60,0x60,0xf0,0x00}, /* 'r' */
    {0x00,0x00,0x7c,0xc0,0x7c,0x06,0xfc,0x00}, /* 's' */
    {0x30,0x30,0xfc,0x30,0x30,0x36,0x1c,0x00}, /* 't' */
    {0x00,0x00,0xcc,0xcc,0xcc,0xcc,0x76,0x00}, /* 'u' */
    {0x00,0x00,0xc6,0xc6,0xc6,0x6c,0x38,0x00}, /* 'v' */
    {0x00,0x00,0xc6,0xd6,0xfe,0xfe,0x6c,0x00}, /* 'w' */
    {0x00,0x00,0xc6,0x6c,0x38,0x6c,0xc6,0x00}, /* 'x' */
    {0x00,0x00,0xc6,0xc6,0xc6,0x7e,0x06,0xfc}, /* 'y' */
    {0x00,0x00,0xfe,0x8c,0x18,0x32,0xfe,0x00}, /* 'z' */
    {0x0e,0x18,0x18,0x70,0x18,0x18,0x0e,0x00}, /* '{' */
    {0x18,0x18,0x18,0x00,0x18,0x18,0x18,0x00}, /* '|' */
    {0x70,0x18,0x18,0x0e,0x18,0x18,0x70,0x00}, /* '}' */
    {0x76,0xdc,0x00,0x00,0x00,0x00,0x00,0x00}  /* '~' */
};

/* -------------------------------------------------------------------------
 * Path helpers & validation
 * ------------------------------------------------------------------------- */
#ifndef FIXED_CONSOLE_DATA_DIR
static void strip_trailing_slashes(char *p)
{
    size_t len = strlen(p);
    while (len > 1 && (p[len - 1] == '/' || p[len - 1] == '\\')) {
#ifdef _WIN32
        if (len == 3 && p[1] == ':')
            break;
#endif
        p[--len] = '\0';
    }
}
#endif

static int is_directory(const char *path)
{
    struct stat st;
    if (!path || !*path)
        return 0;
    if (stat(path, &st) != 0)
        return 0;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}

#ifndef FIXED_CONSOLE_DATA_DIR
static int make_absolute_path(const char *in, char *out, size_t out_size)
{
    if (!in || !*in || !out || out_size == 0)
        return 0;
#ifdef _WIN32
    if (!_fullpath(out, in, out_size))
        return 0;
#else
    if (realpath(in, out) == NULL) {
        if (in[0] == '/') {
            snprintf(out, out_size, "%s", in);
        } else {
            char cwd[1024];
            if (!getcwd(cwd, sizeof(cwd)))
                return 0;
            snprintf(out, out_size, "%s/%s", cwd, in);
        }
    }
#endif
    strip_trailing_slashes(out);
    return 1;
}
#endif

static int file_exists_nonempty_ci(const char *dir, const char *filename)
{
    char full[1280];
    struct stat st;

    snprintf(full, sizeof(full), "%s/%s", dir, filename);
    if (stat(full, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0)
        return 1;

#ifndef _WIN32
    {
        DIR *d = opendir(dir);
        struct dirent *ent;
        if (!d)
            return 0;
        while ((ent = readdir(d)) != NULL) {
            if (strcasecmp(ent->d_name, filename) == 0) {
                snprintf(full, sizeof(full), "%s/%s", dir, ent->d_name);
                if (stat(full, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
                    closedir(d);
                    return 1;
                }
            }
        }
        closedir(d);
    }
#endif
    return 0;
}

int platform_validate_data_dir(const char *dir, char *err_buf, size_t err_size)
{
    int i;
    int missing = 0;
    char missing_list[256];

    if (err_buf && err_size > 0)
        err_buf[0] = '\0';

    if (!dir || !*dir) {
        if (err_buf && err_size > 0)
            snprintf(err_buf, err_size, "No folder selected.");
        return 0;
    }

    if (!is_directory(dir)) {
        if (err_buf && err_size > 0)
            snprintf(err_buf, err_size, "Folder does not exist.");
        return 0;
    }

    missing_list[0] = '\0';
    for (i = 0; i < REQUIRED_FILE_COUNT; ++i) {
        if (!file_exists_nonempty_ci(dir, k_required_files[i])) {
            if (missing < 3) {
                if (missing > 0)
                    strncat(missing_list, ", ", sizeof(missing_list) - strlen(missing_list) - 1);
                strncat(missing_list, k_required_files[i],
                        sizeof(missing_list) - strlen(missing_list) - 1);
            }
            ++missing;
        }
    }

    if (missing > 0) {
        if (err_buf && err_size > 0) {
            if (missing > 3) {
                snprintf(err_buf, err_size, "Missing %d files (e.g. %s)",
                         missing, missing_list);
            } else {
                snprintf(err_buf, err_size, "Missing: %s", missing_list);
            }
        }
        return 0;
    }

    return 1;
}

/* -------------------------------------------------------------------------
 * Persistent config file (SDL_GetPrefPath) - desktop only
 * ------------------------------------------------------------------------- */
#ifdef FIXED_CONSOLE_DATA_DIR
int platform_load_data_dir(char *out_buf, size_t out_size)
{
    if (out_buf && out_size > 0)
        out_buf[0] = '\0';
    return 0;
}

int platform_save_data_dir(const char *dir)
{
    (void)dir;
    return 0;
}
#else
static int get_config_file_path(char *out, size_t out_size)
{
    char *pref = SDL_GetPrefPath("OpenDeathRally", "OpenDeathRally");
    if (pref) {
        snprintf(out, out_size, "%sdata_path.cfg", pref);
        SDL_free(pref);
        return 1;
    }
    return 0;
}

int platform_load_data_dir(char *out_buf, size_t out_size)
{
    char cfg_path[1280];
    FILE *fp;
    char line[1400];
    size_t len;

    if (!out_buf || out_size == 0)
        return 0;
    out_buf[0] = '\0';

    if (!get_config_file_path(cfg_path, sizeof(cfg_path)))
        return 0;

    fp = fopen(cfg_path, "rb");
    if (!fp)
        return 0;

    if (!fgets(line, (int)sizeof(line), fp)) {
        fclose(fp);
        return 0;
    }
    len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        line[--len] = '\0';
    if (strcmp(line, k_cfg_header) != 0) {
        fclose(fp);
        return 0;
    }

    while (fgets(line, (int)sizeof(line), fp)) {
        char *p = line;
        char *dst;
        size_t cap;

        len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';

        if (strncmp(p, "data ", 5) != 0)
            continue;
        p += 5;
        while (*p == ' ' || *p == '\t')
            ++p;
        if (*p != '"')
            continue;
        ++p;

        dst = out_buf;
        cap = out_size - 1;
        while (*p && *p != '"' && cap > 0) {
            if (*p == '\\' && p[1] != '\0')
                ++p;
            *dst++ = *p++;
            --cap;
        }
        *dst = '\0';
        if (*p == '"' && out_buf[0] != '\0') {
            strip_trailing_slashes(out_buf);
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    out_buf[0] = '\0';
    return 0;
}

int platform_save_data_dir(const char *dir)
{
    char cfg_path[1280];
    char tmp_path[1320];
    char abs_dir[1024];
    FILE *fp;
    const char *p;

    if (!dir || !*dir)
        return 0;
    if (!make_absolute_path(dir, abs_dir, sizeof(abs_dir)))
        return 0;
    if (!get_config_file_path(cfg_path, sizeof(cfg_path)))
        return 0;

    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", cfg_path);
    fp = fopen(tmp_path, "wb");
    if (!fp)
        return 0;

    fprintf(fp, "%s\n", k_cfg_header);
    fputs("data \"", fp);
    for (p = abs_dir; *p; ++p) {
        if (*p == '"' || *p == '\\')
            fputc('\\', fp);
        fputc(*p, fp);
    }
    fputs("\"\n", fp);

    if (ferror(fp) || fclose(fp) != 0) {
        remove(tmp_path);
        return 0;
    }

#ifdef _WIN32
    if (!MoveFileExA(tmp_path, cfg_path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        remove(tmp_path);
        return 0;
    }
#else
    if (rename(tmp_path, cfg_path) != 0) {
        remove(tmp_path);
        return 0;
    }
#endif
    return 1;
}

/* -------------------------------------------------------------------------
 * Native folder picker (macOS / Linux / Windows)
 * Returns: 1 = selected, 0 = cancelled, -1 = unavailable
 * ------------------------------------------------------------------------- */
static int show_native_folder_dialog(const char *start_dir, char *out, size_t out_size)
{
    (void)start_dir;
    if (!out || out_size == 0)
        return -1;
    out[0] = '\0';

#if defined(__APPLE__)
    {
        FILE *pipe = popen(
            "osascript -e 'POSIX path of (choose folder with prompt \"Select your original Death Rally data folder:\")' 2>/dev/null",
            "r");
        if (!pipe)
            return -1;
        if (fgets(out, (int)out_size, pipe)) {
            size_t len = strlen(out);
            while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r'))
                out[--len] = '\0';
            strip_trailing_slashes(out);
        }
        {
            int status = pclose(pipe);
            if (status != 0 || out[0] == '\0') {
                out[0] = '\0';
                return 0; /* Cancelled */
            }
        }
        return 1;
    }
#elif defined(_WIN32)
    {
        BROWSEINFOA bi;
        LPITEMIDLIST pidl;
        char path[MAX_PATH];

        memset(&bi, 0, sizeof(bi));
        bi.lpszTitle = "Select your original Death Rally data folder:";
        bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
        pidl = SHBrowseForFolderA(&bi);
        if (!pidl)
            return 0;
        if (SHGetPathFromIDListA(pidl, path)) {
            snprintf(out, out_size, "%s", path);
            strip_trailing_slashes(out);
            CoTaskMemFree(pidl);
            return 1;
        }
        CoTaskMemFree(pidl);
        return 0;
    }
#elif defined(__linux__)
    {
        FILE *pipe = popen(
            "zenity --file-selection --directory --title=\"Select your original Death Rally data folder\" 2>/dev/null",
            "r");
        int status;
        if (!pipe)
            return -1;
        if (fgets(out, (int)out_size, pipe)) {
            size_t len = strlen(out);
            while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r'))
                out[--len] = '\0';
            strip_trailing_slashes(out);
        }
        status = pclose(pipe);
        if (status == 0 && out[0] != '\0')
            return 1;
        out[0] = '\0';
        /* Try kdialog if zenity wasn't installed (exit 127). */
        if (status != 0) {
            pipe = popen(
                "kdialog --getexistingdirectory . --title \"Select your original Death Rally data folder\" 2>/dev/null",
                "r");
            if (!pipe)
                return -1;
            if (fgets(out, (int)out_size, pipe)) {
                size_t len = strlen(out);
                while (len > 0 && (out[len - 1] == '\n' || out[len - 1] == '\r'))
                    out[--len] = '\0';
                strip_trailing_slashes(out);
            }
            status = pclose(pipe);
            if (status == 0 && out[0] != '\0')
                return 1;
            out[0] = '\0';
            if ((status >> 8) == 127)
                return -1;
        }
        return 0;
    }
#else
    return -1;
#endif
}
#endif /* !FIXED_CONSOLE_DATA_DIR */

/* -------------------------------------------------------------------------
 * 640x480 MS-DOS GUI drawing helpers (asset-free, classic 16-color VGA)
 * ------------------------------------------------------------------------- */
enum {
    DOS_BLACK = 0,
    DOS_BLUE = 1,
    DOS_DARK_BLUE = 2,
    DOS_GREEN = 3,
    DOS_CYAN = 4,
    DOS_RED = 5,
    DOS_BROWN = 6,
    DOS_LGRAY = 7,
    DOS_DGRAY = 8,
    DOS_BBLUE = 9,
    DOS_BGREEN = 10,
    DOS_BCYAN = 11,
    DOS_BRED = 12,
    DOS_YELLOW = 13,
    DOS_WHITE = 14,
    DOS_NAVY = 15
};

static void set_pal(unsigned char idx, int r, int g, int b)
{
    platform_video_dac_outp(VGA_DAC_WRITE_INDEX, idx);
    platform_video_dac_outp(VGA_DAC_DATA, (r * 63 + 127) / 255);
    platform_video_dac_outp(VGA_DAC_DATA, (g * 63 + 127) / 255);
    platform_video_dac_outp(VGA_DAC_DATA, (b * 63 + 127) / 255);
}

static void init_setup_palette(void)
{
    set_pal(DOS_BLACK,     0,   0,   0);
    set_pal(DOS_BLUE,      0,   0, 170);
    set_pal(DOS_DARK_BLUE, 0,   0, 128);
    set_pal(DOS_GREEN,     0, 150,   0);
    set_pal(DOS_CYAN,      0, 170, 170);
    set_pal(DOS_RED,     170,   0,   0);
    set_pal(DOS_BROWN,   170,  85,   0);
    set_pal(DOS_LGRAY,   170, 170, 170);
    set_pal(DOS_DGRAY,    85,  85,  85);
    set_pal(DOS_BBLUE,    85,  85, 255);
    set_pal(DOS_BGREEN,   85, 255,  85);
    set_pal(DOS_BCYAN,    85, 255, 255);
    set_pal(DOS_BRED,    255,  85,  85);
    set_pal(DOS_YELLOW,  255, 255,  85);
    set_pal(DOS_WHITE,   255, 255, 255);
    set_pal(DOS_NAVY,      0,   0,  88);
}

#ifdef __PSP__
#define UI_FB_W 480
#define UI_FB_H 272
#else
#define UI_FB_W 640
#define UI_FB_H 480
#endif

static void ui_fill(int x, int y, int w, int h, unsigned char col)
{
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > UI_FB_W ? UI_FB_W : x + w;
    int y1 = y + h > UI_FB_H ? UI_FB_H : y + h;
    int r;

    if (x0 >= x1 || y0 >= y1)
        return;
    for (r = y0; r < y1; ++r)
        memset(sdl_vga_framebuffer + r * UI_FB_W + x0, col, (size_t)(x1 - x0));
}

static void ui_rect(int x, int y, int w, int h, unsigned char col)
{
    ui_fill(x, y, w, 1, col);
    ui_fill(x, y + h - 1, w, 1, col);
    ui_fill(x, y, 1, h, col);
    ui_fill(x + w - 1, y, 1, h, col);
}

static void ui_double_box(int x, int y, int w, int h, unsigned char col)
{
    ui_rect(x, y, w, h, col);
    ui_rect(x + 3, y + 3, w - 6, h - 6, col);
}

static void ui_draw_dos_desktop(void)
{
    int y, x;
#ifdef __PSP__
    const int top_h = 18;
    const int bot_h = 18;
#else
    const int top_h = 24;
    const int bot_h = 24;
#endif
    const int dither_top = top_h + 2;
    const int dither_bot = UI_FB_H - bot_h;
    /* Classic DOS blue dithered background (Turbo Vision / SETUP.EXE style) */
    for (y = dither_top; y < dither_bot; ++y) {
        unsigned char *row = sdl_vga_framebuffer + y * UI_FB_W;
        for (x = 0; x < UI_FB_W; ++x) {
            row[x] = (((x ^ y) & 1) == 0) ? DOS_BLUE : DOS_DARK_BLUE;
        }
    }
    /* Top menu/title bar */
    ui_fill(0, 0, UI_FB_W, top_h, DOS_LGRAY);
    ui_fill(0, top_h, UI_FB_W, 2, DOS_RED);
    /* Bottom status bar */
    ui_fill(0, dither_bot, UI_FB_W, bot_h, DOS_LGRAY);
}

static void ui_draw_char(int x, int y, char ch, unsigned char col, int scale)
{
    int idx = (unsigned char)ch - 32;
    int row, bit, sy, sx;
    if (idx < 0 || idx >= 95)
        idx = '?' - 32;
    for (row = 0; row < 8; ++row) {
        unsigned char bits = k_font8x8[idx][row];
        if (!bits)
            continue;
        for (bit = 0; bit < 8; ++bit) {
            if (bits & (0x80u >> bit)) {
                for (sy = 0; sy < scale; ++sy) {
                    int py = y + row * scale + sy;
                    if (py < 0 || py >= UI_FB_H)
                        continue;
                    for (sx = 0; sx < scale; ++sx) {
                        int px = x + bit * scale + sx;
                        if (px >= 0 && px < UI_FB_W)
                            sdl_vga_framebuffer[py * UI_FB_W + px] = col;
                    }
                }
            }
        }
    }
}

static void ui_text(int x, int y, const char *s, unsigned char col, int scale, int bold)
{
    int cx = x;
    if (!s)
        return;
    while (*s) {
        ui_draw_char(cx, y, *s, col, scale);
        if (bold)
            ui_draw_char(cx + 1, y, *s, col, scale);
        cx += 8 * scale;
        ++s;
    }
}

static void ui_text_fit(int x, int y, const char *s, int max_px,
                        unsigned char col, int scale, int bold, int middle)
{
    char buf[256];
    int char_w = 8 * scale;
    int max_chars = max_px / char_w;
    size_t len;

    if (!s || max_chars <= 0)
        return;
    len = strlen(s);
    if ((int)len <= max_chars) {
        ui_text(x, y, s, col, scale, bold);
        return;
    }
    if (max_chars < 5) {
        snprintf(buf, sizeof(buf), "%.*s", max_chars, s);
        ui_text(x, y, buf, col, scale, bold);
        return;
    }
    if (!middle) {
        int keep = max_chars - 3;
        if (keep > (int)sizeof(buf) - 4)
            keep = (int)sizeof(buf) - 4;
        snprintf(buf, sizeof(buf), "%.*s...", keep, s);
    } else {
        int avail = max_chars - 3;
        int head = avail / 3;
        int tail = avail - head;
        if (head + tail + 4 > (int)sizeof(buf)) {
            head = 20;
            tail = 40;
        }
        snprintf(buf, sizeof(buf), "%.*s...%s", head, s, s + (len - (size_t)tail));
    }
    ui_text(x, y, buf, col, scale, bold);
}

static void ui_draw_dos_window(int x, int y, int w, int h, const char *title)
{
    /* Classic DOS hard black drop shadow */
    ui_fill(x + 10, y + 10, w, h, DOS_BLACK);
    /* Window body */
    ui_fill(x, y, w, h, DOS_LGRAY);
    /* Double-line DOS border */
    ui_double_box(x + 6, y + 6, w - 12, h - 12, DOS_WHITE);
    if (title && *title) {
        int tw = ((int)strlen(title) + 2) * 8;
        int tx = x + (w - tw) / 2;
        ui_fill(tx - 4, y + 2, tw + 8, 14, DOS_BLUE);
        ui_text(tx + 4, y + 5, title, DOS_YELLOW, 1, 0);
    }
}

static int ui_draw_hotkey(int x, int y, const char *key, const char *desc)
{
    ui_text(x, y, key, DOS_RED, 1, 0);
    x += (int)strlen(key) * 8 + 4;
    ui_text(x, y, desc, DOS_BLACK, 1, 0);
    x += (int)strlen(desc) * 8 + 18;
    return x;
}

typedef struct {
    int x, y, w, h;
    const char *label;
    int enabled;
    int primary;
} UiButton;

static int pt_in_btn(const UiButton *b, int px, int py)
{
    return b->enabled && px >= b->x && px < b->x + b->w && py >= b->y && py < b->y + b->h;
}

static void ui_draw_button(const UiButton *b, int focused, int hovered)
{
    unsigned char bg, fg;
    int active = focused || hovered;
    int tw, tx, ty;

    if (!b->enabled) {
        ui_fill(b->x, b->y, b->w, b->h, DOS_LGRAY);
        ui_rect(b->x, b->y, b->w, b->h, DOS_DGRAY);
        tw = (int)strlen(b->label) * 8;
        tx = b->x + (b->w - tw) / 2;
        ty = b->y + (b->h - 8) / 2;
        ui_text(tx, ty, b->label, DOS_DGRAY, 1, 0);
        return;
    }

    /* DOS button hard black drop shadow */
    ui_fill(b->x + 4, b->y + 4, b->w, b->h, DOS_BLACK);

    if (b->primary) {
        bg = active ? DOS_GREEN : DOS_CYAN;
        fg = active ? DOS_YELLOW : DOS_BLACK;
    } else {
        bg = active ? DOS_BLUE : DOS_CYAN;
        fg = active ? DOS_YELLOW : DOS_BLACK;
    }

    ui_fill(b->x, b->y, b->w, b->h, bg);
    if (active)
        ui_rect(b->x, b->y, b->w, b->h, DOS_WHITE);

    tw = (int)strlen(b->label) * 8;
    tx = b->x + (b->w - tw) / 2;
    ty = b->y + (b->h - 8) / 2;
    ui_text(tx, ty, b->label, fg, 1, 0);

    if (active) {
        ui_draw_char(b->x + 6, ty, '>', DOS_YELLOW, 1);
        ui_draw_char(b->x + b->w - 14, ty, '<', DOS_YELLOW, 1);
    }
}

#ifndef FIXED_CONSOLE_DATA_DIR
static void format_friendly_path(const char *path, char *out, size_t out_size)
{
#ifdef _WIN32
    const char *home = getenv("USERPROFILE");
#else
    const char *home = getenv("HOME");
#endif
    if (home && *home) {
        size_t hlen = strlen(home);
        while (hlen > 1 && (home[hlen - 1] == '/' || home[hlen - 1] == '\\'))
            --hlen;
        if (strncmp(path, home, hlen) == 0 &&
            (path[hlen] == '\0' || path[hlen] == '/' || path[hlen] == '\\')) {
            snprintf(out, out_size, "~%s", path + hlen);
            return;
        }
    }
    snprintf(out, out_size, "%s", path);
}
#endif

static void scan_required_files(const char *dir, int present_out[REQUIRED_FILE_COUNT], int *found_out)
{
    int i;
    int found = 0;
    int dir_ok = (dir && *dir && is_directory(dir));
    for (i = 0; i < REQUIRED_FILE_COUNT; ++i) {
        int ok = dir_ok ? file_exists_nonempty_ci(dir, k_required_files[i]) : 0;
        present_out[i] = ok;
        if (ok)
            ++found;
    }
    if (found_out)
        *found_out = found;
}

/* -------------------------------------------------------------------------
 * Console missing-data error screen (Switch / PS Vita)
 * Fixed data path only; displays missing files and a single Quit action.
 * ------------------------------------------------------------------------- */
#ifdef FIXED_CONSOLE_DATA_DIR
static void run_console_missing_data_screen(const char *required_dir, const char *err_msg)
{
    int file_present[REQUIRED_FILE_COUNT];
    int files_found = 0;
    int mx = -1, my = -1;
    UiButton quit_btn;
    SDL_Event ev;

    memset(file_present, 0, sizeof(file_present));
    scan_required_files(required_dir, file_present, &files_found);

    platform_video_set_mode(UI_FB_W, UI_FB_H);
    init_setup_palette();

#ifdef __PSP__
    quit_btn.x = 184;
    quit_btn.y = 208;
    quit_btn.w = 112;
    quit_btn.h = 22;
#else
    quit_btn.x = 264;
    quit_btn.y = 382;
    quit_btn.w = 112;
    quit_btn.h = 28;
#endif
    quit_btn.label = "Quit";
    quit_btn.enabled = 1;
    quit_btn.primary = 1;

    for (;;) {
        int i, hx;
        int hovered = pt_in_btn(&quit_btn, mx, my);
        char header_buf[64];

        ui_draw_dos_desktop();
#ifdef __PSP__
        ui_text(8, 5, "OPEN DEATH RALLY - DATA REQUIRED", DOS_BLACK, 1, 0);
        ui_text(392, 5, "v1.1 [PSP]", DOS_DGRAY, 1, 0);

        ui_draw_dos_window(12, 24, 456, 218, " DEATH RALLY - DATA REQUIRED ");

        ui_fill(24, 42, 432, 28, DOS_RED);
        ui_rect(24, 42, 432, 28, DOS_YELLOW);
        ui_text(32, 46, "ERROR: ORIGINAL GAME DATA NOT FOUND", DOS_YELLOW, 1, 0);
        ui_text(32, 58, "Copy Death Rally (US or EU) files to:", DOS_WHITE, 1, 0);

        ui_fill(24, 74, 432, 18, DOS_NAVY);
        ui_rect(24, 74, 432, 18, DOS_WHITE);
        ui_text(30, 79, ">", DOS_YELLOW, 1, 0);
        ui_text_fit(44, 79, required_dir, 404, DOS_WHITE, 1, 0, 1);

        snprintf(header_buf, sizeof(header_buf), "REQUIRED ARCHIVES (%d/%d):",
                 files_found, REQUIRED_FILE_COUNT);
        ui_text(24, 98, header_buf, DOS_BLACK, 1, 0);

        ui_fill(24, 110, 432, 68, DOS_NAVY);
        ui_rect(24, 110, 432, 68, DOS_WHITE);
        for (i = 0; i < REQUIRED_FILE_COUNT; ++i) {
            int col = i % 3;
            int row = i / 3;
            int fx = 32 + col * 142;
            int fy = 116 + row * 12;
            int ok = file_present[i];
            unsigned char tag_col = ok ? DOS_BGREEN : DOS_BRED;
            unsigned char name_col = ok ? DOS_WHITE : DOS_LGRAY;
            ui_text(fx, fy, ok ? "[OK]" : "[--]", tag_col, 1, 0);
            ui_text(fx + 36, fy, k_required_files[i], name_col, 1, 0);
        }

        ui_fill(24, 183, 432, 20, DOS_RED);
        ui_rect(24, 183, 432, 20, DOS_YELLOW);
        ui_text_fit(32, 189,
                    (err_msg && *err_msg) ? err_msg : "ORIGINAL GAME DATA MISSING",
                    416, DOS_WHITE, 1, 0, 0);

        ui_draw_button(&quit_btn, 1, hovered);

        hx = 8;
        ui_draw_hotkey(hx, 259, "Cross / Circle", "Quit");
#else
        ui_text(12, 8, "OPEN DEATH RALLY  -  DATA REQUIRED", DOS_BLACK, 1, 0);
        ui_text(520, 8, "v1.1 [SDL2]", DOS_DGRAY, 1, 0);

        ui_draw_dos_window(36, 44, 568, 388, " DEATH RALLY (1996) - ORIGINAL DATA REQUIRED ");

        ui_fill(56, 70, 528, 36, DOS_RED);
        ui_rect(56, 70, 528, 36, DOS_YELLOW);
        ui_text(66, 76, "ERROR: ORIGINAL GAME DATA NOT FOUND", DOS_YELLOW, 1, 0);
        ui_text(66, 92, "Copy your Death Rally (US or EU) files to the folder below.", DOS_WHITE, 1, 0);

        ui_text(56, 120, "EXPECTED DIRECTORY:", DOS_BLACK, 1, 0);
        ui_fill(56, 134, 528, 26, DOS_NAVY);
        ui_rect(56, 134, 528, 26, DOS_WHITE);
        ui_text(64, 143, ">", DOS_YELLOW, 1, 0);
        ui_text_fit(78, 143, required_dir, 498, DOS_WHITE, 1, 0, 1);

        snprintf(header_buf, sizeof(header_buf), "REQUIRED ARCHIVES (%d/%d):",
                 files_found, REQUIRED_FILE_COUNT);
        ui_text(56, 174, header_buf, DOS_BLACK, 1, 0);

        ui_fill(56, 188, 528, 128, DOS_NAVY);
        ui_rect(56, 188, 528, 128, DOS_WHITE);
        for (i = 0; i < REQUIRED_FILE_COUNT; ++i) {
            int col = i % 4;
            int row = i / 4;
            int fx = 66 + col * 128;
            int fy = 198 + row * 28;
            int ok = file_present[i];
            unsigned char tag_col = ok ? DOS_BGREEN : DOS_BRED;
            unsigned char name_col = ok ? DOS_WHITE : DOS_LGRAY;
            ui_text(fx, fy, ok ? "[OK]" : "[--]", tag_col, 1, 0);
            ui_text(fx + 36, fy, k_required_files[i], name_col, 1, 0);
        }

        ui_fill(56, 330, 528, 26, DOS_RED);
        ui_rect(56, 330, 528, 26, DOS_YELLOW);
        ui_text_fit(66, 339,
                    (err_msg && *err_msg) ? err_msg : "ORIGINAL GAME DATA MISSING",
                    508, DOS_WHITE, 1, 0, 0);

        ui_draw_button(&quit_btn, 1, hovered);

        hx = 12;
#if defined(__vita__)
        ui_draw_hotkey(hx, 464, "Cross / Circle", "Quit");
#else
        ui_draw_hotkey(hx, 464, "A / B", "Quit");
#endif
#endif

        platform_video_present();

        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                return;
            if (ev.type == SDL_WINDOWEVENT &&
                (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                 ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                platform_video_update_viewport();
            } else if (ev.type == SDL_MOUSEMOTION) {
                platform_video_window_to_fb(ev.motion.x, ev.motion.y, &mx, &my);
            } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                platform_video_window_to_fb(ev.button.x, ev.button.y, &mx, &my);
                if (pt_in_btn(&quit_btn, mx, my))
                    return;
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode sym = ev.key.keysym.sym;
                if (sym == SDLK_ESCAPE || sym == SDLK_RETURN ||
                    sym == SDLK_KP_ENTER || sym == SDLK_SPACE)
                    return;
            } else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                Uint8 b = ev.cbutton.button;
                if (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_B ||
                    b == SDL_CONTROLLER_BUTTON_START || b == SDL_CONTROLLER_BUTTON_BACK)
                    return;
            }
        }

        SDL_Delay(16);
    }
}
#else
/* -------------------------------------------------------------------------
 * In-window folder browser fallback (for Linux without zenity/kdialog)
 * ------------------------------------------------------------------------- */
#ifndef _WIN32
#define BROWSER_MAX_ENTRIES 256

static int cmp_str_ptr(const void *a, const void *b)
{
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcasecmp(sa, sb);
}

static int run_in_window_folder_browser(const char *start_dir, char *out, size_t out_size)
{
    char cur_dir[1024];
    char *entries[BROWSER_MAX_ENTRIES];
    int count = 0;
    int sel = 0;
    int scroll = 0;
    int visible_rows = 15;
    int need_reload = 1;
    int result = 0;
    SDL_Event ev;

    if (start_dir && *start_dir && is_directory(start_dir)) {
        make_absolute_path(start_dir, cur_dir, sizeof(cur_dir));
    } else {
        const char *home = getenv("HOME");
        if (home && is_directory(home))
            make_absolute_path(home, cur_dir, sizeof(cur_dir));
        else
            snprintf(cur_dir, sizeof(cur_dir), "/");
    }

    for (;;) {
        int i;
        int hx;
        int is_root = (strcmp(cur_dir, "/") == 0);
        if (need_reload) {
            DIR *d;
            struct dirent *ent;
            for (i = 0; i < count; ++i)
                free(entries[i]);
            count = 0;
            if (!is_root)
                entries[count++] = strdup("..");
            d = opendir(cur_dir);
            if (d) {
                while ((ent = readdir(d)) != NULL && count < BROWSER_MAX_ENTRIES) {
                    char full[1280];
                    if (ent->d_name[0] == '.')
                        continue;
                    if (is_root)
                        snprintf(full, sizeof(full), "%s%s", cur_dir, ent->d_name);
                    else
                        snprintf(full, sizeof(full), "%s/%s", cur_dir, ent->d_name);
                    if (is_directory(full))
                        entries[count++] = strdup(ent->d_name);
                }
                closedir(d);
            }
            if (count > 1 && strcmp(entries[0], "..") == 0)
                qsort(entries + 1, (size_t)(count - 1), sizeof(char *), cmp_str_ptr);
            else if (count > 1)
                qsort(entries, (size_t)count, sizeof(char *), cmp_str_ptr);
            sel = 0;
            scroll = 0;
            need_reload = 0;
        }

        /* Draw DOS folder browser */
        ui_draw_dos_desktop();
        ui_text(12, 8, "OPEN DEATH RALLY  -  BROWSE DIRECTORY", DOS_BLACK, 1, 0);
        ui_text(520, 8, "v1.1 [SDL2]", DOS_DGRAY, 1, 0);

        ui_draw_dos_window(36, 42, 568, 392, " SELECT DEATH RALLY DIRECTORY ");

        ui_text(56, 68, "CURRENT PATH:", DOS_BLACK, 1, 0);
        ui_fill(56, 82, 528, 22, DOS_NAVY);
        ui_rect(56, 82, 528, 22, DOS_WHITE);
        ui_text_fit(64, 89, cur_dir, 512, DOS_YELLOW, 1, 0, 1);

        ui_fill(56, 114, 528, visible_rows * 20 + 6, DOS_NAVY);
        ui_rect(56, 114, 528, visible_rows * 20 + 6, DOS_WHITE);

        if (sel < scroll)
            scroll = sel;
        if (sel >= scroll + visible_rows)
            scroll = sel - visible_rows + 1;

        for (i = 0; i < visible_rows && scroll + i < count; ++i) {
            int idx = scroll + i;
            int ry = 117 + i * 20;
            int is_sel = (idx == sel);
            char label[280];
            if (is_sel)
                ui_fill(58, ry, 524, 18, DOS_CYAN);
            snprintf(label, sizeof(label), "[DIR] %s", entries[idx]);
            ui_text_fit(66, ry + 5, label, 508,
                        is_sel ? DOS_BLACK : DOS_WHITE, 1, 0, 0);
        }

        hx = 12;
        hx = ui_draw_hotkey(hx, 464, "Up/Down", "Move");
        hx = ui_draw_hotkey(hx, 464, "Enter", "Open Dir");
        hx = ui_draw_hotkey(hx, 464, "Space", "Use This Dir");
        ui_draw_hotkey(hx, 464, "Esc", "Cancel");

        platform_video_present();

        while (SDL_PollEvent(&ev)) {
            int do_open = 0;
            int do_use = 0;
            int do_cancel = 0;

            if (ev.type == SDL_QUIT) {
                result = -2;
                goto done;
            }
            if (ev.type == SDL_WINDOWEVENT &&
                (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                 ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                platform_video_update_viewport();
            }
            if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode sym = ev.key.keysym.sym;
                if (sym == SDLK_ESCAPE) {
                    do_cancel = 1;
                } else if (sym == SDLK_UP && sel > 0) {
                    --sel;
                } else if (sym == SDLK_DOWN && sel + 1 < count) {
                    ++sel;
                } else if (sym == SDLK_SPACE) {
                    do_use = 1;
                } else if ((sym == SDLK_RETURN || sym == SDLK_KP_ENTER) && count > 0) {
                    do_open = 1;
                }
            } else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                Uint8 b = ev.cbutton.button;
                if (b == SDL_CONTROLLER_BUTTON_B) {
                    do_cancel = 1;
                } else if (b == SDL_CONTROLLER_BUTTON_DPAD_UP && sel > 0) {
                    --sel;
                } else if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN && sel + 1 < count) {
                    ++sel;
                } else if (b == SDL_CONTROLLER_BUTTON_X || b == SDL_CONTROLLER_BUTTON_START) {
                    do_use = 1;
                } else if (b == SDL_CONTROLLER_BUTTON_A && count > 0) {
                    do_open = 1;
                }
            }

            if (do_cancel) {
                result = 0;
                goto done;
            }
            if (do_use) {
                snprintf(out, out_size, "%s", cur_dir);
                result = 1;
                goto done;
            }
            if (do_open) {
                if (strcmp(entries[sel], "..") == 0) {
                    char *slash = strrchr(cur_dir, '/');
                    if (slash && slash != cur_dir)
                        *slash = '\0';
                    else
                        snprintf(cur_dir, sizeof(cur_dir), "/");
                } else {
                    char next[1280];
                    if (is_root)
                        snprintf(next, sizeof(next), "%s%s", cur_dir, entries[sel]);
                    else
                        snprintf(next, sizeof(next), "%s/%s", cur_dir, entries[sel]);
                    snprintf(cur_dir, sizeof(cur_dir), "%s", next);
                }
                need_reload = 1;
            }
        }
        SDL_Delay(16);
    }

done:
    for (int i = 0; i < count; ++i)
        free(entries[i]);
    return result;
}
#endif

/* -------------------------------------------------------------------------
 * Main MS-DOS style setup screen loop
 * Returns 1 when a valid folder is confirmed & saved, 0 if user exited.
 * ------------------------------------------------------------------------- */
enum {
    BTN_CHOOSE = 0,
    BTN_CLEAR,
    BTN_PLAY,
    BTN_EXIT,
    BTN_COUNT
};

static int run_data_setup_screen(const char *initial_path, const char *initial_notice)
{
    char current_path[1024];
    char status_error[256];
    char notice[256];
    int file_present[REQUIRED_FILE_COUNT];
    int files_found = 0;
    int valid = 0;
    int focused = BTN_CHOOSE;
    int hovered = -1;
    int mx = -1, my = -1;
    UiButton btns[BTN_COUNT];
    SDL_Event ev;

    current_path[0] = '\0';
    status_error[0] = '\0';
    notice[0] = '\0';
    memset(file_present, 0, sizeof(file_present));

    if (initial_notice && *initial_notice)
        snprintf(notice, sizeof(notice), "%s", initial_notice);

    if (initial_path && *initial_path) {
        snprintf(current_path, sizeof(current_path), "%s", initial_path);
        valid = platform_validate_data_dir(current_path, status_error, sizeof(status_error));
        scan_required_files(current_path, file_present, &files_found);
    }

    platform_video_set_mode(640, 480);
    init_setup_palette();
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

    for (;;) {
        int state = valid ? 1 : (current_path[0] ? 2 : 0);
        int i, hx;
        char header_buf[64];

        /* Button layout along bottom of DOS dialog */
        btns[BTN_CHOOSE].x = 56;
        btns[BTN_CHOOSE].y = 382;
        btns[BTN_CHOOSE].w = 186;
        btns[BTN_CHOOSE].h = 28;
        btns[BTN_CHOOSE].label = current_path[0] ? "Change Folder..." : "Choose Folder...";
        btns[BTN_CHOOSE].enabled = 1;
        btns[BTN_CHOOSE].primary = 0;

        btns[BTN_CLEAR].x = 256;
        btns[BTN_CLEAR].y = 382;
        btns[BTN_CLEAR].w = 92;
        btns[BTN_CLEAR].h = 28;
        btns[BTN_CLEAR].label = "Clear";
        btns[BTN_CLEAR].enabled = (current_path[0] != '\0');
        btns[BTN_CLEAR].primary = 0;

        btns[BTN_PLAY].x = 368;
        btns[BTN_PLAY].y = 382;
        btns[BTN_PLAY].w = 114;
        btns[BTN_PLAY].h = 28;
        btns[BTN_PLAY].label = "Launch";
        btns[BTN_PLAY].enabled = valid;
        btns[BTN_PLAY].primary = 1;

        btns[BTN_EXIT].x = 496;
        btns[BTN_EXIT].y = 382;
        btns[BTN_EXIT].w = 88;
        btns[BTN_EXIT].h = 28;
        btns[BTN_EXIT].label = "Quit";
        btns[BTN_EXIT].enabled = 1;
        btns[BTN_EXIT].primary = 0;

        if (!btns[focused].enabled)
            focused = valid ? BTN_PLAY : BTN_CHOOSE;

        hovered = -1;
        for (i = 0; i < BTN_COUNT; ++i) {
            if (pt_in_btn(&btns[i], mx, my)) {
                hovered = i;
                break;
            }
        }

        /* DOS desktop, top bar, and centered dialog */
        ui_draw_dos_desktop();
        ui_text(12, 8, "OPEN DEATH RALLY  -  DATA SETUP", DOS_BLACK, 1, 0);
        ui_text(520, 8, "v1.1 [SDL2]", DOS_DGRAY, 1, 0);

        ui_draw_dos_window(36, 44, 568, 388, " DEATH RALLY (1996) - ORIGINAL DATA ");

        /* Intro or red DOS alert banner */
        if (notice[0]) {
            ui_fill(56, 70, 528, 36, DOS_RED);
            ui_rect(56, 70, 528, 36, DOS_YELLOW);
            ui_text(66, 76, "ERROR: GAME DATA NOT FOUND", DOS_YELLOW, 1, 0);
            ui_text_fit(66, 92, notice, 508, DOS_WHITE, 1, 0, 0);
        } else {
            ui_text(56, 72, "Select your original Death Rally (US or EU) data folder.",
                    DOS_BLACK, 1, 0);
            ui_text(56, 88, "Choose a folder below, drag & drop it here, or pass --data.",
                    DOS_DGRAY, 1, 0);
        }

        /* Sunken DOS terminal path field */
        ui_text(56, 120, "DATA DIRECTORY:", DOS_BLACK, 1, 0);
        ui_fill(56, 134, 528, 26, DOS_NAVY);
        ui_rect(56, 134, 528, 26, DOS_WHITE);
        ui_text(64, 143, ">", DOS_YELLOW, 1, 0);
        if (current_path[0]) {
            char friendly[1024];
            format_friendly_path(current_path, friendly, sizeof(friendly));
            ui_text_fit(78, 143, friendly, 498, DOS_WHITE, 1, 0, 1);
        } else {
            ui_text(78, 143, "<none selected>", DOS_LGRAY, 1, 0);
        }

        /* 14-file required archives checklist (4 cols x 4 rows) */
        snprintf(header_buf, sizeof(header_buf), "REQUIRED ARCHIVES (%d/%d):",
                 files_found, REQUIRED_FILE_COUNT);
        ui_text(56, 174, header_buf, DOS_BLACK, 1, 0);

        ui_fill(56, 188, 528, 128, DOS_NAVY);
        ui_rect(56, 188, 528, 128, DOS_WHITE);
        for (i = 0; i < REQUIRED_FILE_COUNT; ++i) {
            int col = i % 4;
            int row = i / 4;
            int fx = 66 + col * 128;
            int fy = 198 + row * 28;
            int ok = file_present[i];
            unsigned char tag_col = ok ? DOS_BGREEN
                                       : (current_path[0] ? DOS_BRED : DOS_LGRAY);
            unsigned char name_col = ok ? DOS_WHITE : DOS_LGRAY;
            ui_text(fx, fy, ok ? "[OK]" : "[--]", tag_col, 1, 0);
            ui_text(fx + 36, fy, k_required_files[i], name_col, 1, 0);
        }

        /* Status bar inside dialog */
        if (state == 1) {
            ui_fill(56, 330, 528, 26, DOS_GREEN);
            ui_rect(56, 330, 528, 26, DOS_WHITE);
            ui_text(66, 339, "STATUS: READY - ALL 14 ARCHIVES VERIFIED", DOS_YELLOW, 1, 0);
        } else if (state == 2) {
            ui_fill(56, 330, 528, 26, DOS_RED);
            ui_rect(56, 330, 528, 26, DOS_YELLOW);
            ui_text_fit(66, 339,
                        status_error[0] ? status_error : "INVALID DATA DIRECTORY",
                        508, DOS_WHITE, 1, 0, 0);
        } else {
            ui_fill(56, 330, 528, 26, DOS_BLUE);
            ui_rect(56, 330, 528, 26, DOS_BCYAN);
            ui_text(66, 339, "STATUS: WAITING FOR DEATH RALLY DIRECTORY...", DOS_BCYAN, 1, 0);
        }

        for (i = 0; i < BTN_COUNT; ++i)
            ui_draw_button(&btns[i], focused == i, hovered == i);

        /* Bottom DOS hotkey bar */
        hx = 12;
        hx = ui_draw_hotkey(hx, 464, "Tab/Arrows", "Move");
        hx = ui_draw_hotkey(hx, 464, "Enter", "Select");
        hx = ui_draw_hotkey(hx, 464, "Esc", "Quit");
        ui_draw_hotkey(hx, 464, "Drop Folder", "Load Path");

        platform_video_present();

        /* Pump events */
        while (SDL_PollEvent(&ev)) {
            int activate = -1;

            if (ev.type == SDL_QUIT)
                return 0;

            if (ev.type == SDL_WINDOWEVENT &&
                (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
                 ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
                platform_video_update_viewport();
            } else if (ev.type == SDL_DROPFILE) {
                char *dropped = ev.drop.file;
                if (dropped) {
                    char abs_p[1024];
                    if (make_absolute_path(dropped, abs_p, sizeof(abs_p)))
                        snprintf(current_path, sizeof(current_path), "%s", abs_p);
                    else
                        snprintf(current_path, sizeof(current_path), "%s", dropped);
                    strip_trailing_slashes(current_path);
                    valid = platform_validate_data_dir(current_path, status_error, sizeof(status_error));
                    scan_required_files(current_path, file_present, &files_found);
                    notice[0] = '\0';
                    if (valid)
                        focused = BTN_PLAY;
                    SDL_free(dropped);
                }
            } else if (ev.type == SDL_MOUSEMOTION) {
                platform_video_window_to_fb(ev.motion.x, ev.motion.y, &mx, &my);
            } else if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) {
                platform_video_window_to_fb(ev.button.x, ev.button.y, &mx, &my);
                for (i = 0; i < BTN_COUNT; ++i) {
                    if (pt_in_btn(&btns[i], mx, my)) {
                        focused = i;
                        activate = i;
                        break;
                    }
                }
            } else if (ev.type == SDL_KEYDOWN) {
                SDL_Keycode sym = ev.key.keysym.sym;
                if (sym == SDLK_ESCAPE) {
                    return 0;
                } else if (sym == SDLK_TAB || sym == SDLK_DOWN || sym == SDLK_RIGHT) {
                    int step = (sym == SDLK_TAB && (ev.key.keysym.mod & KMOD_SHIFT)) ? -1 : 1;
                    do {
                        focused = (focused + step + BTN_COUNT) % BTN_COUNT;
                    } while (!btns[focused].enabled);
                } else if (sym == SDLK_UP || sym == SDLK_LEFT) {
                    do {
                        focused = (focused - 1 + BTN_COUNT) % BTN_COUNT;
                    } while (!btns[focused].enabled);
                } else if (sym == SDLK_RETURN || sym == SDLK_KP_ENTER || sym == SDLK_SPACE) {
                    activate = focused;
                }
            } else if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                Uint8 b = ev.cbutton.button;
                if (b == SDL_CONTROLLER_BUTTON_B) {
                    return 0;
                } else if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN ||
                           b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) {
                    do {
                        focused = (focused + 1) % BTN_COUNT;
                    } while (!btns[focused].enabled);
                } else if (b == SDL_CONTROLLER_BUTTON_DPAD_UP ||
                           b == SDL_CONTROLLER_BUTTON_DPAD_LEFT) {
                    do {
                        focused = (focused - 1 + BTN_COUNT) % BTN_COUNT;
                    } while (!btns[focused].enabled);
                } else if (b == SDL_CONTROLLER_BUTTON_A) {
                    activate = focused;
                }
            }

            if (activate == BTN_EXIT) {
                return 0;
            } else if (activate == BTN_CLEAR) {
                current_path[0] = '\0';
                status_error[0] = '\0';
                notice[0] = '\0';
                valid = 0;
                files_found = 0;
                memset(file_present, 0, sizeof(file_present));
                focused = BTN_CHOOSE;
            } else if (activate == BTN_CHOOSE) {
                char chosen[1024];
                int res = show_native_folder_dialog(current_path, chosen, sizeof(chosen));
#ifndef _WIN32
                if (res < 0) {
                    res = run_in_window_folder_browser(current_path, chosen, sizeof(chosen));
                    if (res == -2)
                        return 0;
                }
#endif
                if (res == 1 && chosen[0]) {
                    char abs_p[1024];
                    if (make_absolute_path(chosen, abs_p, sizeof(abs_p)))
                        snprintf(current_path, sizeof(current_path), "%s", abs_p);
                    else
                        snprintf(current_path, sizeof(current_path), "%s", chosen);
                    strip_trailing_slashes(current_path);
                    valid = platform_validate_data_dir(current_path, status_error, sizeof(status_error));
                    scan_required_files(current_path, file_present, &files_found);
                    notice[0] = '\0';
                    if (valid)
                        focused = BTN_PLAY;
                }
            } else if (activate == BTN_PLAY && valid) {
                platform_set_data_dir(current_path);
                platform_save_data_dir(current_path);
                memset(sdl_vga_framebuffer, 0, 640 * 480);
                platform_video_present();
                return 1;
            }
        }

        SDL_Delay(16);
    }
}
#endif /* !FIXED_CONSOLE_DATA_DIR */

int platform_ensure_data_dir(const char *cli_data_dir)
{
    char err[256];
#ifndef FIXED_CONSOLE_DATA_DIR
    char candidate[1024];
    char notice[256];
#endif

    err[0] = '\0';

#ifdef FIXED_CONSOLE_DATA_DIR
    (void)cli_data_dir;
    if (platform_validate_data_dir(FIXED_CONSOLE_DATA_DIR, err, sizeof(err))) {
        platform_set_data_dir(FIXED_CONSOLE_DATA_DIR);
        return 1;
    }
#ifdef __PSP__
    {
        char alt_err[256];
        if (platform_validate_data_dir("ef0:/drally", alt_err, sizeof(alt_err))) {
            platform_set_data_dir("ef0:/drally");
            return 1;
        }
        if (platform_validate_data_dir(".", alt_err, sizeof(alt_err))) {
            platform_set_data_dir(".");
            return 1;
        }
    }
#endif
    run_console_missing_data_screen(FIXED_CONSOLE_DATA_DIR, err);
    return 0;
#else
    candidate[0] = '\0';
    notice[0] = '\0';

    if (cli_data_dir && *cli_data_dir) {
        if (platform_validate_data_dir(cli_data_dir, err, sizeof(err))) {
            char abs_p[1024];
            if (make_absolute_path(cli_data_dir, abs_p, sizeof(abs_p))) {
                platform_set_data_dir(abs_p);
                platform_save_data_dir(abs_p);
            } else {
                platform_set_data_dir(cli_data_dir);
                platform_save_data_dir(cli_data_dir);
            }
            return 1;
        }
        snprintf(notice, sizeof(notice), "Specified --data folder is invalid: %s", err);
        return run_data_setup_screen(cli_data_dir, notice);
    }

    if (platform_load_data_dir(candidate, sizeof(candidate))) {
        if (platform_validate_data_dir(candidate, err, sizeof(err))) {
            platform_set_data_dir(candidate);
            return 1;
        }
        snprintf(notice, sizeof(notice), "Saved game folder is no longer valid: %s", err);
        return run_data_setup_screen(candidate, notice);
    }

    /* Silent convenience: if launched directly inside a valid Death Rally folder, use it. */
    if (platform_validate_data_dir(".", err, sizeof(err))) {
        char abs_p[1024];
        if (make_absolute_path(".", abs_p, sizeof(abs_p)))
            platform_set_data_dir(abs_p);
        else
            platform_set_data_dir(".");
        return 1;
    }

    return run_data_setup_screen(NULL, NULL);
#endif
}
