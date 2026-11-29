#include <stdlib.h>
#include <string.h>

#include "drally.h"
#include "racerun.h"

#ifdef PICKUP_DATA
struct RacePickup race_pickups[20];
#else
void update_pickup_labels(void)
{
    char label[8], number[8];
    int index, y, x;

    for (index = 0; index < 15; ++index) {
        if (race_pickups[index].label_ticks > 0 && race_states[0].money_pickup_value > 0) {
            x = race_pickups[index].x - camera_x + hud_panel_width;
            y = race_pickups[index].y - 10 + (race_pickups[index].label_ticks >> 3)
                - camera_y;
            if (x >= -18 && x < 320 && y >= 0 && y + 6 < 200) {
                switch (race_pickups[index].kind) {
                case 1:
                case 2:
                    break;
                case 3:
                    itoa(race_states[0].money_pickup_value, number, 10);
                    strcpy(label, "$");
                    strcat(label, number);
                    draw_small_text(y * 512 + 96 + x, label);
                    break;
                case 4:
                    break;
                case 5:
                case 8:
                    itoa(race_pickups[index].value, number, 10);
                    strcat(number, "%");
                    draw_small_text(y * 512 + 96 + x, number);
                    break;
                case 6:
                    break;
                case 7:
                    itoa(race_states[0].money_pickup_value * 10, number, 10);
                    strcpy(label, "$");
                    strcat(label, number);
                    draw_small_text(y * 512 + 96 + x, label);
                    break;
                }
            }
            race_pickups[index].label_ticks -= overlay_slide_step;
        }
    }
}
#endif
