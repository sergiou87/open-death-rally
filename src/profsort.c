#include <string.h>

#include "drally.h"
#include "network.h"
#include "profile.h"
#include "race.h"

#ifdef PROFILE_SORT_DATA
struct PlayerProfile profile_swap_buffer;
struct RaceState race_states[4];
#else
void sort_player_profiles(int first, int last)
{
    struct { int first, last; } bounds;
    int left, pivot, peer, right;

    bounds.first = first;
    bounds.last = last;
    for (;;) {
        right = bounds.last;
        left = bounds.first;
        pivot = player_profiles[(bounds.first + bounds.last) / 2].points;

        do {
            while (pivot > player_profiles[left].points)
                ++left;
            while (pivot < player_profiles[right].points)
                --right;
            if (left <= right) {
                if (left == current_profile)
                    current_profile = right;
                else if (current_profile == right)
                    current_profile = left;
                memcpy(&profile_swap_buffer, &player_profiles[left], sizeof(profile_swap_buffer));
                memcpy(&player_profiles[left], &player_profiles[right], sizeof(profile_swap_buffer));
                memcpy(&player_profiles[right], &profile_swap_buffer, sizeof(profile_swap_buffer));
                if (multiplayer_enabled) {
                    for (peer = 0; peer < 4; ++peer) {
                        if (race_network_order[peer] == left)
                            race_network_order[peer] = right;
                        else if (race_network_order[peer] == right)
                            race_network_order[peer] = left;
                    }
                    memcpy(&profile_swap_buffer, &race_states[left], sizeof(race_states[0]));
                    memcpy(&race_states[left], &race_states[right], sizeof(race_states[0]));
                    memcpy(&race_states[right], &profile_swap_buffer, sizeof(race_states[0]));
                }
                ++left;
                --right;
            }
        } while (left < right);
        if (bounds.first < right)
            sort_player_profiles(bounds.first, right);
        if (left >= bounds.last)
            break;
        bounds.first = left;
    }
}
#endif
