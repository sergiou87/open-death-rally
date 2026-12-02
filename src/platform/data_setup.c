#include "platform.h"
#include "vga.h"
#include <SDL.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <direct.h>
#else
#include <dirent.h>
#include <limits.h>
#include <unistd.h>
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

static const char *const k_cfg_header = "Open Death Rally paths 1";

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

static int is_directory(const char *path)
{
    struct stat st;
    if (!path || !*path)
        return 0;
    if (stat(path, &st) != 0)
        return 0;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}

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
 * Persistent config file (SDL_GetPrefPath)
 * ------------------------------------------------------------------------- */
static int get_config_file_path(char *out, size_t out_size)
{
    char *pref = SDL_GetPrefPath("OpenDeathRally", "OpenDeathRally");
    if (!pref)
        return 0;
    snprintf(out, out_size, "%sdata_path.cfg", pref);
    SDL_free(pref);
    return 1;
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

/* -------------------------------------------------------------------------
 * 640x480 software UI drawing helpers (asset-free, VGA palette indices)
 * ------------------------------------------------------------------------- */
enum {
    COL_BG = 1,
    COL_HEADER,
    COL_HEADER_LINE,
    COL_CARD_BG,
    COL_CARD_SHADOW,
    COL_CARD_HILITE,
    COL_TEXT_DARK,
    COL_TEXT_MUTED,
    COL_TEXT_WHITE,
    COL_ACCENT_GRAY,
    COL_ACCENT_GREEN,
    COL_ACCENT_RED,
    COL_BTN_BG,
    COL_BTN_HOVER,
    COL_BTN_PRIMARY,
    COL_BTN_PRIMARY_HOVER,
    COL_BTN_DISABLED,
    COL_BTN_BORDER,
    COL_FOCUS_RING,
    COL_FOOTER_BG,
    COL_FOOTER_LINE,
    COL_LIST_SEL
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
    set_pal(0, 0, 0, 0);
    set_pal(COL_BG, 232, 234, 238);
    set_pal(COL_HEADER, 34, 40, 52);
    set_pal(COL_HEADER_LINE, 200, 56, 40);
    set_pal(COL_CARD_BG, 255, 255, 255);
    set_pal(COL_CARD_SHADOW, 176, 182, 192);
    set_pal(COL_CARD_HILITE, 245, 246, 248);
    set_pal(COL_TEXT_DARK, 28, 32, 40);
    set_pal(COL_TEXT_MUTED, 102, 108, 120);
    set_pal(COL_TEXT_WHITE, 252, 252, 252);
    set_pal(COL_ACCENT_GRAY, 132, 138, 150);
    set_pal(COL_ACCENT_GREEN, 20, 134, 68);
    set_pal(COL_ACCENT_RED, 192, 36, 36);
    set_pal(COL_BTN_BG, 236, 238, 242);
    set_pal(COL_BTN_HOVER, 218, 224, 234);
    set_pal(COL_BTN_PRIMARY, 28, 138, 72);
    set_pal(COL_BTN_PRIMARY_HOVER, 36, 162, 86);
    set_pal(COL_BTN_DISABLED, 216, 218, 222);
    set_pal(COL_BTN_BORDER, 152, 158, 170);
    set_pal(COL_FOCUS_RING, 36, 108, 220);
    set_pal(COL_FOOTER_BG, 220, 224, 230);
    set_pal(COL_FOOTER_LINE, 184, 190, 200);
    set_pal(COL_LIST_SEL, 44, 104, 196);
}

static void ui_fill(int x, int y, int w, int h, unsigned char col)
{
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = x + w > 640 ? 640 : x + w;
    int y1 = y + h > 480 ? 480 : y + h;
    int r;

    if (x0 >= x1 || y0 >= y1)
        return;
    for (r = y0; r < y1; ++r)
        memset(sdl_vga_framebuffer + r * 640 + x0, col, (size_t)(x1 - x0));
}

static void ui_rect(int x, int y, int w, int h, unsigned char col)
{
    ui_fill(x, y, w, 1, col);
    ui_fill(x, y + h - 1, w, 1, col);
    ui_fill(x, y, 1, h, col);
    ui_fill(x + w - 1, y, 1, h, col);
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
                    if (py < 0 || py >= 480)
                        continue;
                    for (sx = 0; sx < scale; ++sx) {
                        int px = x + bit * scale + sx;
                        if (px >= 0 && px < 640)
                            sdl_vga_framebuffer[py * 640 + px] = col;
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

static void ui_draw_card(int x, int y, int w, int h, unsigned char accent)
{
    ui_fill(x, y, w, h, COL_CARD_BG);
    ui_rect(x, y, w, h, COL_CARD_SHADOW);
    ui_fill(x + 1, y + 1, 5, h - 2, accent);
}

static void ui_draw_status_icon(int cx, int cy, int state, unsigned char col)
{
    int dy, dx;
    const int r = 10;
    for (dy = -r; dy <= r; ++dy) {
        for (dx = -r; dx <= r; ++dx) {
            int d2 = dx * dx + dy * dy;
            if (d2 <= r * r) {
                int px = cx + dx;
                int py = cy + dy;
                if (px >= 0 && px < 640 && py >= 0 && py < 480) {
                    if (state == 0 && d2 < (r - 2) * (r - 2))
                        sdl_vga_framebuffer[py * 640 + px] = COL_CARD_BG;
                    else
                        sdl_vga_framebuffer[py * 640 + px] = col;
                }
            }
        }
    }
    if (state == 1) {
        /* Checkmark */
        int i;
        for (i = 0; i < 4; ++i) {
            ui_fill(cx - 5 + i, cy + i, 2, 2, COL_TEXT_WHITE);
        }
        for (i = 0; i < 7; ++i) {
            ui_fill(cx - 2 + i, cy + 3 - i, 2, 2, COL_TEXT_WHITE);
        }
    } else if (state == 2) {
        /* Exclamation mark */
        ui_fill(cx - 1, cy - 6, 3, 8, COL_TEXT_WHITE);
        ui_fill(cx - 1, cy + 4, 3, 3, COL_TEXT_WHITE);
    }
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
    int tw, tx, ty;

    if (!b->enabled) {
        bg = COL_BTN_DISABLED;
        fg = COL_TEXT_MUTED;
    } else if (b->primary) {
        bg = (hovered || focused) ? COL_BTN_PRIMARY_HOVER : COL_BTN_PRIMARY;
        fg = COL_TEXT_WHITE;
    } else {
        bg = (hovered || focused) ? COL_BTN_HOVER : COL_BTN_BG;
        fg = COL_TEXT_DARK;
    }

    ui_fill(b->x, b->y, b->w, b->h, bg);
    ui_rect(b->x, b->y, b->w, b->h, focused ? COL_FOCUS_RING : COL_BTN_BORDER);
    if (focused)
        ui_rect(b->x + 1, b->y + 1, b->w - 2, b->h - 2, COL_FOCUS_RING);

    tw = (int)strlen(b->label) * 8;
    tx = b->x + (b->w - tw) / 2;
    ty = b->y + (b->h - 8) / 2;
    ui_text(tx, ty, b->label, fg, 1, b->primary ? 1 : 0);
}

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

/* -------------------------------------------------------------------------
 * In-window folder browser fallback (for consoles / gamepad / no native UI)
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
    int visible_rows = 14;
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
        if (need_reload) {
            DIR *d;
            struct dirent *ent;
            for (i = 0; i < count; ++i)
                free(entries[i]);
            count = 0;
            if (strcmp(cur_dir, "/") != 0)
                entries[count++] = strdup("..");
            d = opendir(cur_dir);
            if (d) {
                while ((ent = readdir(d)) != NULL && count < BROWSER_MAX_ENTRIES) {
                    char full[1280];
                    if (ent->d_name[0] == '.')
                        continue;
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

        /* Draw browser */
        ui_fill(0, 0, 640, 480, COL_BG);
        ui_fill(0, 0, 640, 52, COL_HEADER);
        ui_fill(0, 52, 640, 3, COL_HEADER_LINE);
        ui_text(24, 18, "SELECT DEATH RALLY DATA FOLDER", COL_TEXT_WHITE, 2, 0);

        ui_text_fit(24, 68, cur_dir, 592, COL_TEXT_DARK, 1, 1, 1);

        ui_fill(24, 88, 592, visible_rows * 22 + 8, COL_CARD_BG);
        ui_rect(24, 88, 592, visible_rows * 22 + 8, COL_CARD_SHADOW);

        if (sel < scroll)
            scroll = sel;
        if (sel >= scroll + visible_rows)
            scroll = sel - visible_rows + 1;

        for (i = 0; i < visible_rows && scroll + i < count; ++i) {
            int idx = scroll + i;
            int ry = 92 + i * 22;
            int is_sel = (idx == sel);
            char label[280];
            if (is_sel)
                ui_fill(26, ry, 588, 20, COL_LIST_SEL);
            snprintf(label, sizeof(label), "[DIR] %s", entries[idx]);
            ui_text_fit(34, ry + 6, label, 572,
                        is_sel ? COL_TEXT_WHITE : COL_TEXT_DARK, 1, is_sel, 0);
        }

        ui_fill(0, 420, 640, 60, COL_FOOTER_BG);
        ui_fill(0, 420, 640, 1, COL_FOOTER_LINE);
        ui_text(24, 434, "Up/Down: Move   Enter: Open folder", COL_TEXT_DARK, 1, 0);
        ui_text(24, 450, "Space: Use THIS folder   Esc: Cancel", COL_ACCENT_GREEN, 1, 1);

        platform_video_present();

        while (SDL_PollEvent(&ev)) {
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
                    result = 0;
                    goto done;
                } else if (sym == SDLK_UP && sel > 0) {
                    --sel;
                } else if (sym == SDLK_DOWN && sel + 1 < count) {
                    ++sel;
                } else if (sym == SDLK_SPACE) {
                    snprintf(out, out_size, "%s", cur_dir);
                    result = 1;
                    goto done;
                } else if ((sym == SDLK_RETURN || sym == SDLK_KP_ENTER) && count > 0) {
                    if (strcmp(entries[sel], "..") == 0) {
                        char *slash = strrchr(cur_dir, '/');
                        if (slash && slash != cur_dir)
                            *slash = '\0';
                        else
                            snprintf(cur_dir, sizeof(cur_dir), "/");
                    } else {
                        char next[1280];
                        if (strcmp(cur_dir, "/") == 0)
                            snprintf(next, sizeof(next), "/%s", entries[sel]);
                        else
                            snprintf(next, sizeof(next), "%s/%s", cur_dir, entries[sel]);
                        snprintf(cur_dir, sizeof(cur_dir), "%s", next);
                    }
                    need_reload = 1;
                }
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
 * Main setup screen loop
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
    int valid = 0;
    int focused = BTN_CHOOSE;
    int hovered = -1;
    int mx = -1, my = -1;
    UiButton btns[BTN_COUNT];
    SDL_Event ev;

    current_path[0] = '\0';
    status_error[0] = '\0';
    notice[0] = '\0';

    if (initial_notice && *initial_notice)
        snprintf(notice, sizeof(notice), "%s", initial_notice);

    if (initial_path && *initial_path) {
        snprintf(current_path, sizeof(current_path), "%s", initial_path);
        valid = platform_validate_data_dir(current_path, status_error, sizeof(status_error));
    }

    platform_video_set_mode(640, 480);
    init_setup_palette();
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);

    for (;;) {
        int state = valid ? 1 : (current_path[0] ? 2 : 0);
        unsigned char accent = (state == 1) ? COL_ACCENT_GREEN
                             : (state == 2) ? COL_ACCENT_RED
                                            : COL_ACCENT_GRAY;
        int card_y = notice[0] ? 156 : 140;
        int card_h = 136;
        int i;

        /* Button layout */
        btns[BTN_CHOOSE].x = 438;
        btns[BTN_CHOOSE].y = card_y + 22;
        btns[BTN_CHOOSE].w = 158;
        btns[BTN_CHOOSE].h = 34;
        btns[BTN_CHOOSE].label = current_path[0] ? "Change Folder..." : "Choose Folder...";
        btns[BTN_CHOOSE].enabled = 1;
        btns[BTN_CHOOSE].primary = 0;

        btns[BTN_CLEAR].x = 438;
        btns[BTN_CLEAR].y = card_y + 66;
        btns[BTN_CLEAR].w = 158;
        btns[BTN_CLEAR].h = 30;
        btns[BTN_CLEAR].label = "Clear";
        btns[BTN_CLEAR].enabled = (current_path[0] != '\0');
        btns[BTN_CLEAR].primary = 0;

        btns[BTN_PLAY].x = 412;
        btns[BTN_PLAY].y = 428;
        btns[BTN_PLAY].w = 104;
        btns[BTN_PLAY].h = 34;
        btns[BTN_PLAY].label = "Play";
        btns[BTN_PLAY].enabled = valid;
        btns[BTN_PLAY].primary = 1;

        btns[BTN_EXIT].x = 528;
        btns[BTN_EXIT].y = 428;
        btns[BTN_EXIT].w = 88;
        btns[BTN_EXIT].h = 34;
        btns[BTN_EXIT].label = "Exit";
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

        /* Background & header */
        ui_fill(0, 0, 640, 480, COL_BG);
        ui_fill(0, 0, 640, 56, COL_HEADER);
        ui_fill(0, 56, 640, 3, COL_HEADER_LINE);
        ui_text(24, 20, "WELCOME TO OPEN DEATH RALLY", COL_TEXT_WHITE, 2, 0);

        /* Intro or notice banner */
        if (notice[0]) {
            ui_draw_card(24, 76, 592, 62, COL_ACCENT_RED);
            ui_draw_status_icon(50, 107, 2, COL_ACCENT_RED);
            ui_text(74, 90, "Game data needs your attention", COL_ACCENT_RED, 1, 1);
            ui_text_fit(74, 108, notice, 526, COL_TEXT_DARK, 1, 0, 0);
        } else {
            ui_text(24, 78, "Show us where your original Death Rally files are installed.",
                    COL_TEXT_DARK, 1, 1);
            ui_text(24, 98, "Click Choose Folder, or drag & drop the game folder here.",
                    COL_TEXT_MUTED, 1, 0);
            ui_text(24, 114, "Both US and European versions are supported.",
                    COL_TEXT_MUTED, 1, 0);
        }

        /* Game data card */
        ui_draw_card(24, card_y, 592, card_h, accent);
        ui_draw_status_icon(50, card_y + 34, state, accent);
        ui_text(74, card_y + 22, "Death Rally (1996)", COL_TEXT_DARK, 1, 1);

        if (state == 1) {
            ui_text(74, card_y + 44, "Ready to play - all 14 data files found",
                    COL_ACCENT_GREEN, 1, 1);
        } else if (state == 2) {
            ui_text_fit(74, card_y + 44,
                        status_error[0] ? status_error : "Invalid Death Rally folder",
                        350, COL_ACCENT_RED, 1, 1, 0);
        } else {
            ui_text(74, card_y + 44, "Not selected yet", COL_TEXT_MUTED, 1, 0);
        }

        if (current_path[0]) {
            char friendly[1024];
            format_friendly_path(current_path, friendly, sizeof(friendly));
            ui_text_fit(74, card_y + 72, friendly, 350, COL_TEXT_DARK, 1, 0, 1);
        } else {
            ui_text_fit(74, card_y + 72,
                        "Folder containing MENU.BPA, ENGINE.BPA, TR0..TR9.BPA",
                        350, COL_TEXT_MUTED, 1, 0, 0);
        }

        ui_text(74, card_y + 102, "You can also pass --data <path> on the command line.",
                COL_TEXT_MUTED, 1, 0);

        /* Footer */
        ui_fill(0, 412, 640, 68, COL_FOOTER_BG);
        ui_fill(0, 412, 640, 1, COL_FOOTER_LINE);
        if (valid) {
            ui_text(24, 440, "Death Rally is ready to launch.", COL_ACCENT_GREEN, 1, 1);
        } else {
            ui_text(24, 440, "Select a valid Death Rally folder to play.",
                    COL_TEXT_MUTED, 1, 0);
        }

        for (i = 0; i < BTN_COUNT; ++i)
            ui_draw_button(&btns[i], focused == i, hovered == i);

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

int platform_ensure_data_dir(const char *cli_data_dir)
{
    char candidate[1024];
    char err[256];
    char notice[256];

    candidate[0] = '\0';
    err[0] = '\0';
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
}
