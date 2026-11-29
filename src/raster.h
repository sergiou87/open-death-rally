#ifndef RASTER_H
#define RASTER_H

struct TriangleWorkspace {
    /* Each edge table is indexed relative to row 400, including negative Y. */
    int edges[4][1000];
    int x[3];
    int y[3];
    int shade[3];
    union {
        int color;
        const unsigned char *table;
    } fill;
    unsigned char *scanline;
};

extern struct TriangleWorkspace triangle_workspace;

#endif
