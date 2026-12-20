#include "audio_events.h"

void wess_stop_track(SequenceTrack *track)
{
    static SequenceSlot *slot;
    static unsigned char *index;
    static int left;

    slot = field_800A8190->slots + track->slotIndex;
    if (!track->stopped) {
        track->stopped = 1;
        if (!--slot->running) slot->status = 0;
    }
    if (!track->reserved) {
        left = field_800A8190->indexCount;
        index = slot->indices;
        while (left--) {
            if (track->index == *index) {
                *index++ = WESS_NO_TRACK;
                break;
            }
            index++;
        }
        track->active = 0;
        field_800A8190->activeTracks--;
        slot->trackCount--;
        if (!slot->trackCount) {
            slot->active = 0;
            field_800A8190->activeSlots--;
        }
    }
    track->hasLimit = 0;
}
