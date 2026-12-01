/*
 * Portable C implementation of triangle rasterizers (src/triangle.s).
 */
#include <stdint.h>
#include <string.h>

extern unsigned char *race_frame_buffer;
extern int viewport_height;

static void sort_triangle_vertices(int x1, int y1, int s1,
                                   int x2, int y2, int s2,
                                   int x3, int y3, int s3,
                                   int32_t tx[3], int32_t ty[3], int32_t ts[3])
{
    int32_t vx[3], vy[3], vs[3];
    int top, bot, mid;

    vx[0] = x1; vy[0] = y1; vs[0] = s1;
    vx[1] = x2; vy[1] = y2; vs[1] = s2;
    vx[2] = x3; vy[2] = y3; vs[2] = s3;

    top = 0;
    if (vy[top] >= vy[1]) top = 1;
    if (vy[top] >= vy[2]) top = 2;

    bot = 0;
    if (vy[bot] < vy[1]) bot = 1;
    if (vy[bot] < vy[2]) bot = 2;

    mid = 3 - top - bot;

    tx[0] = vx[top]; ty[0] = vy[top]; ts[0] = vs[top];
    tx[1] = vx[bot]; ty[1] = vy[bot]; ts[1] = vs[bot];
    tx[2] = vx[mid]; ty[2] = vy[mid]; ts[2] = vs[mid];
}

static void rasterize_edge(const int32_t values[3], const int32_t ty[3],
                           int first, int last, int32_t *table, int inclusive)
{
    int32_t dy = ty[last] - ty[first];
    int32_t step;
    uint32_t cur;
    int32_t y;
    int32_t count;

    if (dy == 0) {
        return;
    }
    step = (int32_t)((uint32_t)(values[last] - values[first]) << 16) / dy;
    cur = ((uint32_t)values[first] << 16) + 0x8000u;
    y = ty[first];
    count = dy;
    if (inclusive) {
        do {
            table[y++] = (int32_t)cur;
            cur += (uint32_t)step;
        } while (--count >= 0);
    } else {
        do {
            table[y++] = (int32_t)cur;
            cur += (uint32_t)step;
        } while (--count != 0);
    }
}

void draw_solid_triangle(int color, int y3, int x3,
                         int y2, int x2, int y1, int x1)
{
    int32_t edge_a_buf[1000], edge_b_buf[1000];
    int32_t *edge_a = edge_a_buf + 400;
    int32_t *edge_b = edge_b_buf + 400;
    int32_t tx[3], ty[3], ts[3];
    unsigned char *scanline;
    int32_t y;

    sort_triangle_vertices(x1, y1, 0, x2, y2, 0, x3, y3, 0, tx, ty, ts);
    rasterize_edge(tx, ty, 0, 2, edge_a, 0);
    rasterize_edge(tx, ty, 2, 1, edge_a, 0);
    rasterize_edge(tx, ty, 0, 1, edge_b, 0);

    if (ty[0] < 0) {
        ty[0] = 0;
        if (ty[1] <= 0) return;
    }
    if (ty[1] > viewport_height) {
        ty[1] = viewport_height;
        if (ty[0] >= viewport_height) return;
    }
    if (ty[0] == ty[1]) return;

    scanline = race_frame_buffer + (ty[0] << 9) + 96;
    for (y = ty[0]; y < ty[1]; ++y, scanline += 512) {
        int32_t x_left = edge_a[y];
        int32_t x_right = edge_b[y];
        int32_t width;

        if (x_right < x_left) {
            int32_t tmp = x_left;
            x_left = x_right;
            x_right = tmp;
        }
        x_left >>= 16;
        x_right >>= 16;

        if (x_left <= 0) x_left = 0;
        if (x_right <= 0) continue;
        if (x_right > 320) x_right = 320;
        if (x_left > 320) continue;

        width = x_right - x_left;
        if (width == 0) continue;
        memset(scanline + x_left, (unsigned char)color, (size_t)width);
    }
}

void draw_shaded_triangle(int shade3, int y3, int x3,
                          int shade2, int y2, int x2,
                          int shade1, int y1, int x1)
{
    int32_t edge_a_buf[1000], edge_b_buf[1000];
    int32_t shade_a_buf[1000], shade_b_buf[1000];
    int32_t *edge_a = edge_a_buf + 400;
    int32_t *edge_b = edge_b_buf + 400;
    int32_t *shade_a = shade_a_buf + 400;
    int32_t *shade_b = shade_b_buf + 400;
    int32_t tx[3], ty[3], ts[3];
    unsigned char *scanline;
    int32_t mid_y, dx, grad, y;

    sort_triangle_vertices(x1, y1, shade1, x2, y2, shade2, x3, y3, shade3, tx, ty, ts);
    rasterize_edge(tx, ty, 0, 2, edge_a, 0);
    rasterize_edge(tx, ty, 2, 1, edge_a, 0);
    rasterize_edge(tx, ty, 0, 1, edge_b, 0);
    rasterize_edge(ts, ty, 0, 2, shade_a, 1);
    rasterize_edge(ts, ty, 2, 1, shade_a, 1);
    rasterize_edge(ts, ty, 0, 1, shade_b, 1);

    if (ty[0] < 0) {
        ty[0] = 0;
        if (ty[1] <= 0) return;
    }
    if (ty[1] > viewport_height) {
        ty[1] = viewport_height;
        if (ty[0] >= viewport_height) return;
    }
    if (ty[0] == ty[1]) return;

    scanline = race_frame_buffer + (ty[0] << 9) + 96;
    mid_y = (int32_t)(((uint32_t)ty[0] + (uint32_t)ty[1]) >> 1);
    dx = (int32_t)((uint32_t)edge_b[mid_y] - (uint32_t)edge_a[mid_y]) >> 16;
    if (dx == 0) {
        grad = 0;
    } else {
        grad = (int32_t)((uint32_t)shade_b[mid_y] - (uint32_t)shade_a[mid_y]) / dx;
    }

    for (y = ty[0]; y < ty[1]; ++y, scanline += 512) {
        int32_t x_left = edge_a[y];
        int32_t x_right = edge_b[y];
        uint32_t shade = (uint32_t)shade_a[y];
        int32_t width;
        int32_t i;
        unsigned char *dst;

        if (x_right < x_left) {
            int32_t tmp = x_left;
            x_left = x_right;
            x_right = tmp;
            shade = (uint32_t)shade_b[y];
        }
        x_left >>= 16;
        x_right >>= 16;
        width = x_right - x_left;
        if (width == 0) continue;

        dst = scanline + x_left;
        for (i = 0; i < width; ++i) {
            dst[i] = (unsigned char)(shade >> 16);
            shade += (uint32_t)grad;
        }
    }
}

void draw_shadow_triangle(const unsigned char *table, int y3, int x3,
                          int y2, int x2, int y1, int x1)
{
    int32_t edge_a_buf[1000], edge_b_buf[1000];
    int32_t *edge_a = edge_a_buf + 400;
    int32_t *edge_b = edge_b_buf + 400;
    int32_t tx[3], ty[3], ts[3];
    unsigned char *scanline;
    int32_t y;

    sort_triangle_vertices(x1, y1, 0, x2, y2, 0, x3, y3, 0, tx, ty, ts);
    rasterize_edge(tx, ty, 0, 2, edge_a, 0);
    rasterize_edge(tx, ty, 2, 1, edge_a, 0);
    rasterize_edge(tx, ty, 0, 1, edge_b, 0);

    if (ty[0] < 0) {
        ty[0] = 0;
        if (ty[1] <= 0) return;
    }
    if (ty[1] > viewport_height) {
        ty[1] = viewport_height;
        if (ty[0] >= viewport_height) return;
    }
    if (ty[0] == ty[1]) return;

    scanline = race_frame_buffer + (ty[0] << 9) + 96;
    for (y = ty[0]; y < ty[1]; ++y, scanline += 512) {
        int32_t x_left = edge_a[y];
        int32_t x_right = edge_b[y];
        int32_t width;
        int32_t i;
        unsigned char *dst;

        if (x_right < x_left) {
            int32_t tmp = x_left;
            x_left = x_right;
            x_right = tmp;
        }
        x_left >>= 16;
        x_right >>= 16;

        if (x_left <= 0) x_left = 0;
        if (x_right <= 0) continue;
        if (x_right > 319) x_right = 319;
        if (x_left > 319) continue;

        width = x_right - x_left;
        if (width == 0) continue;

        dst = scanline + x_left;
        for (i = 0; i < width; ++i) {
            dst[i] = table[dst[i]];
        }
    }
}
