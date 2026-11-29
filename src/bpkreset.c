#include "drally.h"

void bpk_reset_codes(void)
{
    bpk_code_width = 9;
    bpk_code_limit = 0x200;
    bpk_next_code = 0x102;
}
