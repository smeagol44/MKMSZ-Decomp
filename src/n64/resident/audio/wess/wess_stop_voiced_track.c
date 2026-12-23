#include "audio_voice.h"

void wess_stop_voiced_track(SequenceTrack *track)
{
    static SequenceSlot *slot;

    slot = &field_800BCA74[track->slotIndex];
    wess_mute_track_voices(track);
    if (track->voiceCount) {
        track->stopped = 1;
        if (!--slot->running) slot->status = 0;
    } else {
        wess_stop_track(track);
    }
}
