#include "pcx.h"

#ifdef RACE_SCREENSHOT
#define HEADER race_pcx_header
#define WIDTH 320
#define HEIGHT 200
#else
#define HEADER pcx_header
#define WIDTH 640
#define HEIGHT 480
#endif

struct PcxHeader HEADER = {
    10, 5, 1, 8,
    0, 0, WIDTH - 1, HEIGHT - 1,
    0, 0,
    {0},
    0, 1,
    WIDTH, 1, 0, 0,
    {0}
};
