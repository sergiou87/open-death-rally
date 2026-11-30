#include "pcx.h"

struct PcxHeader race_pcx_header = {
    10, 5, 1, 8,
    0, 0, 320 - 1, 200 - 1,
    0, 0,
    {0},
    0, 1,
    320, 1, 0, 0,
    {0}
};

struct PcxHeader pcx_header = {
    10, 5, 1, 8,
    0, 0, 640 - 1, 480 - 1,
    0, 0,
    {0},
    0, 1,
    640, 1, 0, 0,
    {0}
};
