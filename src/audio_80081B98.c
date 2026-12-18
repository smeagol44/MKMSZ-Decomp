#include "track_params.h"
#include "audio_message.h"

void func_80081B98(int id, int index, TrackParams *params)
{
    SequenceSlot *slot;
    SequenceTrack *track;
    if (func_8007DD88()) {
        func_80083C3C();
        slot = func_80081760(id);
        if (slot) {
            track = func_800817C0(id, index);
            if (track) {
                func_8007FF30(track, slot);
                func_80082B7C(track, params);
            }
        }
        func_80083C7C();
    }
}
