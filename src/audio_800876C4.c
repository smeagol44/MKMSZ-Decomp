#include "audio_voice.h"

void func_800876C4(SequenceVoice *voice)
{
    static SequenceTrack *track;

    func_800897B0(field_800A8210, &field_800BA460[voice->index]);
    func_80089530(field_800A8210, &field_800BA460[voice->index]);
    track = &field_800BCA78[voice->trackIndex];
    field_800BCA70->activeVoices--;
    track->field11--;
    if (!track->field11 && track->bit4 && !track->bit6) {
        func_800849FC(track);
    }
    voice->active = 0;
    voice->releasing = 0;
    voice->bit5 = 0;
}
