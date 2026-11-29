#include "racerun.h"

#define BEHIND_COEFFICIENTS {{0.07f, 0.12f}, {0.11f, 0.20f}, {0.18f, 0.32f}}
#define AHEAD_COEFFICIENTS {{0.12f, 0.19f}, {0.06f, 0.12f}, {0.03f, 0.06f}}

#ifdef CATCHUP_DATA
float catchup_behind[3][2] = BEHIND_COEFFICIENTS;
float catchup_ahead[3][2] = AHEAD_COEFFICIENTS;
#else
#define POSITION(car) (network_race_cars[car].lap * sections + \
                      network_race_cars[car].checkpoint)

void update_catchup_speed(void)
{
    int sections = race_checkpoint_count;
    float behind[3][2] = BEHIND_COEFFICIENTS;
    float ahead[3][2] = AHEAD_COEFFICIENTS;
    int level;
    float factor;

    if (current_racer == 0)
        level = race_states[1].difficulty;
    else
        level = race_states[0].difficulty;
    for (network_racer = 0; network_racer < race_car_count; ++network_racer) {
        factor = 1.0f;
        if ((network_racer != current_racer || player_ai_autopilot != 0) &&
                race_cars[network_racer].damage > 0) {
            if (POSITION(network_racer) == POSITION(current_racer) - 1)
                factor = 1.0 + behind[level][0];
            if (POSITION(network_racer) <= POSITION(current_racer) - 2)
                factor = 1.0 + behind[level][1];
            if (selected_race_class != 2) {
                if (POSITION(network_racer) == POSITION(current_racer) + 1)
                    factor = 1.0 - ahead[level][0];
                if (POSITION(network_racer) >= POSITION(current_racer) + 2)
                    factor = 1.0 - ahead[level][1];
            }
        }
        race_cars[network_racer].max_speed =
            race_cars[network_racer].base_max_speed * factor;
    }
    race_checkpoint_count = sections;
}
#endif
