#include "palette.h"

#if defined(RACE_RAW_PALETTE)
unsigned char race_palette[768];
#elif defined(RACE_NORMALIZED_PALETTE)
int normalized_race_palette[256][3];
#elif defined(BACKUP_PALETTE)
int backup_menu_palette[256][3];
#else
int normalized_menu_palette[256][3];
#endif
