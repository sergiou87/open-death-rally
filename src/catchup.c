#include "racerun.h"

#define BEHIND_COEFFICIENTS {{0.07f, 0.12f}, {0.11f, 0.20f}, {0.18f, 0.32f}}
#define AHEAD_COEFFICIENTS {{0.12f, 0.19f}, {0.06f, 0.12f}, {0.03f, 0.06f}}

float catchup_behind[3][2] = BEHIND_COEFFICIENTS;
float catchup_ahead[3][2] = AHEAD_COEFFICIENTS;
