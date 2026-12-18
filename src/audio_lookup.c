#include "audio_message.h"
#include "track_params.h"

void func_80083588(int id, int index, int value, TrackChange apply)
{
    if (func_8007DD88()) {
        SequenceTrack *track;
        func_80083C3C();
        track = func_800817C0(id, index);
        if (track) func_80082B38(track, value, apply);
        func_80083C7C();
    }
}
