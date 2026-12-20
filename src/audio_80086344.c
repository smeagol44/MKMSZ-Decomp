#include "audio_voice.h"

typedef struct {
    short priority, field2;
    unsigned char field4;
} VoiceConfig;
extern const double field_800B3D50, field_800B3D58;
extern float wess_pitch_ratio(int);
extern int func_800895D0(void *, SynthVoice *, VoiceConfig *);
extern void synth_start_voice(void *, SynthVoice *, void *, float,
                          unsigned short, unsigned char, unsigned char, int);

void wess_start_voice(SequenceVoice *voice)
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
        pan = track->pan + voice->subpatch->pan - 64;
        if (pan > 127) pan = 127;
        if (pan < 0) pan = 0;
    } else {
        pan = 64;
    }

    if (track->kind == WESS_SFX)
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81EC >> 13;
    else
        volume = (unsigned)voice->velocity * voice->subpatch->level *
                 track->level * field_800A81F0 >> 13;
    volume = voice->subpatch->attackLevel * volume >> 7;

    if (!track->pitchBend)
        adjust = 0;
    else if (track->pitchBend > 0)
        adjust = voice->subpatch->bendUp * track->pitchBend * field_800B3D50;
    else
        adjust = voice->subpatch->bendDown * track->pitchBend * field_800B3D58;

    /* The stock lower-bound branch tests the zero-extended priority. */
    if (voice->priority >= 0 && voice->priority < 128)
        config.priority = voice->priority;
    else
        config.priority = 127;
    config.field2 = 0;
    config.field4 = 0;
    func_800895D0(field_800A8210, voice->index + field_800BA460, &config);

    ratio = wess_pitch_ratio(voice->wave->tuningCents + adjust +
                          (voice->key - voice->subpatch->key) * 100 - voice->subpatch->fine);
    usec = voice->subpatch->attackMs * 1000;
    synth_start_voice(field_800A8210, voice->index + field_800BA460, voice->wave,
                  ratio, volume, pan, track->control15, usec);
}
