#include "audio_events.h"

extern int field_800A8024;

typedef void (*MarkerNotify)(int key, int value);

/* Opcode 19. Report the first active marker whose key is the command's
 * first operand. No stock code sets an active flag or shows what the
 * registered word points to, so the call type is inferred from its two
 * arguments. See docs/campaigns/omega/08/omega8-api.md. */
void wess_notify_marker(SequenceTrack *track)
{
    /* The first two bytes hold the values stored by the idle driver. */
    static unsigned char prefix[2], count, left;
    static AudioMarker *marker;

    left = field_800A8190->markerCount;
    if (left) {
        count = field_800A8024;
        marker = field_800A8190->markers;
        while (count--) {
            if (marker->active) {
                /* IDO orders this comparison differently for a member read. */
                if (track->command[1] == ((unsigned char *)marker)[1]) {
                    marker->value = EVENT_SHORT(track->command, 2);
                    ((MarkerNotify)marker->target)(marker->key, marker->value);
                    break;
                }
                if (!--left) break;
            }
            marker++;
        }
    }
}
