#include "profile.h"

int car_engine_speeds_mph[6][5] = {
    {55, 60, 0, 0, 0},
    {65, 70, 75, 0, 0},
    {80, 85, 90, 0, 0},
    {95, 100, 105, 110, 0},
    {115, 120, 125, 130, 0},
    {140, 145, 150, 155, 160}
};

#define NO_ENGINE {"N/A", "N/A", "N/A", "N/A", "N/A", "N/A"}

struct CarSpecification car_specifications[6] = {
    {
        "Vagabond", 500,
        {
            "[Vagabond - Speed 55 mph", "",
            "Speed can be boosted to [60{ mph.",
            "Only [2{ tire and [1{ armor",
            "upgrades.", ""
        },
        {
            "[Vagabond - Speed 55 mph", "",
            "Speed can be boosted to [60{ mph.",
            "A single revolver. Only [2{ tire",
            "and [1{ armor upgrades.", ""
        },
        {
            "[Vagabond bought", "",
            "Face it, not the hottest thing",
            "around, but she'll get you there",
            "- on her own sweet time, is all.", ""
        },
        {
            {
                "[4 cylinder motor - Speed: [60 mph", "",
                "Sick of hearing your old spirit-",
                "burner moan in constant over-rev?",
                "This motor is the sweet solution.", ""
            },
            NO_ENGINE, NO_ENGINE, NO_ENGINE
        },
        1, 2, 1,
        {1000, 0, 0, 0},
        {500, 1000, 0, 0},
        {200, 0, 0, 0},
        45
    },
    {
        "Dervish", 2500,
        {
            "[Dervish - Speed 65 mph", "",
            "Can dance. Speed can be boosted",
            "to [75{ mph. Only [2{ tire and",
            "armor upgrades.", ""
        },
        {
            "[Dervish - Speed 65 mph", "",
            "Can dance. Speed can be boosted",
            "to [75{ mph. Small guns. Only [2{",
            "tire and armor upgrades.", ""
        },
        {
            "[Dervish bought", "",
            "Cybernetic roadwarrior, your car",
            "is your body. This here is not",
            "just any body; it is some body.", ""
        },
        {
            {
                "[4 cylinder motor - Speed: [70 mph", "",
                "Sick of hearing your old spirit-",
                "burner moan in constant over-rev?",
                "This motor is the sweet solution.", ""
            },
            {
                "[Enhanced 4 cylinder - Speed: [75 mph", "",
                "Feeding the beast with speed, got",
                "an unbearable need for speed? This",
                "is the remedy.", ""
            },
            NO_ENGINE, NO_ENGINE
        },
        2, 2, 2,
        {1250, 2500, 0, 0},
        {1000, 2000, 0, 0},
        {200, 600, 0, 0},
        125
    },
    {
        "Sentinel", 6500,
        {
            "[Sentinel - Speed 80 mph", "",
            "Vigilant. Speed can be boosted to",
            "[90{ mph. Just [3{ tire and [2{ armor",
            "upgrades.", ""
        },
        {
            "[Sentinel - Speed 80 mph", "",
            "Vigilant. Speed can be boosted to",
            "[90{ mph. Medium guns. Just [3{ tire",
            "and [2{ armor upgrades.", ""
        },
        {
            "[Sentinel bought", "",
            "This is just what you need to rise",
            "in the octane octave of this gas-",
            "pedal gospel.", ""
        },
        {
            {
                "[4 cylinder motor - Speed: [85 mph", "",
                "Sick of hearing your old spirit",
                "burner moan in constant over-rev?",
                "This motor is the sweet solution.", ""
            },
            {
                "[Enhanced 4 cylinder - Speed: [90 mph", "",
                "Feeding the beast with speed, got",
                "an unbearable need for speed? This",
                "is the remedy.", ""
            },
            NO_ENGINE, NO_ENGINE
        },
        2, 3, 2,
        {2500, 3750, 5000, 0},
        {2500, 3000, 4000, 0},
        {1000, 1200, 0, 0},
        375
    },
    {
        "Shrieker", 11500,
        {
            "[Shrieker - Speed 90 mph", "",
            "Roaring. Speed can be boosted to",
            "[110{ mph. Up to [3{ tire & armor",
            "upgrades.", ""
        },
        {
            "[Shrieker - Speed 90 mph", "",
            "Roaring. Speed can be boosted to",
            "[110{ mph. Heavy duty guns. Up to",
            "[3{ tire & armor upgrades.", ""
        },
        {
            "[Shrieker bought", "",
            "A racing-car body that matches your",
            "hardened petrolhead soul in this",
            "exponentially accelerating equation.", ""
        },
        {
            {
                "[4 cylinder motor - Speed: [100 mph", "",
                "Sick of hearing your old spirit-",
                "burner moan in constant over-rev?",
                "This motor is the sweet solution.", ""
            },
            {
                "[Enhanced 4 cylinder - Speed: [105 mph", "",
                "Feeding the beast with speed, got",
                "an unbearable need for speed? This",
                "is the remedy.", ""
            },
            {
                "[V6 Injection - Speed: [110 mph", "",
                "With this babe installed, be your",
                "destination hell or hallelujah,",
                "you'll get there so fast, so fast.", ""
            },
            NO_ENGINE
        },
        3, 3, 3,
        {2500, 3750, 5000, 0},
        {2500, 3000, 4000, 0},
        {2025, 3925, 5950, 0},
        575
    },
    {
        "Wraith", 25000,
        {
            "[Wraith - Speed 115 mph", "",
            "Supernatural. Speed can be boosted",
            "up to [130{ mph. Every tire fits. [3{",
            "armor upgrades.", ""
        },
        {
            "[Wraith - Speed 115 mph", "",
            "Supernatural. Speed can be boosted",
            "to [130{ mph. Serious arsenal. Every",
            "tire fits. [3{ armor upgrades", ""
        },
        {
            "[Wraith bought", "",
            "This, sweet driver, is the cherubim",
            "of cars. Only the archangel-",
            "automobile Deliverator shines above.", ""
        },
        {
            {
                "[4 cylinder motor - Speed: [120 mph", "",
                "Sick of hearing your old spirit-",
                "burner moan in constant over-rev?",
                "This motor is the sweet solution.", ""
            },
            {
                "[Enhanced 4 cylinder - Speed: [125 mph", "",
                "Feeding the beast with speed, got",
                "an unbearable need for speed? This",
                "is the remedy.", ""
            },
            {
                "[V6 Injection - Speed: [130 mph", "",
                "With this babe installed, be your",
                "destination hell or hallelujah,",
                "you'll get there so fast, so fast.", ""
            },
            {
                "[V8 Turbo Injection - Speed: [135 mph", "",
                "Definition of nirvana: riding that",
                "race with V8 TI. Next stop: no",
                "stop, never stop. ", ""
            }
        },
        3, 4, 3,
        {5000, 7500, 10000, 15000},
        {4000, 5500, 6000, 7500},
        {3200, 4550, 6950, 0},
        825
    },
    {
        "Deliverator", 45000,
        {
            "[Deliverator - Speed 140 mph", "",
            "Supreme. Speed can be boosted to",
            "[160{ mph. Every tire & all armors",
            "fit.", ""
        },
        {
            "[Deliverator - Speed 140 mph", "",
            "Supreme. Speed can be boosted to",
            "[160{ mph. Armageddon's armaments.",
            "Every tire & all armors fit.", ""
        },
        {
            "[Deliverator bought", "",
            "Prince of the race! This is the",
            "best there is, the dream machine,",
            "the gold-honey chariot.", ""
        },
        {
            {
                "[4 cylinder motor - Speed: [145 mph", "",
                "Sick of hearing your old spirit-",
                "burner moan in constant over-rev?",
                "This motor is the sweet solution.", ""
            },
            {
                "[Enhanced 4 cylinder - Speed: [150 mph", "",
                "Feeding the beast with speed, got",
                "an unbearable need for speed? This",
                "is the remedy.", ""
            },
            {
                "[V6 Injection - Speed: [155 mph", "",
                "With this babe installed, be your",
                "destination hell or hallelujah,",
                "you'll get there so fast, so fast.", ""
            },
            {
                "[V8 Turbo Injection - Speed: [160 mph", "",
                "Definition of nirvana: riding that",
                "race with V8 TI. Next stop: no",
                "stop, never stop. ", ""
            }
        },
        4, 4, 4,
        {7550, 11750, 15800, 22450},
        {6000, 8500, 9750, 12500},
        {5525, 7250, 12525, 15505},
        1625
    }
};
