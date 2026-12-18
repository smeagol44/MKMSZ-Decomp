#include "audio_voice.h"

void func_80086A9C(SequenceTrack *track)
{
    static SequenceSlot *slot;

    slot = &field_800BCA74[track->slotIndex];
    func_80086B34(track);
    if (track->field11) {
        track->bit4 = 1;
        if (!--slot->running) slot->status = 0;
    } else {
        func_800849FC(track);
    }
}
