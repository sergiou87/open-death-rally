#include "drally.h"
#include "loans.h"

#ifndef SHOP_TEXT
#define SHOP_TEXT 1
#endif

#if SHOP_TEXT == 1
char loan_result_lines[6][40] = {
    "Money talks, and [the damage is",
    "[done, ",
    "[",
    "down. That's dough baked luck for",
    "you. And luck, she ain't no lady.",
    ""
};

char courier_offer_lines[10][80] = {
    "[A slick steroid run, anyone?",
    "",
    "[Extra $",
    "easy as shifting gears 1-2-3.",
    "[Just pick up some pills along the",
    "[way, and get them to the finish",
    "[line before things get crowded{, be",
    "first, like, floor it, like.",
    "",
    ""
};

char hitman_offer_lines[10][80] = {
    "[Wanna be my hitman, driver?",
    "",
    "Wanna get rich, tough guy? OK.",
    "[Here's the deal{. I have put some",
    "major funds on this race, betting",
    "that [",
    "[finish line{. Make me right, and",
    "[it'll pay you $",
    "",
    ""
};
#elif SHOP_TEXT == 2
#define ENTRY_NOTICE(model) { \
    "", \
    "      [Hold on to your reins{, you mad, motorized", \
    "   berserker! They would mow you dead out there.", \
    "     [Sign up here only when you have a " model, \
    "      [or something even wilder under your tail." \
}
#define UPGRADE_TEXT(title, first, second, third) { \
    title, "", first, second, third, "" \
}
#define LOAN_TEXT(amount, repayment) { \
    "[Borrow $" amount " - Pay $" repayment, "", \
    "With better gear you'd already be", \
    "on the top, eh? So how does a", \
    "short-term loan of [$" amount "{ sound?", "" \
}

char race_event_messages[2][5][60] = {
    ENTRY_NOTICE("Sentinel"),
    ENTRY_NOTICE("Wraith")
};
char upgrade_limit_lines[3][6][40] = {
    UPGRADE_TEXT("[NO MORE ENGINE UPGRADES",
                 "You've got the most beastly motor",
                 "monster this vehicle can carry.",
                 "Hear its powerful & sublime sound."),
    UPGRADE_TEXT("[NO MORE TIRE UPGRADES",
                 "You've got the best fat, sticky",
                 "tires this vehicle can boast. You",
                 "are in close touch with the road."),
    UPGRADE_TEXT("[NO MORE ARMOR UPGRADES",
                 "You got the best shining knight's",
                 "armor this warhorsepower chariot",
                 "can carry to any road battle.")
};
char engine_installed_lines[4][6][40] = {
    UPGRADE_TEXT("[4 cylinder motor installed",
                 "This engine genie will let you",
                 "win. It will grant your boy racer",
                 "wishes."),
    UPGRADE_TEXT("[Enhanced 4 cylinder installed",
                 "Now any bitter regrets are in the",
                 "past, just blurred, sweet street-",
                 "lights speeding past fast."),
    UPGRADE_TEXT("[V6 Injection motor installed",
                 "If speeding is the 8th deadly sin,",
                 "with this babe under your hood,",
                 "you are now past redemption."),
    UPGRADE_TEXT("[V8 Turbo Injection",
                 "Gleaming pistons pumping in chorus",
                 "with your hungry heart. This sweet",
                 "symbiosis can cause addiction.")
};
char tire_upgrade_lines[4][6][40] = {
    UPGRADE_TEXT("[Trackmaster 155",
                 "These wheels will let you do some",
                 "rapid fire cornerings on that",
                 "shimmering silver street."),
    UPGRADE_TEXT("[Roadrunner NS 175",
                 "With these fat tires, you'll shoot",
                 "from the starting-line like a",
                 "blood lusting bullet."),
    UPGRADE_TEXT("[Slidestop 200",
                 "These fat bottomed tires'll kiss",
                 "the road like crazy, they just",
                 "can't get enough. They're hot."),
    UPGRADE_TEXT("[Racer-X230",
                 "Zorro's Zs were nothing. Carve",
                 "your whole signature, to the",
                 "rainbow-oiled road, doing 160.")
};
char tire_installed_lines[4][6][40] = {
    UPGRADE_TEXT("[Trackmaster 155 bought",
                 "Warp 9, Captain. No problems with",
                 "traction now. The finish line,",
                 "she's closing fast."),
    UPGRADE_TEXT("[Roadrunner NS 175 bought",
                 "On these wheels, your vehicle",
                 "starts like a nuclear blast, and",
                 "stops you like a cardiac arrest."),
    UPGRADE_TEXT("[Slidestop 200 bought",
                 "Now fast talk to that asphalt,",
                 "motormouth. Time to make some",
                 "beautiful automobile poetry."),
    UPGRADE_TEXT("[Racer-X230 bought",
                 "Smart move, motorman. Now get out",
                 "there, and do some dashing, dare-",
                 "devilish damage.")
};
char armor_upgrade_lines[4][6][40] = {
    UPGRADE_TEXT("[Steel Triumph Plating",
                 "Steel Triumph won't stop the hurt,",
                 "but it just might keep you in one",
                 "piece to the finish line."),
    UPGRADE_TEXT("[FerroChromium Armor",
                 "What the rival guns give, this",
                 "armor can take, but you'd better",
                 "shoot back, there's a limit."),
    UPGRADE_TEXT("[Titanium Plating",
                 "See this big gun; see this armor.",
                 "[BANG!{ Now see the armor. Smile to",
                 "your reflection. Looking good."),
    UPGRADE_TEXT("[Accesteel Armor",
                 "All but the most extreme shots",
                 "bounce off like hail on hard",
                 "concrete.")
};
char armor_installed_lines[4][6][40] = {
    UPGRADE_TEXT("[Steel Triumph bought",
                 "Straight from the best R&D Labs,",
                 "shielding Steel Triumph gives you",
                 "that extra edge you crave."),
    UPGRADE_TEXT("[FerroChromium Armor",
                 "Deflects bullets, and most other",
                 "bad stuff that goes bang in the",
                 "night, too."),
    UPGRADE_TEXT("[Titanium Plates installed",
                 "Shiny hard stuff. No explosive can",
                 "shadow its tanning radiance. Don't",
                 "forget your shades!"),
    UPGRADE_TEXT("[Accesteel Armor installed",
                 "Not even a shell-shock serious",
                 "bazooka can faze the cool mirror",
                 "beauty of Accesteel.")
};
char loan_offer_lines[5][6][40] = {
    LOAN_TEXT("12,000", "18,000"),
    LOAN_TEXT("9,000", "13,500"),
    LOAN_TEXT("6,000", "9,000"),
    LOAN_TEXT("3,000", "4,500"),
    LOAN_TEXT("1,500", "2,250")
};
#elif SHOP_TEXT == 3
char loan_collection_lines[2][10][80] = {
    {
        "",
        "     [It's pay-back time, driver.",
        "",
        "     This is what I like to see, a guy",
        "     who keeps his part of the bargain.",
        "     Ah, the sweet smell of money. Come",
        "     to papa, my babies. [Real nice doing",
        "     [business with you{, thunderboy.{",
        "     Thanks, and good racing riddance.",
        ""
    },
    {
        "",
        "     [It's pay-back time, driver.",
        "",
        "     Tut tut, hotshot, [I can't see my",
        "     [money anywhere.{ I ain't amused,",
        "     joker. A deal is a deal. I got a",
        "     reputation to look after. Too bad.",
        "     Nothing personal, but [I got to hurt",
        "     [you some now.{ Hurt 'im, boyz.",
        ""
    }
};

char loan_repayment_due_lines[6][40] = {
    "[Pay back $",
    "",
    "Petrol brain, you owe me. You'd",
    "better be here to pay me back, or",
    "else we have nothing to discuss.",
    ""
};
#endif
