#include "glyphs.h"
#include "assets.h"
#include "drally.h"
#include "palette.h"
#include <stdio.h>
#include <string.h>

/* Find the closest static color index in normalized_menu_palette (6-bit VGA RGB 0..63),
 * skipping dynamic menu ramps (16..31 pulse, 64..95 car color, 176..182 shop ramp, 192..223 copper). */
static unsigned char find_menu_color(int r6, int g6, int b6)
{
    int i, best = 7;
    int best_dist = 0x7fffffff;

    for (i = 1; i < 256; ++i) {
        int r, g, b, dr, dg, db, dist;
        if ((i >= 16 && i <= 31) || (i >= 64 && i <= 95) ||
            (i >= 176 && i <= 182) || (i >= 192 && i <= 223))
            continue;
        r = (int)(((long long)normalized_menu_palette[i][0] * 100 + 32768) >> 16);
        g = (int)(((long long)normalized_menu_palette[i][1] * 100 + 32768) >> 16);
        b = (int)(((long long)normalized_menu_palette[i][2] * 100 + 32768) >> 16);
        dr = r - r6;
        dg = g - g6;
        db = b - b6;
        dist = dr * dr + dg * dg + db * db;
        if (dist < best_dist) {
            best_dist = dist;
            best = i;
        }
    }
    return (unsigned char)best;
}

static void put_px(int x, int y, unsigned char c)
{
    if (x >= 0 && x < 640 && y >= 0 && y < 480)
        menu_screen_buffer[y * 640 + x] = c;
}

/* 15x15 beveled circular button badge. */
static void draw_circle_badge(int x, int y, unsigned char fill,
                              unsigned char hi, unsigned char lo,
                              unsigned char rim)
{
    /* 15x15 circle layers (bit 14 = col 0, bit 0 = col 14, centered at col 7). */
    static const unsigned short outer[15] = {
        0x03E0, 0x0FF8, 0x1FFC, 0x3FFE, 0x3FFE, 0x7FFF, 0x7FFF,
        0x7FFF, 0x7FFF, 0x7FFF, 0x3FFE, 0x3FFE, 0x1FFC, 0x0FF8, 0x03E0
    };
    static const unsigned short ring[15] = {
        0x0000, 0x03E0, 0x0FF8, 0x1FFC, 0x1FFC, 0x3FFE, 0x3FFE,
        0x3FFE, 0x3FFE, 0x3FFE, 0x1FFC, 0x1FFC, 0x0FF8, 0x03E0, 0x0000
    };
    static const unsigned short inner[15] = {
        0x0000, 0x0000, 0x03E0, 0x0FF8, 0x0FF8, 0x1FFC, 0x1FFC,
        0x1FFC, 0x1FFC, 0x1FFC, 0x0FF8, 0x0FF8, 0x03E0, 0x0000, 0x0000
    };
    int row, col;

    for (row = 0; row < 15; ++row) {
        for (col = 0; col < 15; ++col) {
            unsigned short bit = (unsigned short)(1u << (14 - col));
            if (inner[row] & bit) {
                put_px(x + col, y + row, fill);
            } else if (ring[row] & bit) {
                /* Top-left highlight, bottom-right shadow */
                put_px(x + col, y + row, (row + col < 14) ? hi : lo);
            } else if (outer[row] & bit) {
                put_px(x + col, y + row, rim);
            }
        }
    }
}

/* 15px-tall beveled keycap pill badge. */
static void draw_pill_badge(int x, int y, int w, unsigned char fill,
                            unsigned char hi, unsigned char lo,
                            unsigned char rim)
{
    int row, col;

    for (row = 0; row < 15; ++row) {
        for (col = 0; col < w; ++col) {
            /* 2px rounded corner cutouts */
            int dy = (row < 7) ? row : (14 - row);
            int dx = (col < w / 2) ? col : (w - 1 - col);
            if ((dy == 0 && dx < 2) || (dy == 1 && dx < 1))
                continue;

            /* Outer 1px dark rim */
            if (dy == 0 || dx == 0 || (dy == 1 && dx == 1)) {
                put_px(x + col, y + row, rim);
            } else if (row == 1 || col == 1 || (row == 2 && col == 2)) {
                /* Top-left inner bevel highlight */
                put_px(x + col, y + row, hi);
            } else if (row == 13 || col == w - 2 || (row == 12 && col == w - 3)) {
                /* Bottom-right inner bevel shadow */
                put_px(x + col, y + row, lo);
            } else {
                put_px(x + col, y + row, fill);
            }
        }
    }
}

/* 15x15 pixel-art D-Pad cross with active direction highlights (bitmask: 1=U, 2=D, 4=L, 8=R). */
static void draw_dpad_badge(int x, int y, int active_mask,
                            unsigned char fill, unsigned char hi,
                            unsigned char lo, unsigned char rim,
                            unsigned char active_col, unsigned char dim_col)
{
    int row, col;

    for (row = 0; row < 15; ++row) {
        for (col = 0; col < 15; ++col) {
            int in_v = (col >= 4 && col <= 10);
            int in_h = (row >= 4 && row <= 10);
            if (!in_v && !in_h)
                continue;
            /* Outer dark rim */
            if (row == 0 || row == 14 || col == 0 || col == 14 ||
                (col == 4 && !in_h) || (col == 10 && !in_h) ||
                (row == 4 && !in_v) || (row == 10 && !in_v)) {
                put_px(x + col, y + row, rim);
            } else if (row == 1 || col == 1 ||
                       (row == 5 && (col < 5 || col > 9)) ||
                       (col == 5 && (row < 5 || row > 9))) {
                put_px(x + col, y + row, hi);
            } else if (row == 13 || col == 13 ||
                       (row == 9 && (col < 5 || col > 9)) ||
                       (col == 9 && (row < 5 || row > 9))) {
                put_px(x + col, y + row, lo);
            } else {
                put_px(x + col, y + row, fill);
            }
        }
    }

    /* Up arrow (centered at x+7, y+2..3) */
    {
        unsigned char c = (active_mask & 1) ? active_col : dim_col;
        put_px(x + 7, y + 2, c);
        put_px(x + 6, y + 3, c); put_px(x + 7, y + 3, c); put_px(x + 8, y + 3, c);
    }
    /* Down arrow (centered at x+7, y+11..12) */
    {
        unsigned char c = (active_mask & 2) ? active_col : dim_col;
        put_px(x + 6, y + 11, c); put_px(x + 7, y + 11, c); put_px(x + 8, y + 11, c);
        put_px(x + 7, y + 12, c);
    }
    /* Left arrow (centered at x+2..3, y+7) */
    {
        unsigned char c = (active_mask & 4) ? active_col : dim_col;
        put_px(x + 2, y + 7, c);
        put_px(x + 3, y + 6, c); put_px(x + 3, y + 7, c); put_px(x + 3, y + 8, c);
    }
    /* Right arrow (centered at x+11..12, y+7) */
    {
        unsigned char c = (active_mask & 8) ? active_col : dim_col;
        put_px(x + 11, y + 6, c); put_px(x + 11, y + 7, c); put_px(x + 11, y + 8, c);
        put_px(x + 12, y + 7, c);
    }
    /* Center dimple */
    put_px(x + 7, y + 7, lo);
}

/* 9x9 monochrome symbol bitmap (bit 8 = leftmost pixel), with optional 1px shadow. */
static void draw_icon_9x9(int x, int y, const unsigned short rows[9],
                          unsigned char color, unsigned char shadow, int use_shadow)
{
    int r, c;
    if (use_shadow) {
        for (r = 0; r < 9; ++r) {
            for (c = 0; c < 9; ++c) {
                if (rows[r] & (1u << (8 - c)))
                    put_px(x + c + 1, y + r + 1, shadow);
            }
        }
    }
    for (r = 0; r < 9; ++r) {
        for (c = 0; c < 9; ++c) {
            if (rows[r] & (1u << (8 - c)))
                put_px(x + c, y + r, color);
        }
    }
}

/* 7x7 monochrome symbol bitmap (bit 6 = leftmost pixel), with optional 1px shadow. */
static void draw_icon_7x7(int x, int y, const unsigned char rows[7],
                          unsigned char color, unsigned char shadow, int use_shadow)
{
    int r, c;
    if (use_shadow) {
        for (r = 0; r < 7; ++r) {
            for (c = 0; c < 7; ++c) {
                if (rows[r] & (1u << (6 - c)))
                    put_px(x + c + 1, y + r + 1, shadow);
            }
        }
    }
    for (r = 0; r < 7; ++r) {
        for (c = 0; c < 7; ++c) {
            if (rows[r] & (1u << (6 - c)))
                put_px(x + c, y + r, color);
        }
    }
}

/* Bold 9x9 PlayStation face symbols (2px strokes, padded cleanly inside 15x15 circle). */
static const unsigned short ICON_PS_CROSS[9] = {
    0x000, /* ......... */
    0x0C6, /* .##...##. */
    0x0EE, /* .###.###. */
    0x07C, /* ..#####.. */
    0x038, /* ...###... */
    0x07C, /* ..#####.. */
    0x0EE, /* .###.###. */
    0x0C6, /* .##...##. */
    0x000  /* ......... */
};
static const unsigned short ICON_PS_CIRCLE[9] = {
    0x000, /* ......... */
    0x07C, /* ..#####.. */
    0x0FE, /* .#######. */
    0x0C6, /* .##...##. */
    0x0C6, /* .##...##. */
    0x0C6, /* .##...##. */
    0x0FE, /* .#######. */
    0x07C, /* ..#####.. */
    0x000  /* ......... */
};
static const unsigned short ICON_PS_SQUARE[9] = {
    0x000, /* ......... */
    0x0FE, /* .#######. */
    0x0FE, /* .#######. */
    0x0C6, /* .##...##. */
    0x0C6, /* .##...##. */
    0x0C6, /* .##...##. */
    0x0FE, /* .#######. */
    0x0FE, /* .#######. */
    0x000  /* ......... */
};
static const unsigned short ICON_PS_TRIANGLE[9] = {
    0x000, /* ......... */
    0x010, /* ....#.... */
    0x038, /* ...###... */
    0x06C, /* ..##.##.. */
    0x044, /* ..#...#.. */
    0x0C6, /* .##...##. */
    0x0C6, /* .##...##. */
    0x0FE, /* .#######. */
    0x000  /* ......... */
};

/* Bold 7x7 face button letters & +/- symbols (centered in 15x15 at +4, +4). */
static const unsigned char ICON_A[7] = { 0x1C, 0x36, 0x63, 0x7F, 0x7F, 0x63, 0x63 };
static const unsigned char ICON_B[7] = { 0x7E, 0x63, 0x63, 0x7E, 0x63, 0x63, 0x7E };
static const unsigned char ICON_X[7] = { 0x63, 0x77, 0x3E, 0x1C, 0x3E, 0x77, 0x63 };
static const unsigned char ICON_Y[7] = { 0x63, 0x63, 0x36, 0x1C, 0x1C, 0x1C, 0x1C };
static const unsigned char ICON_PLUS[7]  = { 0x1C, 0x1C, 0x7F, 0x7F, 0x7F, 0x1C, 0x1C };
static const unsigned char ICON_MINUS[7] = { 0x00, 0x00, 0x7F, 0x7F, 0x7F, 0x00, 0x00 };

/* Compact 5x7 uppercase pixel font for keycap pills (fits cleanly inside 15px height). */
static int get_keycap_glyph(char ch, unsigned char out[7])
{
    static const unsigned char g_empty[7] = { 0, 0, 0, 0, 0, 0, 0 };
    static const unsigned char g_A[7] = { 0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 };
    static const unsigned char g_B[7] = { 0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E };
    static const unsigned char g_C[7] = { 0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E };
    static const unsigned char g_D[7] = { 0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C };
    static const unsigned char g_E[7] = { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F };
    static const unsigned char g_F[7] = { 0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10 };
    static const unsigned char g_G[7] = { 0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F };
    static const unsigned char g_H[7] = { 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11 };
    static const unsigned char g_I[7] = { 0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E };
    static const unsigned char g_J[7] = { 0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0C };
    static const unsigned char g_K[7] = { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 };
    static const unsigned char g_L[7] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F };
    static const unsigned char g_M[7] = { 0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11 };
    static const unsigned char g_N[7] = { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 };
    static const unsigned char g_O[7] = { 0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E };
    static const unsigned char g_P[7] = { 0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10 };
    static const unsigned char g_Q[7] = { 0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D };
    static const unsigned char g_R[7] = { 0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11 };
    static const unsigned char g_S[7] = { 0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E };
    static const unsigned char g_T[7] = { 0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 };
    static const unsigned char g_U[7] = { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E };
    static const unsigned char g_V[7] = { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04 };
    static const unsigned char g_W[7] = { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11 };
    static const unsigned char g_X[7] = { 0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11 };
    static const unsigned char g_Y[7] = { 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04 };
    static const unsigned char g_Z[7] = { 0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F };
    static const unsigned char g_1[7] = { 0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E };
    static const unsigned char g_2[7] = { 0x0E, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1F };
    static const unsigned char g_slash[7] = { 0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10 };
    static const unsigned char g_dash[7]  = { 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00 };
    static const unsigned char g_plus[7]  = { 0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00 };
    const unsigned char *src = g_empty;

    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');

    switch (ch) {
    case 'A': src = g_A; break; case 'B': src = g_B; break;
    case 'C': src = g_C; break; case 'D': src = g_D; break;
    case 'E': src = g_E; break; case 'F': src = g_F; break;
    case 'G': src = g_G; break; case 'H': src = g_H; break;
    case 'I': src = g_I; break; case 'J': src = g_J; break;
    case 'K': src = g_K; break; case 'L': src = g_L; break;
    case 'M': src = g_M; break; case 'N': src = g_N; break;
    case 'O': src = g_O; break; case 'P': src = g_P; break;
    case 'Q': src = g_Q; break; case 'R': src = g_R; break;
    case 'S': src = g_S; break; case 'T': src = g_T; break;
    case 'U': src = g_U; break; case 'V': src = g_V; break;
    case 'W': src = g_W; break; case 'X': src = g_X; break;
    case 'Y': src = g_Y; break; case 'Z': src = g_Z; break;
    case '1': src = g_1; break; case '2': src = g_2; break;
    case '/': src = g_slash; break;
    case '-': src = g_dash; break; case '+': src = g_plus; break;
    case ' ': memcpy(out, g_empty, 7); return 3;
    default:  memcpy(out, g_empty, 7); return 4;
    }
    memcpy(out, src, 7);
    return (ch == 'I' || ch == '1') ? 4 : 5;
}

static int measure_keycap_text(const char *s)
{
    unsigned char tmp[7];
    int w = 0;
    while (*s) {
        w += get_keycap_glyph(*s++, tmp);
        if (*s)
            w += 1;
    }
    return w;
}

static void draw_keycap_text(int x, int y, const char *s,
                             unsigned char color, unsigned char shadow)
{
    int cx = x;
    while (*s) {
        unsigned char rows[7];
        int gw = get_keycap_glyph(*s++, rows);
        int shift = (gw == 4) ? 1 : 0;
        int r, c;
        for (r = 0; r < 7; ++r) {
            for (c = 0; c < gw; ++c) {
                if (rows[r] & (1u << (4 - (c + shift))))
                    put_px(cx + c + 1, y + r + 1, shadow);
            }
        }
        for (r = 0; r < 7; ++r) {
            for (c = 0; c < gw; ++c) {
                if (rows[r] & (1u << (4 - (c + shift))))
                    put_px(cx + c, y + r, color);
            }
        }
        cx += gw + 1;
    }
}

static int measure_font_text(const char *widths, const char *s)
{
    int w = 0;
    while (*s) {
        unsigned char ch = (unsigned char)*s++;
        if (ch == 250)
            w += 1;
        else if (ch >= GLYPH_TOKEN_BASE && ch <= GLYPH_TOKEN_MAX)
            w += 15;
        else if (ch >= 32)
            w += (unsigned char)widths[ch - 30];
    }
    return w;
}

static int measure_small_text(const char *s)
{
    return measure_font_text(notice_font_widths, s);
}

#if defined(__vita__) || defined(__PSP__)
#define PS_LB_LABEL "L"
#define PS_RB_LABEL "R"
#else
#define PS_LB_LABEL "L1"
#define PS_RB_LABEL "R1"
#endif

const char *input_glyph_label(InputAction action)
{
    PlatformInputMethod method = platform_input_get_last_method();
    PlatformGamepadType pad = platform_input_get_gamepad_type();

    if (method == PLATFORM_INPUT_KEYBOARD) {
        switch (action) {
        case INPUT_ACTION_CONFIRM: return "Enter";
        case INPUT_ACTION_BACK:    return "Esc";
        case INPUT_ACTION_EDIT:    return "Type";
        case INPUT_ACTION_ALT:     return "Space";
        case INPUT_ACTION_START:   return "Enter";
        case INPUT_ACTION_INFO:    return "F1";
        case INPUT_ACTION_PAUSE:   return "Esc";
        case INPUT_ACTION_NAV:        return "Arrows";
        case INPUT_ACTION_NAV_UD:     return "Up/Down";
        case INPUT_ACTION_NAV_LR:     return "Left/Right";
        case INPUT_ACTION_DPAD_UP:    return "Up";
        case INPUT_ACTION_DPAD_DOWN:  return "Down";
        case INPUT_ACTION_DPAD_LEFT:  return "Left";
        case INPUT_ACTION_DPAD_RIGHT: return "Right";
        case INPUT_ACTION_LB:         return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? PS_LB_LABEL : (pad == PLATFORM_GAMEPAD_NINTENDO ? "L" : "LB");
        case INPUT_ACTION_RB:         return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? PS_RB_LABEL : (pad == PLATFORM_GAMEPAD_NINTENDO ? "R" : "RB");
        case INPUT_ACTION_LT:         return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "L2" : (pad == PLATFORM_GAMEPAD_NINTENDO ? "ZL" : "LT");
        case INPUT_ACTION_RT:         return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "R2" : (pad == PLATFORM_GAMEPAD_NINTENDO ? "ZR" : "RT");
        case INPUT_ACTION_ANY:        return "any key";
        }
        return "key";
    }

    if (pad == PLATFORM_GAMEPAD_PLAYSTATION) {
        switch (action) {
        case INPUT_ACTION_CONFIRM:    return "Cross";
        case INPUT_ACTION_BACK:       return "Circle";
        case INPUT_ACTION_EDIT:       return "Square";
        case INPUT_ACTION_ALT:        return "Triangle";
#if defined(__vita__) || defined(__PSP__)
        case INPUT_ACTION_START:      return "Start";
        case INPUT_ACTION_INFO:       return "Select";
        case INPUT_ACTION_PAUSE:      return "Start";
#else
        case INPUT_ACTION_START:      return "Options";
        case INPUT_ACTION_INFO:       return "Share";
        case INPUT_ACTION_PAUSE:      return "Options";
#endif
        case INPUT_ACTION_NAV:        return "D-Pad";
        case INPUT_ACTION_NAV_UD:     return "D-Pad";
        case INPUT_ACTION_NAV_LR:     return "D-Pad";
        case INPUT_ACTION_DPAD_UP:    return "D-Pad Up";
        case INPUT_ACTION_DPAD_DOWN:  return "D-Pad Down";
        case INPUT_ACTION_DPAD_LEFT:  return "D-Pad Left";
        case INPUT_ACTION_DPAD_RIGHT: return "D-Pad Right";
        case INPUT_ACTION_LB:         return PS_LB_LABEL;
        case INPUT_ACTION_RB:         return PS_RB_LABEL;
        case INPUT_ACTION_LT:         return "L2";
        case INPUT_ACTION_RT:         return "R2";
        case INPUT_ACTION_ANY:        return "any button";
        }
    } else if (pad == PLATFORM_GAMEPAD_NINTENDO) {
        switch (action) {
        case INPUT_ACTION_CONFIRM:    return "A";
        case INPUT_ACTION_BACK:       return "B";
        case INPUT_ACTION_EDIT:       return "X";
        case INPUT_ACTION_ALT:        return "Y";
        case INPUT_ACTION_START:      return "+";
        case INPUT_ACTION_INFO:       return "-";
        case INPUT_ACTION_PAUSE:      return "+";
        case INPUT_ACTION_NAV:        return "D-Pad";
        case INPUT_ACTION_NAV_UD:     return "D-Pad";
        case INPUT_ACTION_NAV_LR:     return "D-Pad";
        case INPUT_ACTION_DPAD_UP:    return "D-Pad Up";
        case INPUT_ACTION_DPAD_DOWN:  return "D-Pad Down";
        case INPUT_ACTION_DPAD_LEFT:  return "D-Pad Left";
        case INPUT_ACTION_DPAD_RIGHT: return "D-Pad Right";
        case INPUT_ACTION_LB:         return "L";
        case INPUT_ACTION_RB:         return "R";
        case INPUT_ACTION_LT:         return "ZL";
        case INPUT_ACTION_RT:         return "ZR";
        case INPUT_ACTION_ANY:        return "any button";
        }
    } else {
        switch (action) {
        case INPUT_ACTION_CONFIRM:    return "A";
        case INPUT_ACTION_BACK:       return "B";
        case INPUT_ACTION_EDIT:       return "X";
        case INPUT_ACTION_ALT:        return "Y";
        case INPUT_ACTION_START:      return "Start";
        case INPUT_ACTION_INFO:       return "Back";
        case INPUT_ACTION_PAUSE:      return "Start";
        case INPUT_ACTION_NAV:        return "D-Pad";
        case INPUT_ACTION_NAV_UD:     return "D-Pad";
        case INPUT_ACTION_NAV_LR:     return "D-Pad";
        case INPUT_ACTION_DPAD_UP:    return "D-Pad Up";
        case INPUT_ACTION_DPAD_DOWN:  return "D-Pad Down";
        case INPUT_ACTION_DPAD_LEFT:  return "D-Pad Left";
        case INPUT_ACTION_DPAD_RIGHT: return "D-Pad Right";
        case INPUT_ACTION_LB:         return "LB";
        case INPUT_ACTION_RB:         return "RB";
        case INPUT_ACTION_LT:         return "LT";
        case INPUT_ACTION_RT:         return "RT";
        case INPUT_ACTION_ANY:        return "any button";
        }
    }
    return "button";
}

const char *input_glyph_short_label(InputAction action)
{
    PlatformInputMethod method = platform_input_get_last_method();
    PlatformGamepadType pad = platform_input_get_gamepad_type();

    if (method == PLATFORM_INPUT_KEYBOARD) {
        switch (action) {
        case INPUT_ACTION_CONFIRM:    return "ENTER";
        case INPUT_ACTION_BACK:       return "ESC";
        case INPUT_ACTION_EDIT:       return "KEY";
        case INPUT_ACTION_ALT:        return "SPACE";
        case INPUT_ACTION_START:      return "ENTER";
        case INPUT_ACTION_INFO:       return "F1";
        case INPUT_ACTION_PAUSE:   return "ESC";
        case INPUT_ACTION_NAV:        return "ARROWS";
        case INPUT_ACTION_NAV_UD:     return "UP/DN";
        case INPUT_ACTION_NAV_LR:     return "L/R";
        case INPUT_ACTION_DPAD_UP:    return "UP";
        case INPUT_ACTION_DPAD_DOWN:  return "DOWN";
        case INPUT_ACTION_DPAD_LEFT:  return "LEFT";
        case INPUT_ACTION_DPAD_RIGHT: return "RIGHT";
        case INPUT_ACTION_LB:         return "LB";
        case INPUT_ACTION_RB:         return "RB";
        case INPUT_ACTION_LT:         return "LT";
        case INPUT_ACTION_RT:         return "RT";
        case INPUT_ACTION_ANY:        return "ANY KEY";
        }
    } else if (pad == PLATFORM_GAMEPAD_PLAYSTATION) {
        switch (action) {
        case INPUT_ACTION_CONFIRM:    return "CROSS";
        case INPUT_ACTION_BACK:       return "CIRCLE";
        case INPUT_ACTION_EDIT:       return "SQUARE";
        case INPUT_ACTION_ALT:        return "TRIANGLE";
#if defined(__vita__) || defined(__PSP__)
        case INPUT_ACTION_START:      return "START";
        case INPUT_ACTION_INFO:       return "SELECT";
        case INPUT_ACTION_PAUSE:      return "START";
#else
        case INPUT_ACTION_START:      return "OPT";
        case INPUT_ACTION_INFO:       return "SHARE";
        case INPUT_ACTION_PAUSE:      return "OPT";
#endif
        case INPUT_ACTION_NAV:        return "D-PAD";
        case INPUT_ACTION_NAV_UD:     return "D-PAD";
        case INPUT_ACTION_NAV_LR:     return "D-PAD";
        case INPUT_ACTION_DPAD_UP:    return "UP";
        case INPUT_ACTION_DPAD_DOWN:  return "DOWN";
        case INPUT_ACTION_DPAD_LEFT:  return "LEFT";
        case INPUT_ACTION_DPAD_RIGHT: return "RIGHT";
        case INPUT_ACTION_LB:         return PS_LB_LABEL;
        case INPUT_ACTION_RB:         return PS_RB_LABEL;
        case INPUT_ACTION_LT:         return "L2";
        case INPUT_ACTION_RT:         return "R2";
        case INPUT_ACTION_ANY:        return "BUTTON";
        }
    } else if (pad == PLATFORM_GAMEPAD_NINTENDO) {
        switch (action) {
        case INPUT_ACTION_CONFIRM:    return "A";
        case INPUT_ACTION_BACK:       return "B";
        case INPUT_ACTION_EDIT:       return "X";
        case INPUT_ACTION_ALT:        return "Y";
        case INPUT_ACTION_START:      return "+";
        case INPUT_ACTION_INFO:       return "-";
        case INPUT_ACTION_PAUSE:      return "+";
        case INPUT_ACTION_NAV:        return "D-PAD";
        case INPUT_ACTION_NAV_UD:     return "D-PAD";
        case INPUT_ACTION_NAV_LR:     return "D-PAD";
        case INPUT_ACTION_DPAD_UP:    return "UP";
        case INPUT_ACTION_DPAD_DOWN:  return "DOWN";
        case INPUT_ACTION_DPAD_LEFT:  return "LEFT";
        case INPUT_ACTION_DPAD_RIGHT: return "RIGHT";
        case INPUT_ACTION_LB:         return "L";
        case INPUT_ACTION_RB:         return "R";
        case INPUT_ACTION_LT:         return "ZL";
        case INPUT_ACTION_RT:         return "ZR";
        case INPUT_ACTION_ANY:        return "BUTTON";
        }
    } else {
        switch (action) {
        case INPUT_ACTION_CONFIRM:    return "A";
        case INPUT_ACTION_BACK:       return "B";
        case INPUT_ACTION_EDIT:       return "X";
        case INPUT_ACTION_ALT:        return "Y";
        case INPUT_ACTION_START:      return "START";
        case INPUT_ACTION_INFO:       return "BACK";
        case INPUT_ACTION_PAUSE:      return "START";
        case INPUT_ACTION_NAV:        return "D-PAD";
        case INPUT_ACTION_NAV_UD:     return "D-PAD";
        case INPUT_ACTION_NAV_LR:     return "D-PAD";
        case INPUT_ACTION_DPAD_UP:    return "UP";
        case INPUT_ACTION_DPAD_DOWN:  return "DOWN";
        case INPUT_ACTION_DPAD_LEFT:  return "LEFT";
        case INPUT_ACTION_DPAD_RIGHT: return "RIGHT";
        case INPUT_ACTION_LB:         return "LB";
        case INPUT_ACTION_RB:         return "RB";
        case INPUT_ACTION_LT:         return "LT";
        case INPUT_ACTION_RT:         return "RT";
        case INPUT_ACTION_ANY:        return "BUTTON";
        }
    }
    return "BTN";
}

const char *input_inline_glyph(InputAction action, const char *kbd_text)
{
    static const char *const tokens[18] = {
        GLYPH_TOK_CONFIRM, GLYPH_TOK_BACK, GLYPH_TOK_EDIT, GLYPH_TOK_ALT,
        GLYPH_TOK_START, GLYPH_TOK_INFO, GLYPH_TOK_PAUSE,
        GLYPH_TOK_NAV, GLYPH_TOK_NAV_UD, GLYPH_TOK_NAV_LR,
        GLYPH_TOK_DPAD_UP, GLYPH_TOK_DPAD_DOWN,
        GLYPH_TOK_DPAD_LEFT, GLYPH_TOK_DPAD_RIGHT,
        GLYPH_TOK_LB, GLYPH_TOK_RB, GLYPH_TOK_LT, GLYPH_TOK_RT
    };

    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD &&
        (int)action >= 0 && (int)action < 18)
        return tokens[(int)action];
    return kbd_text ? kbd_text : input_glyph_label(action);
}

int draw_input_glyph_inline(int x, int y, InputAction action)
{
    PlatformGamepadType pad = platform_input_get_gamepad_type();
    unsigned char col_rim    = find_menu_color(3, 3, 4);
    unsigned char col_bg     = find_menu_color(13, 13, 16);
    unsigned char col_hi     = find_menu_color(44, 44, 48);
    unsigned char col_lo     = find_menu_color(20, 20, 24);
    unsigned char col_dim    = find_menu_color(26, 26, 30);
    unsigned char col_white  = find_menu_color(63, 63, 63);
    unsigned char col_green  = find_menu_color(0, 58, 0);
    unsigned char col_red    = find_menu_color(58, 12, 8);
    unsigned char col_blue   = find_menu_color(34, 54, 63);
    unsigned char col_xb_blu = find_menu_color(12, 40, 62);
    unsigned char col_yellow = find_menu_color(60, 50, 12);
    unsigned char col_pink   = find_menu_color(62, 32, 46);

    if (action == INPUT_ACTION_NAV || action == INPUT_ACTION_NAV_UD ||
        action == INPUT_ACTION_NAV_LR || action == INPUT_ACTION_DPAD_UP ||
        action == INPUT_ACTION_DPAD_DOWN || action == INPUT_ACTION_DPAD_LEFT ||
        action == INPUT_ACTION_DPAD_RIGHT) {
        int mask = 0;
        switch (action) {
        case INPUT_ACTION_NAV:        mask = 15; break;
        case INPUT_ACTION_NAV_UD:     mask = 3;  break;
        case INPUT_ACTION_NAV_LR:     mask = 12; break;
        case INPUT_ACTION_DPAD_UP:    mask = 1;  break;
        case INPUT_ACTION_DPAD_DOWN:  mask = 2;  break;
        case INPUT_ACTION_DPAD_LEFT:  mask = 4;  break;
        case INPUT_ACTION_DPAD_RIGHT: mask = 8;  break;
        default: break;
        }
        draw_dpad_badge(x, y, mask, col_bg, col_hi, col_lo, col_rim, col_white, col_dim);
        return 15;
    }

    if (1) {

        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) {
            switch (action) {
            case INPUT_ACTION_CONFIRM:
                draw_circle_badge(x, y, col_bg, col_hi, col_lo, col_rim);
                draw_icon_9x9(x + 3, y + 3, ICON_PS_CROSS, col_blue, col_rim, 0);
                return 15;
            case INPUT_ACTION_BACK:
                draw_circle_badge(x, y, col_bg, col_hi, col_lo, col_rim);
                draw_icon_9x9(x + 3, y + 3, ICON_PS_CIRCLE, col_red, col_rim, 0);
                return 15;
            case INPUT_ACTION_EDIT:
                draw_circle_badge(x, y, col_bg, col_hi, col_lo, col_rim);
                draw_icon_9x9(x + 3, y + 3, ICON_PS_SQUARE, col_pink, col_rim, 0);
                return 15;
            case INPUT_ACTION_ALT:
                draw_circle_badge(x, y, col_bg, col_hi, col_lo, col_rim);
                draw_icon_9x9(x + 3, y + 3, ICON_PS_TRIANGLE, col_green, col_rim, 0);
                return 15;
            default:
                break;
            }
        } else if (pad == PLATFORM_GAMEPAD_NINTENDO) {
            switch (action) {
            case INPUT_ACTION_CONFIRM:
                draw_circle_badge(x, y, col_bg, col_white, col_hi, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_A, col_white, col_rim, 1);
                return 15;
            case INPUT_ACTION_BACK:
                draw_circle_badge(x, y, col_bg, col_white, col_hi, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_B, col_white, col_rim, 1);
                return 15;
            case INPUT_ACTION_EDIT:
                draw_circle_badge(x, y, col_bg, col_white, col_hi, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_X, col_white, col_rim, 1);
                return 15;
            case INPUT_ACTION_ALT:
                draw_circle_badge(x, y, col_bg, col_white, col_hi, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_Y, col_white, col_rim, 1);
                return 15;
            case INPUT_ACTION_START:
            case INPUT_ACTION_PAUSE:
                draw_circle_badge(x, y, col_bg, col_hi, col_lo, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_PLUS, col_white, col_rim, 0);
                return 15;
            case INPUT_ACTION_INFO:
                draw_circle_badge(x, y, col_bg, col_hi, col_lo, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_MINUS, col_white, col_rim, 0);
                return 15;
            default:
                break;
            }
        } else {
            /* Xbox / generic */
            switch (action) {
            case INPUT_ACTION_CONFIRM:
                draw_circle_badge(x, y, col_green, col_white, col_lo, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_A, col_white, col_rim, 1);
                return 15;
            case INPUT_ACTION_BACK:
                draw_circle_badge(x, y, col_red, col_white, col_lo, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_B, col_white, col_rim, 1);
                return 15;
            case INPUT_ACTION_EDIT:
                draw_circle_badge(x, y, col_xb_blu, col_white, col_lo, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_X, col_white, col_rim, 1);
                return 15;
            case INPUT_ACTION_ALT:
                draw_circle_badge(x, y, col_yellow, col_white, col_lo, col_rim);
                draw_icon_7x7(x + 4, y + 4, ICON_Y, col_rim, col_rim, 0);
                return 15;
            default:
                break;
            }
        }
    }

    /* Pill keycap fallback (keyboard keys, Start/Options/Back/Share). */
    {
        const char *lbl = input_glyph_label(action);
        int tw = measure_keycap_text(lbl);
        int pw = tw + 12;
        if (pw < 20)
            pw = 20;
        draw_pill_badge(x, y, pw, col_bg, col_hi, col_lo, col_rim);
        draw_keycap_text(x + (pw - tw) / 2, y + 4, lbl, col_white, col_rim);
        return pw;
    }
}

int draw_input_glyph(int x, int y, InputAction action)
{
    int w;
    if (platform_input_get_last_method() == PLATFORM_INPUT_KEYBOARD) {
        unsigned char col_rim   = find_menu_color(3, 3, 4);
        unsigned char col_bg    = find_menu_color(13, 13, 16);
        unsigned char col_hi    = find_menu_color(44, 44, 48);
        unsigned char col_lo    = find_menu_color(20, 20, 24);
        unsigned char col_white = find_menu_color(63, 63, 63);
        const char *lbl = input_glyph_label(action);
        int tw = measure_keycap_text(lbl);
        int pw = tw + 12;
        if (pw < 20)
            pw = 20;
        draw_pill_badge(x, y, pw, col_bg, col_hi, col_lo, col_rim);
        draw_keycap_text(x + (pw - tw) / 2, y + 4, lbl, col_white, col_rim);
        return pw + 5;
    }
    w = draw_input_glyph_inline(x, y, action);
    return w + ((w <= 15) ? 4 : 5);
}

void draw_input_hint_bar(int x, int y, int clear_w, const InputHintItem *items, int count)
{
    int i, cur_x = x;

    if (clear_w > 0) {
        int row;
        for (row = 0; row < 16; ++row) {
            if (y + row >= 0 && y + row < 480)
                memset(menu_screen_buffer + (y + row) * 640 + x, 196, (size_t)clear_w);
        }
    }

    for (i = 0; i < count; ++i) {
        cur_x += draw_input_glyph(cur_x, y, items[i].action);
        if (items[i].label && items[i].label[0]) {
            draw_bitmap_text(small_font_yellow, notice_font_widths, items[i].label,
                             (y - 1) * 640 + cur_x);
            cur_x += measure_small_text(items[i].label) + 14;
        }
    }
}

static const char k_orig_menu_nav_hint[] =
    "Use arrow keys to change selection and press enter to confirm.";

/* Pad a bottom-panel hint string with spaces + 1px spacers (0xFA) so its
 * horizontal center matches the original keyboard nav hint line. */
static void format_centered_nav_hint(char *dst, int dst_size, const char *text)
{
    int ref_w = measure_small_text(k_orig_menu_nav_hint);
    int text_w = measure_small_text(text);
    int pad_px = (ref_w - text_w) / 2;
    int space_w = (unsigned char)notice_font_widths[' ' - 30];
    int pos = 0;

    if (dst_size <= 0)
        return;
    if (space_w <= 0)
        space_w = 10;
    if (pad_px > 0) {
        int spaces = pad_px / space_w;
        int fine = pad_px % space_w;
        while (spaces-- > 0 && pos < dst_size - 1)
            dst[pos++] = ' ';
        while (fine-- > 0 && pos < dst_size - 1)
            dst[pos++] = (char)250;
    }
    snprintf(dst + pos, (size_t)(dst_size - pos), "%s", text);
}

void format_menu_nav_hint(char *dst, int dst_size)
{
    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        format_centered_nav_hint(
            dst, dst_size,
            "Use " GLYPH_TOK_NAV " to change selection and press " GLYPH_TOK_CONFIRM " to confirm.");
    } else {
        snprintf(dst, (size_t)dst_size, "%s", k_orig_menu_nav_hint);
    }
}

void sync_menu_nav_hints(void)
{
    int i;
    char updated[150];

    format_menu_nav_hint(updated, sizeof(updated));
    for (i = 0; i < 22; ++i) {
        if (strstr(menu_text[i], "to change selection") != NULL)
            strcpy(menu_text[i], updated);
    }
}

void format_newgame_nav_hint(char *dst, int dst_size)
{
    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        format_centered_nav_hint(
            dst, dst_size,
            GLYPH_TOK_EDIT " Name    " GLYPH_TOK_NAV_UD " Driver    "
            GLYPH_TOK_NAV_LR " Color    " GLYPH_TOK_CONFIRM " OK    " GLYPH_TOK_BACK " Back");
    } else {
        snprintf(dst, (size_t)dst_size, "%s", k_orig_menu_nav_hint);
    }
}

void format_press_any_prompt_with_widths(char *dst, int dst_size, const char *suffix,
                                         const char *widths)
{
    const char *suf = suffix ? suffix : "";

    if (dst_size <= 0)
        return;

    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        int ref_w = measure_font_text(widths, "any key");
        int pad_px = (ref_w - 15) / 2;
        int space_w = (unsigned char)widths[' ' - 30];
        int pos = 0;

        if (space_w <= 0)
            space_w = 10;
        if (pad_px > 0) {
            int spaces = pad_px / space_w;
            int fine = pad_px % space_w;
            while (spaces-- > 0 && pos < dst_size - 1)
                dst[pos++] = ' ';
            while (fine-- > 0 && pos < dst_size - 1)
                dst[pos++] = (char)250;
        }
        snprintf(dst + pos, (size_t)(dst_size - pos), "Press " GLYPH_TOK_CONFIRM "%s", suf);
    } else {
        snprintf(dst, (size_t)dst_size, "Press any key%s", suf);
    }
}

void format_press_any_prompt(char *dst, int dst_size, const char *suffix)
{
    format_press_any_prompt_with_widths(dst, dst_size, suffix, notice_font_widths);
}

int read_continue_input(void)
{
    unsigned char k = read_key();
    if (!k)
        return 0;
    if (platform_input_get_last_method() == PLATFORM_INPUT_GAMEPAD) {
        /* Only A/Cross (synthesized as 0x1c / KEY_ENTER) advances continue prompts. */
        return (k == 0x1c) ? k : 0;
    }
    return k;
}

void format_press_action_prompt(char *dst, int dst_size, const char *prefix,
                                InputAction action, const char *kbd_text,
                                const char *suffix)
{
    snprintf(dst, (size_t)dst_size, "%s%s%s",
             prefix ? prefix : "",
             input_inline_glyph(action, kbd_text),
             suffix ? suffix : "");
}

/* ============================================================================
 * Compact 7px-tall controller glyphs for 320x200 race overlays & F1 info screen
 * ============================================================================ */

static unsigned char find_pal_color(const unsigned char *pal, int r, int g, int b)
{
    int i, best = 1;
    int best_dist = 0x7fffffff;

    for (i = 1; i < 256; ++i) {
        int dr = (int)pal[i * 3 + 0] - r;
        int dg = (int)pal[i * 3 + 1] - g;
        int db = (int)pal[i * 3 + 2] - b;
        int dist = dr * dr + dg * dg + db * db;
        if (dist < best_dist) {
            best_dist = dist;
            best = i;
        }
    }
    return (unsigned char)best;
}

static void put_race_px(unsigned char *buf, int stride, int buf_h,
                        int x, int y, unsigned char col)
{
    if (x >= 0 && x < stride && y >= 0 && y < buf_h)
        buf[y * stride + x] = col;
}

/* 7x7 circular badge (bit 6 = leftmost pixel). */
static const unsigned char RACE_CIRCLE_OUTER[7] = {
    0x1C, 0x3E, 0x7F, 0x7F, 0x7F, 0x3E, 0x1C
};
static const unsigned char RACE_CIRCLE_INNER[7] = {
    0x00, 0x1C, 0x3E, 0x3E, 0x3E, 0x1C, 0x00
};

static void draw_race_circle(unsigned char *buf, int stride, int buf_h,
                             int x, int y, unsigned char fill, unsigned char rim)
{
    int r, c;
    for (r = 0; r < 7; ++r) {
        for (c = 0; c < 7; ++c) {
            unsigned char bit = (unsigned char)(1u << (6 - c));
            if (!(RACE_CIRCLE_OUTER[r] & bit))
                continue;
            put_race_px(buf, stride, buf_h, x + c, y + r,
                        (RACE_CIRCLE_INNER[r] & bit) ? fill : rim);
        }
    }
}

/* 5x5 PlayStation / Nintendo symbols inside 7x7 circle (drawn at x+1, y+1). */
static const unsigned char RACE_PS_CROSS[5] = {
    0x11, 0x0A, 0x04, 0x0A, 0x11
};
static const unsigned char RACE_PS_CIRCLE[5] = {
    0x0E, 0x11, 0x11, 0x11, 0x0E
};
static const unsigned char RACE_PS_SQUARE[5] = {
    0x1F, 0x11, 0x11, 0x11, 0x1F
};
static const unsigned char RACE_PS_TRIANGLE[5] = {
    0x04, 0x0A, 0x0A, 0x11, 0x1F
};
static const unsigned char RACE_PLUS[5] = {
    0x04, 0x04, 0x1F, 0x04, 0x04
};
static const unsigned char RACE_MINUS[5] = {
    0x00, 0x00, 0x1F, 0x00, 0x00
};

/* 3x5 mini letters for 7x7 face badges (centered at x+2, y+1) & mini pills. */
static const unsigned char *race_mini_char(char ch)
{
    static const unsigned char m_A[5] = { 0x2, 0x5, 0x7, 0x5, 0x5 };
    static const unsigned char m_B[5] = { 0x6, 0x5, 0x6, 0x5, 0x6 };
    static const unsigned char m_C[5] = { 0x3, 0x4, 0x4, 0x4, 0x3 };
    static const unsigned char m_E[5] = { 0x7, 0x4, 0x6, 0x4, 0x7 };
    static const unsigned char m_H[5] = { 0x5, 0x5, 0x7, 0x5, 0x5 };
    static const unsigned char m_K[5] = { 0x5, 0x6, 0x4, 0x6, 0x5 };
    static const unsigned char m_L[5] = { 0x4, 0x4, 0x4, 0x4, 0x7 };
    static const unsigned char m_O[5] = { 0x2, 0x5, 0x5, 0x5, 0x2 };
    static const unsigned char m_P[5] = { 0x6, 0x5, 0x6, 0x4, 0x4 };
    static const unsigned char m_R[5] = { 0x6, 0x5, 0x6, 0x5, 0x5 };
    static const unsigned char m_S[5] = { 0x3, 0x4, 0x2, 0x1, 0x6 };
    static const unsigned char m_T[5] = { 0x7, 0x2, 0x2, 0x2, 0x2 };
    static const unsigned char m_X[5] = { 0x5, 0x5, 0x2, 0x5, 0x5 };
    static const unsigned char m_Y[5] = { 0x5, 0x5, 0x2, 0x2, 0x2 };
    static const unsigned char m_Z[5] = { 0x7, 0x1, 0x2, 0x4, 0x7 };
    static const unsigned char m_1[5] = { 0x2, 0x6, 0x2, 0x2, 0x7 };
    static const unsigned char m_2[5] = { 0x6, 0x1, 0x2, 0x4, 0x7 };
    static const unsigned char m_sp[5] = { 0, 0, 0, 0, 0 };

    if (ch >= 'a' && ch <= 'z')
        ch = (char)(ch - 'a' + 'A');
    switch (ch) {
    case 'A': return m_A; case 'B': return m_B; case 'C': return m_C;
    case 'E': return m_E; case 'H': return m_H; case 'K': return m_K;
    case 'L': return m_L; case 'O': return m_O; case 'P': return m_P;
    case 'R': return m_R; case 'S': return m_S; case 'T': return m_T;
    case 'X': return m_X; case 'Y': return m_Y; case 'Z': return m_Z;
    case '1': return m_1; case '2': return m_2; default: return m_sp;
    }
}

static void draw_race_5x5(unsigned char *buf, int stride, int buf_h,
                          int x, int y, const unsigned char rows[5], unsigned char col)
{
    int r, c;
    for (r = 0; r < 5; ++r) {
        for (c = 0; c < 5; ++c) {
            if (rows[r] & (1u << (4 - c)))
                put_race_px(buf, stride, buf_h, x + c, y + r, col);
        }
    }
}

static void draw_race_3x5(unsigned char *buf, int stride, int buf_h,
                          int x, int y, char ch, unsigned char col)
{
    const unsigned char *rows = race_mini_char(ch);
    int r, c;
    for (r = 0; r < 5; ++r) {
        for (c = 0; c < 3; ++c) {
            if (rows[r] & (1u << (2 - c)))
                put_race_px(buf, stride, buf_h, x + c, y + r, col);
        }
    }
}

/* 7x7 D-Pad cross with active arms highlighted (bitmask: 1=U, 2=D, 4=L, 8=R). */
static void draw_race_dpad(unsigned char *buf, int stride, int buf_h,
                           int x, int y, int mask,
                           unsigned char fill, unsigned char rim,
                           unsigned char active_col, unsigned char dim_col)
{
    int r, c;
    for (r = 0; r < 7; ++r) {
        for (c = 0; c < 7; ++c) {
            int in_v = (c >= 2 && c <= 4);
            int in_h = (r >= 2 && r <= 4);
            if (!in_v && !in_h)
                continue;
            if (r == 0 || r == 6 || c == 0 || c == 6 ||
                (c == 2 && !in_h) || (c == 4 && !in_h) ||
                (r == 2 && !in_v) || (r == 4 && !in_v)) {
                put_race_px(buf, stride, buf_h, x + c, y + r, rim);
            } else {
                put_race_px(buf, stride, buf_h, x + c, y + r, fill);
            }
        }
    }
    put_race_px(buf, stride, buf_h, x + 3, y + 1, (mask & 1) ? active_col : dim_col);
    put_race_px(buf, stride, buf_h, x + 3, y + 5, (mask & 2) ? active_col : dim_col);
    put_race_px(buf, stride, buf_h, x + 1, y + 3, (mask & 4) ? active_col : dim_col);
    put_race_px(buf, stride, buf_h, x + 5, y + 3, (mask & 8) ? active_col : dim_col);
    put_race_px(buf, stride, buf_h, x + 3, y + 3, dim_col);
}

static const char *race_pill_label(InputAction action, PlatformGamepadType pad)
{
    if (action == INPUT_ACTION_INFO) {
#if defined(__vita__) || defined(__PSP__)
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "SEL";
#else
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "SHR";
#endif
        if (pad == PLATFORM_GAMEPAD_NINTENDO)    return NULL; /* circle minus */
        return "BCK";
    }
    if (action == INPUT_ACTION_START || action == INPUT_ACTION_PAUSE) {
#if defined(__vita__) || defined(__PSP__)
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "STR";
#else
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "OPT";
#endif
        if (pad == PLATFORM_GAMEPAD_NINTENDO)    return NULL; /* circle plus */
        return "STR";
    }
    if (action == INPUT_ACTION_LB) {
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return PS_LB_LABEL;
        if (pad == PLATFORM_GAMEPAD_NINTENDO)    return "L";
        return "LB";
    }
    if (action == INPUT_ACTION_RB) {
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return PS_RB_LABEL;
        if (pad == PLATFORM_GAMEPAD_NINTENDO)    return "R";
        return "RB";
    }
    if (action == INPUT_ACTION_LT) {
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "L2";
        if (pad == PLATFORM_GAMEPAD_NINTENDO)    return "ZL";
        return "LT";
    }
    if (action == INPUT_ACTION_RT) {
        if (pad == PLATFORM_GAMEPAD_PLAYSTATION) return "R2";
        if (pad == PLATFORM_GAMEPAD_NINTENDO)    return "ZR";
        return "RT";
    }
    return "BTN";
}

int measure_race_glyph(InputAction action)
{
    PlatformGamepadType pad = platform_input_get_gamepad_type();

    switch (action) {
    case INPUT_ACTION_CONFIRM:
    case INPUT_ACTION_BACK:
    case INPUT_ACTION_EDIT:
    case INPUT_ACTION_ALT:
    case INPUT_ACTION_NAV:
    case INPUT_ACTION_NAV_UD:
    case INPUT_ACTION_NAV_LR:
    case INPUT_ACTION_DPAD_UP:
    case INPUT_ACTION_DPAD_DOWN:
    case INPUT_ACTION_DPAD_LEFT:
    case INPUT_ACTION_DPAD_RIGHT:
        return 7;
    case INPUT_ACTION_START:
    case INPUT_ACTION_PAUSE:
    case INPUT_ACTION_INFO:
        if (pad == PLATFORM_GAMEPAD_NINTENDO)
            return 7;
        /* fall through */
    case INPUT_ACTION_LB:
    case INPUT_ACTION_RB:
    case INPUT_ACTION_LT:
    case INPUT_ACTION_RT:
        {
            const char *lbl = race_pill_label(action, pad);
            int len = lbl ? (int)strlen(lbl) : 3;
            return len * 4 - 1 + 4; /* 2px pad each side */
        }
    default:
        return 7;
    }
}

int measure_race_text(const char *text)
{
    int w = 0;
    while (*text) {
        unsigned char c = (unsigned char)*text++;
        if (c >= GLYPH_TOKEN_BASE && c <= GLYPH_TOKEN_MAX)
            w += measure_race_glyph((InputAction)(c - GLYPH_TOKEN_BASE)) + 1;
        else
            w += 6;
    }
    return w;
}

int draw_race_glyph(unsigned char *buf, int stride, int buf_h, int x, int y,
                    const unsigned char *pal, InputAction action)
{
    PlatformGamepadType pad = platform_input_get_gamepad_type();
    unsigned char col_rim    = find_pal_color(pal, 4, 4, 5);
    unsigned char col_bg     = find_pal_color(pal, 14, 14, 18);
    unsigned char col_hi     = find_pal_color(pal, 42, 42, 46);
    unsigned char col_dim    = find_pal_color(pal, 26, 26, 30);
    unsigned char col_white  = find_pal_color(pal, 63, 63, 63);
    unsigned char col_green  = find_pal_color(pal, 4, 56, 8);
    unsigned char col_red    = find_pal_color(pal, 58, 12, 8);
    unsigned char col_blue   = find_pal_color(pal, 30, 52, 63);
    unsigned char col_xb_blu = find_pal_color(pal, 12, 38, 62);
    unsigned char col_yellow = find_pal_color(pal, 60, 50, 12);
    unsigned char col_pink   = find_pal_color(pal, 62, 30, 46);

    if (action == INPUT_ACTION_NAV || action == INPUT_ACTION_NAV_UD ||
        action == INPUT_ACTION_NAV_LR || action == INPUT_ACTION_DPAD_UP ||
        action == INPUT_ACTION_DPAD_DOWN || action == INPUT_ACTION_DPAD_LEFT ||
        action == INPUT_ACTION_DPAD_RIGHT) {
        int mask = 0;
        switch (action) {
        case INPUT_ACTION_NAV:        mask = 15; break;
        case INPUT_ACTION_NAV_UD:     mask = 3;  break;
        case INPUT_ACTION_NAV_LR:     mask = 12; break;
        case INPUT_ACTION_DPAD_UP:    mask = 1;  break;
        case INPUT_ACTION_DPAD_DOWN:  mask = 2;  break;
        case INPUT_ACTION_DPAD_LEFT:  mask = 4;  break;
        case INPUT_ACTION_DPAD_RIGHT: mask = 8;  break;
        default: break;
        }
        draw_race_dpad(buf, stride, buf_h, x, y, mask, col_bg, col_hi, col_white, col_dim);
        return 7;
    }

    if (pad == PLATFORM_GAMEPAD_PLAYSTATION) {
        switch (action) {
        case INPUT_ACTION_CONFIRM:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_hi);
            draw_race_5x5(buf, stride, buf_h, x + 1, y + 1, RACE_PS_CROSS, col_blue);
            return 7;
        case INPUT_ACTION_BACK:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_hi);
            draw_race_5x5(buf, stride, buf_h, x + 1, y + 1, RACE_PS_CIRCLE, col_red);
            return 7;
        case INPUT_ACTION_EDIT:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_hi);
            draw_race_5x5(buf, stride, buf_h, x + 1, y + 1, RACE_PS_SQUARE, col_pink);
            return 7;
        case INPUT_ACTION_ALT:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_hi);
            draw_race_5x5(buf, stride, buf_h, x + 1, y + 1, RACE_PS_TRIANGLE, col_green);
            return 7;
        default:
            break;
        }
    } else if (pad == PLATFORM_GAMEPAD_NINTENDO) {
        switch (action) {
        case INPUT_ACTION_CONFIRM:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'A', col_white);
            return 7;
        case INPUT_ACTION_BACK:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'B', col_white);
            return 7;
        case INPUT_ACTION_EDIT:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'X', col_white);
            return 7;
        case INPUT_ACTION_ALT:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'Y', col_white);
            return 7;
        case INPUT_ACTION_START:
        case INPUT_ACTION_PAUSE:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_hi);
            draw_race_5x5(buf, stride, buf_h, x + 1, y + 1, RACE_PLUS, col_white);
            return 7;
        case INPUT_ACTION_INFO:
            draw_race_circle(buf, stride, buf_h, x, y, col_bg, col_hi);
            draw_race_5x5(buf, stride, buf_h, x + 1, y + 1, RACE_MINUS, col_white);
            return 7;
        default:
            break;
        }
    } else {
        switch (action) {
        case INPUT_ACTION_CONFIRM:
            draw_race_circle(buf, stride, buf_h, x, y, col_green, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'A', col_white);
            return 7;
        case INPUT_ACTION_BACK:
            draw_race_circle(buf, stride, buf_h, x, y, col_red, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'B', col_white);
            return 7;
        case INPUT_ACTION_EDIT:
            draw_race_circle(buf, stride, buf_h, x, y, col_xb_blu, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'X', col_white);
            return 7;
        case INPUT_ACTION_ALT:
            draw_race_circle(buf, stride, buf_h, x, y, col_yellow, col_white);
            draw_race_3x5(buf, stride, buf_h, x + 2, y + 1, 'Y', col_rim);
            return 7;
        default:
            break;
        }
    }

    /* Mini pill badge (7px tall) for OPT / SHR / STR / BCK */
    {
        const char *lbl = race_pill_label(action, pad);
        int len = lbl ? (int)strlen(lbl) : 3;
        int pw = len * 4 - 1 + 4;
        int r, c, i;
        for (r = 0; r < 7; ++r) {
            for (c = 0; c < pw; ++c) {
                if ((r == 0 || r == 6) && (c == 0 || c == pw - 1))
                    continue;
                if (r == 0 || r == 6 || c == 0 || c == pw - 1)
                    put_race_px(buf, stride, buf_h, x + c, y + r, col_hi);
                else
                    put_race_px(buf, stride, buf_h, x + c, y + r, col_bg);
            }
        }
        if (lbl) {
            for (i = 0; i < len; ++i)
                draw_race_3x5(buf, stride, buf_h, x + 2 + i * 4, y + 1, lbl[i], col_white);
        }
        return pw;
    }
}

/* Matches joystick_actions[0..11] = {1=LEFT, 2=RIGHT, 3=UP, 4=DOWN, 5..8=FACE, 9..12=LB/RB/LT/RT}. */
const char *input_gamepad_race_label(int joy_action)
{
    PlatformGamepadType pad = platform_input_get_gamepad_type();
    switch (joy_action) {
    case 0:  return "NONE";
    case 1:  return "LEFT";
    case 2:  return "RIGHT";
    case 3:  return "UP";
    case 4:  return "DOWN";
    case 5:  return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "CROSS" : "A";
    case 6:  return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "CIRCLE" : "B";
    case 7:  return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "SQUARE" : "X";
    case 8:  return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "TRIANGLE" : "Y";
    case 9:  return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? PS_LB_LABEL : (pad == PLATFORM_GAMEPAD_NINTENDO ? "L" : "LB");
    case 10: return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? PS_RB_LABEL : (pad == PLATFORM_GAMEPAD_NINTENDO ? "R" : "RB");
    case 11: return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "L2" : (pad == PLATFORM_GAMEPAD_NINTENDO ? "ZL" : "LT");
    case 12: return (pad == PLATFORM_GAMEPAD_PLAYSTATION) ? "R2" : (pad == PLATFORM_GAMEPAD_NINTENDO ? "ZR" : "RT");
    default: return "NONE";
    }
}

const char *input_gamepad_race_glyph(int joy_action)
{
    switch (joy_action) {
    case 1:  return GLYPH_TOK_DPAD_LEFT;
    case 2:  return GLYPH_TOK_DPAD_RIGHT;
    case 3:  return GLYPH_TOK_DPAD_UP;
    case 4:  return GLYPH_TOK_DPAD_DOWN;
    case 5:  return GLYPH_TOK_CONFIRM;
    case 6:  return GLYPH_TOK_BACK;
    case 7:  return GLYPH_TOK_EDIT;
    case 8:  return GLYPH_TOK_ALT;
    case 9:  return GLYPH_TOK_LB;
    case 10: return GLYPH_TOK_RB;
    case 11: return GLYPH_TOK_LT;
    case 12: return GLYPH_TOK_RT;
    default: return "NONE";
    }
}
