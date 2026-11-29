#include "drally.h"

#ifdef MULTIPLAYER_TEXT
char multiplayer_bankruptcy_lines[10][50] = {
    "",
    "",
    "[It ain't over till I say so!",
    "",
    "So they think they got you beaten,",
    "eh? I think that this car-wreck has",
    "only made you stronger, iron",
    "tempered, wicked. So [get back out",
    "[there{ and let them find out to",
    "their cost. [This one's on me."
};
#else
char bankruptcy_lines[10][80] = {
    "",
    "[End of the road, driver.",
    "",
    "[This then is how it ends{, not with a bang, but",
    "with a whimper. You had your shot at glory",
    "road, but [you blew it{. Life is hard and all",
    "that. In [Death Rally{, you get only one go, only",
    "the best can make it. But look at the bright",
    "side, at least you lived to tell the tale.",
    ""
};
#endif
