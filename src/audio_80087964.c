#include "audio_voice.h"

void func_80087964(SequenceVoice *voice)
{
    static unsigned volume;
    static SequenceTrack *track;

    track = &field_800BCA78[voice->trackIndex];
    if (track->kind == 0) {
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81EC >> 13;
    } else {
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81F0 >> 13;
    }
    volume = voice->subpatch->field13 * volume >> 7;
    if (field_800A8030) {
        func_800899C0(field_800A8210, &field_800BA460[voice->index],
                      (short)volume, voice->subpatch->fieldE * 1000);
    }
    voice->bit5 = 0;
}
