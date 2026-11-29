#ifndef PCX_H
#define PCX_H

#include <stdio.h>

#pragma pack(__push,1)
struct PcxHeader {
    unsigned char manufacturer, version, encoding, bits_per_pixel;
    unsigned short x_min, y_min, x_max, y_max;
    unsigned short horizontal_dpi, vertical_dpi;
    unsigned char palette[48];
    unsigned char reserved, planes;
    unsigned short bytes_per_line, palette_type, screen_width, screen_height;
    unsigned char filler[54];
};
#pragma pack(__pop)

extern struct PcxHeader pcx_header;
extern struct PcxHeader race_pcx_header;
extern FILE *pcx_stream;
int write_pcx_run(unsigned char value, unsigned char count);
int encode_pcx_row(const unsigned char *data, int length);

#endif
