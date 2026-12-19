#include "audio_voice.h"

typedef struct {
    short priority, field2;
    unsigned char field4;
} VoiceConfig;
extern const double field_800B3D50, field_800B3D58;
extern float func_800862E0(int);
extern int func_800895D0(void *, SynthVoice *, VoiceConfig *);
extern void func_80089830(void *, SynthVoice *, void *, float,
                          unsigned short, unsigned char, unsigned char, int);

void func_80086344(SequenceVoice *voice)
{
    static SequenceTrack *track;
    static unsigned volume;
    static short pan;
    static int adjust;
    static VoiceConfig config;
    static float ratio;
    static int usec;

    track = voice->trackIndex + field_800BCA78;
    if (field_800A81F4) {
        pan = track->fieldE + voice->subpatch->pan - 64;
        if (pan > 127) pan = 127;
        if (pan < 0) pan = 0;
    } else {
        pan = 64;
    }

    if (!track->kind)
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81EC >> 13;
    else
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81F0 >> 13;
    volume = voice->subpatch->field12 * volume >> 7;

    if (!track->field6)
        adjust = 0;
    else if (track->field6 > 0)
        adjust = voice->subpatch->field9 * track->field6 * field_800B3D50;
    else
        adjust = voice->subpatch->field8 * track->field6 * field_800B3D58;

    /* The stock lower-bound branch tests the zero-extended priority. */
    if (voice->priority >= 0 && voice->priority < 128)
        config.priority = voice->priority;
    else
        config.priority = 127;
    config.field2 = 0;
    config.field4 = 0;
    func_800895D0(field_800A8210, voice->index + field_800BA460, &config);

    ratio = func_800862E0(voice->wave->field14 + adjust +
                          (voice->key - voice->subpatch->key) * 100 - voice->subpatch->fine);
    usec = voice->subpatch->fieldC * 1000;
    func_80089830(field_800A8210, voice->index + field_800BA460, voice->wave,
                  ratio, volume, pan, track->fieldC, usec);
}
