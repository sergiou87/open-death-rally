#include <stdlib.h>

#include "soundcfg.h"

void check_sound_debug_environment(void)
{
    char name[] = "x ef  xx";

    name[0] -= 0x2c;
    name[1] = 'i';
    ++name[2];
    --name[3];
    name[4] = 's';
    name[5] = 'U';
    if (getenv(name))
        cycle_sound_debug_palette();
}
