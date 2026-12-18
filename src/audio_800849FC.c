#include "audio_events.h"

void func_800849FC(SequenceTrack *track)
{
    static SequenceSlot *slot;
    static unsigned char *index;
    static int left;

    slot = field_800A8190->slots + track->slotIndex;
    if (!track->bit4) {
        track->bit4 = 1;
        if (!--slot->running) slot->status = 0;
    }
    if (!track->bit5) {
        left = field_800A8190->indexCount;
        index = slot->indices;
        while (left--) {
            if (track->index == *index) {
                *index++ = 0xFF;
                break;
            }
            index++;
        }
        track->bit7 = 0;
        field_800A8190->activeTracks--;
        slot->trackCount--;
        if (!slot->trackCount) {
            slot->active = 0;
            field_800A8190->active--;
        }
    }
    track->bit3 = 0;
}
