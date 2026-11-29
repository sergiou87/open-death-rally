#include "network.h"

#ifdef LOBBY_DATA
int lobby_peer_ids[4];
unsigned char lobby_peer_names[4][11];
#else
void sort_lobby_peers(int first, int last)
{
    int left = first, right = last;
    int pivot = lobby_peer_ids[(first + last) / 2];
    int swap, byte;

    do {
        while (lobby_peer_ids[left] < pivot)
            ++left;
        while (pivot < lobby_peer_ids[right])
            --right;
        if (left <= right) {
            swap = lobby_peer_ids[left];
            lobby_peer_ids[left] = lobby_peer_ids[right];
            lobby_peer_ids[right] = swap;
            for (byte = 0; byte < 11; ++byte) {
                swap = lobby_peer_names[left][byte];
                lobby_peer_names[left][byte] = lobby_peer_names[right][byte];
                lobby_peer_names[right][byte] = swap;
            }
            ++left;
            --right;
        }
    } while (left < right);
    if (first < right)
        sort_lobby_peers(first, right);
    if (left < last)
        sort_lobby_peers(left, last);
}
#endif
