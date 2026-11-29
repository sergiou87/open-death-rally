#include <string.h>

#include "drally.h"
#include "race.h"

#define SPEEDS {{{2.55f, 2.6f, 1.0f, 1.0f, 1.0f}, {2.7f, 2.75f, 2.8f, 1.0f, 1.0f}, {2.9f, 3.0f, 3.1f, 1.0f, 1.0f}, {3.25f, 3.4f, 3.55f, 3.7f, 1.0f}, {3.7f, 3.8f, 3.9f, 4.0f, 1.0f}, {4.05f, 4.1f, 4.2f, 4.25f, 4.3f}}, {{2.65f, 2.7f, 1.0f, 1.0f, 1.0f}, {2.75f, 2.8f, 2.85f, 1.0f, 1.0f}, {2.95f, 3.05f, 3.15f, 1.0f, 1.0f}, {3.4f, 3.5f, 3.6f, 3.7f, 1.0f}, {3.7f, 3.8f, 3.9f, 4.0f, 1.0f}, {4.1f, 4.2f, 4.3f, 4.35f, 4.4f}}, {{2.8f, 2.85f, 1.0f, 1.0f, 1.0f}, {2.95f, 3.0f, 3.05f, 1.0f, 1.0f}, {3.15f, 3.25f, 3.35f, 1.0f, 1.0f}, {3.55f, 3.65f, 3.75f, 3.8f, 1.0f}, {3.8f, 3.9f, 4.0f, 4.1f, 1.0f}, {4.2f, 4.3f, 4.4f, 4.5f, 4.6f}}, {{2.5f, 2.55f, 1.0f, 1.0f, 1.0f}, {2.65f, 2.7f, 2.75f, 1.0f, 1.0f}, {2.8f, 2.85f, 2.9f, 1.0f, 1.0f}, {3.1f, 3.2f, 3.3f, 3.4f, 1.0f}, {3.5f, 3.55f, 3.6f, 3.7f, 1.0f}, {3.8f, 3.9f, 4.0f, 4.1f, 4.2f}}}
#define GRIPS {{{0.5f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.5f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 0.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 0.0f}}, {{0.5f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.5f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 0.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 0.0f}}, {{0.5f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.5f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 1.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 0.0f}, {0.8f, 0.6f, 0.4f, 0.2f, 0.0f}}, {{0.5f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.55f, 0.3f, 0.1f, 1.0f, 1.0f}, {0.6f, 0.5f, 0.35f, 0.2f, 1.0f}, {0.65f, 0.55f, 0.4f, 0.2f, 1.0f}, {0.75f, 0.6f, 0.4f, 0.2f, 0.0f}, {0.75f, 0.6f, 0.4f, 0.2f, 0.0f}}}
#define ACCEL {{1.8f, 1.7f, 1.6f, 1.55f, 1.45f, 1.4f}, {1.8f, 1.7f, 1.6f, 1.55f, 1.45f, 1.4f}, {1.6f, 1.5f, 1.4f, 1.3f, 1.25f, 1.2f}, {1.75f, 1.65f, 1.55f, 1.5f, 1.4f, 1.35f}}
#define ARMOR {{120, 130, 140, 230, 300, 350}, {130, 135, 140, 230, 300, 350}, {150, 155, 160, 230, 300, 350}, {150, 190, 240, 290, 360, 400}}
#define ARMORUP {{360, 370, 430, 460, 510}, {440, 450, 460, 470, 520}, {510, 520, 530, 580, 600}, {240, 280, 330, 380, 440}}
#define WEIGHTS {8.3f, 9.7f, 9.0f, 10.5f, 8.5f, 9.2f}

void prepare_race_cars(void)
{
    float speeds[4][6][5] = SPEEDS;
    float grips[4][6][5] = GRIPS;
    float accels[4][6] = ACCEL;
    int armors[4][6] = ARMOR;
    int armor_upgrades[4][5] = ARMORUP;
    float weights[6] = WEIGHTS;
    int i;
    int car;

    for (i = 0; i < 6; ++i)
        model_damage_factors[i] = i * 0.15 + 0.2;
    model_damage_factors[6] = model_damage_factors[5];
    reverse_track = race_states[0].reverse_track;
    for (car = 0; car < race_car_count; ++car) {
        race_cars[car].model = race_states[car].model;
        race_cars[car].max_speed =
            speeds[race_states[car].difficulty][race_cars[car].model][race_states[car].engine];
        race_cars[car].base_max_speed = race_cars[car].max_speed;
        race_cars[car].tire_grip =
            grips[race_states[car].difficulty][race_cars[car].model][race_states[car].tires];
        race_cars[car].accel_rate = 3.75 /
            (accels[race_states[car].difficulty][race_cars[car].model] - race_states[car].engine * 0.05);
        race_cars[car].armor = armors[race_states[car].difficulty][race_cars[car].model]
            + armor_upgrades[race_states[car].difficulty][race_states[car].armor];
        if (car == current_racer)
            race_cars[car].armor += 100;
        if (!strcmp(race_states[car].name, "DUKE NUKEM"))
            race_cars[car].armor += race_cars[car].armor * 1.2;
        if (race_cars[car].armor > 900)
            race_cars[car].armor = 900;
        race_cars[car].weight = weights[race_cars[car].model];
        race_cars[car].damage = (100 - race_states[car].health) << 10;
        race_cars[car].drunk = race_states[car].drunk;
        race_cars[car].special_sprite = race_states[car].special_sprite;
        race_cars[car].side_bomb_count = race_states[car].side_bomb_count;
        race_cars[car].board_variant = race_states[car].board_variant;
        race_cars[car].ammo = 102400;
        race_cars[car].turbo_fuel = 102400;
        race_cars[car].money_pickups = 0;
        race_cars[car].turbo_active = 0;
        race_cars[car].flame_index = 0;
        if (race_cars[car].model == 0) {
            race_cars[car].flame_frame_count = 1;
            race_cars[car].flame_x[0] = 22;
            race_cars[car].flame_y[0] = 8;
            race_cars[car].flame_types[0] = 0;
        }
        if (race_cars[car].model == 1) {
            race_cars[car].flame_frame_count = 1;
            race_cars[car].flame_x[0] = -18;
            race_cars[car].flame_y[0] = 17;
            race_cars[car].flame_types[0] = 1;
        }
        if (race_cars[car].model == 2) {
            race_cars[car].flame_frame_count = 1;
            race_cars[car].flame_x[0] = -40;
            race_cars[car].flame_y[0] = 7;
            race_cars[car].flame_types[0] = 2;
        }
        if (race_cars[car].model == 3) {
            race_cars[car].flame_frame_count = 2;
            race_cars[car].flame_x[0] = 16;
            race_cars[car].flame_y[0] = 20;
            race_cars[car].flame_types[0] = 3;
            race_cars[car].flame_x[1] = -17;
            race_cars[car].flame_y[1] = 20;
            race_cars[car].flame_types[1] = 3;
        }
        if (race_cars[car].model == 4) {
            race_cars[car].flame_frame_count = 2;
            race_cars[car].flame_x[0] = 16;
            race_cars[car].flame_y[0] = 19;
            race_cars[car].flame_types[0] = 4;
            race_cars[car].flame_x[1] = -17;
            race_cars[car].flame_y[1] = 19;
            race_cars[car].flame_types[1] = 4;
        }
        if (race_cars[car].model == 5) {
            race_cars[car].flame_frame_count = 2;
            race_cars[car].flame_x[0] = 16;
            race_cars[car].flame_y[0] = 20;
            race_cars[car].flame_types[0] = 5;
            race_cars[car].flame_x[1] = -17;
            race_cars[car].flame_y[1] = 20;
            race_cars[car].flame_types[1] = 5;
        }
    }
    if (race_cars[0].model == 6 && !multiplayer_enabled) {
        if (race_cars[current_racer].board_variant) {
            if (race_states[0].difficulty == 0)
                race_cars[0].max_speed = 4.5f;
            if (race_states[0].difficulty == 1)
                race_cars[0].max_speed = 4.6f;
            if (race_states[0].difficulty == 2)
                race_cars[0].max_speed = 4.7f;
        } else {
            if (race_states[0].difficulty == 0)
                race_cars[0].max_speed = 4.3f;
            if (race_states[0].difficulty == 1)
                race_cars[0].max_speed = 4.4f;
            if (race_states[0].difficulty == 2)
                race_cars[0].max_speed = 4.5f;
        }
        race_cars[0].base_max_speed = race_cars[0].max_speed;
        race_cars[0].tire_grip = 0.0f;
        race_cars[0].accel_rate = 3.75 /
            (accels[race_states[1].difficulty][1] - race_states[1].engine * 0.05);
        race_cars[0].damage = (100 - race_states[0].health) << 10;
        race_cars[0].armor = armors[race_states[1].difficulty][5]
            + armor_upgrades[race_states[1].difficulty][4];
        if (race_cars[0].armor > 900)
            race_cars[0].armor = 900;
        race_cars[0].weight = weights[3];
        race_cars[0].drunk = race_states[0].drunk;
        race_cars[0].special_sprite = race_states[0].special_sprite;
        race_cars[0].side_bomb_count = race_states[0].side_bomb_count;
        race_cars[0].board_variant = race_states[0].board_variant;
        race_cars[0].ammo = 102400;
        race_cars[0].turbo_fuel = 102400;
        race_cars[0].money_pickups = 0;
        race_cars[0].flame_frame_count = 2;
        race_cars[0].flame_x[0] = 30;
        race_cars[0].flame_y[0] = 19;
        race_cars[0].flame_types[0] = 4;
        race_cars[0].flame_x[1] = -30;
        race_cars[0].flame_y[1] = 19;
        race_cars[0].flame_types[1] = 4;
    }
    race_cars[0].color_r = race_states[0].color_r;
    race_cars[0].color_g = race_states[0].color_g;
    race_cars[0].color_b = race_states[0].color_b;
    race_cars[1].color_r = race_states[1].color_r;
    race_cars[1].color_g = race_states[1].color_g;
    race_cars[1].color_b = race_states[1].color_b;
    race_cars[2].color_r = race_states[2].color_r;
    race_cars[2].color_g = race_states[2].color_g;
    race_cars[2].color_b = race_states[2].color_b;
    race_cars[3].color_r = race_states[3].color_r;
    race_cars[3].color_g = race_states[3].color_g;
    race_cars[3].color_b = race_states[3].color_b;
    strcpy(race_cars[0].name, race_states[0].name);
    strcpy(race_cars[1].name, race_states[1].name);
    strcpy(race_cars[2].name, race_states[2].name);
    strcpy(race_cars[3].name, race_states[3].name);
}
