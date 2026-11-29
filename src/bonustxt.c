#include "drally.h"
#include "missions.h"

#define WIN_STREAK_TEXT(amount) { \
    "", "", "[Not too shabby, driver.", "", \
    "[Your wild winning streak has earned", \
    "[you an extra " amount " bucks.{ But don't", \
    "get cocky, those other wannabe", \
    "victory hounds are going to zero", \
    "right into your blazing taillights.", \
    "And they want to get you bad." \
}

#define CLEAN_RACE_TEXT(amount, share) { \
    "", "", "[Inconceivable, driver!", "", \
    "It was a snowball's chance in hell.", \
    "Through that blitzkrieg battle, and", \
    "[not a shadow of a scratch on your", \
    "[paint job.{ My bet was on you, and", \
    "it paid me back big time. Here, [your", \
    share ", [$" amount "{. Go knock yourself out." \
}

#define ELIMINATION_TEXT(amount) { \
    "", "", "[I am one grateful reaper, driver.", "", \
    "[More car corpses{ for my domain. You", \
    "are my sweetest minion. Your dead-", \
    "serious dedication has earned you", \
    "a parking space among my horsemen.", \
    "[A bonus of $" amount " to you{, horse-", \
    "powered serial-auto-killer." \
}

char winning_streak_bonus_lines[6][10][80] = {
    WIN_STREAK_TEXT("600"),
    WIN_STREAK_TEXT("1,000"),
    WIN_STREAK_TEXT("2,000"),
    WIN_STREAK_TEXT("3,000"),
    WIN_STREAK_TEXT("4,000"),
    WIN_STREAK_TEXT("5,000")
};

char clean_race_bonus_lines[6][10][80] = {
    CLEAN_RACE_TEXT("350", "[share{"),
    CLEAN_RACE_TEXT("750", "[share{"),
    CLEAN_RACE_TEXT("1,500", "[share{"),
    CLEAN_RACE_TEXT("3,000", "[share"),
    CLEAN_RACE_TEXT("4,500", "[share"),
    CLEAN_RACE_TEXT("6,000", "[share")
};

char elimination_bonus_lines[6][10][80] = {
    ELIMINATION_TEXT("600"),
    ELIMINATION_TEXT("1,000"),
    ELIMINATION_TEXT("2,000"),
    ELIMINATION_TEXT("3,000"),
    ELIMINATION_TEXT("4,000"),
    ELIMINATION_TEXT("5,000")
};

char mission_result_lines[4][10][80] = {
    {
        "[What motorized steroid peddling!",
        "",
        "Wow, my main man. I didn't know",
        "there was that much smoke in the",
        "whole burning hell, and through",
        "it all, bearing gifts like some",
        "blessed beast, you came. And [this",
        "[here is prime stuff! $",
        "",
        ""
    },
    {
        "[Where're my steroids?",
        "",
        "[The whole deal went sour{ because",
        "of your incompetence. A few slick",
        "turns of the wheel, but no, nope!",
        "I'm not happy, and when I'm not",
        "happy I am mad, and when I am",
        "mad [bad things happen - to you!",
        "",
        ""
    },
    {
        "[You totally slew that car.",
        "",
        "A killer race! The bullets took the",
        "sky like clouds of locusts, and",
        "the screams of motors were a",
        "banshee wail. [Death!{ You were",
        "beautiful, [",
        "[coffin grave. $",
        "",
        ""
    },
    {
        "[Your hit missed!",
        "",
        "You sissy Sunday driver. [The",
        "[simplest job, and you screw it up!",
        "I bet you are afraid of the dark as",
        "well. I'll show you what happens",
        "when you break your promises to me.",
        "[I'm gonna make you pay!",
        "",
        ""
    }
};

char adversary_challenge_lines[10][80] = {
    "",
    "[Congratulations, driver.",
    "",
    "You've made it through the hot rod road-hell",
    "purgatory. [You are #1.{ Now you must",
    "challenge the demon king of the race, [the",
    "[Adversary{, for the Grail, for the throne,",
    "for the hand of the Queen Road. [Winner takes",
    "[it all.{ Dig it, you have to.",
    ""
};
