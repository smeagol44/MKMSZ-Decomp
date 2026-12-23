#include "audio_events.h"

void wess_stop_track(SequenceTrack *track)
{
    static SequenceSlot *slot;
    static unsigned char *index;
    static int left;

    slot = wess_driver_state->slots + track->slotIndex;
    if (!track->stopped) {
        track->stopped = 1;
        if (!--slot->running) slot->status = 0;
    }
    if (!track->reserved) {
        left = wess_driver_state->indexCount;
        index = slot->indices;
        while (left--) {
            if (track->index == *index) {
                *index++ = WESS_NO_TRACK;
                break;
            }
            index++;
        }
        track->active = 0;
        wess_driver_state->activeTracks--;
        slot->trackCount--;
        if (!slot->trackCount) {
            slot->active = 0;
            wess_driver_state->activeSlots--;
        }
    }
    track->hasLimit = 0;
}
