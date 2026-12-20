#include "audio_resume.h"

extern SequenceSlot *field_800BCA74;
extern SequenceVoice *field_800BCA7C;
extern int field_800BCA80, field_800A81F8;
extern void wess_capture_note(SequenceTrack *, short, short, unsigned char, unsigned char,
                          VoiceSubpatch *, VoiceWave *);
extern void wess_ramp_voice_off(SequenceVoice *, int);

void wess_mute_track_voices(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static SequenceSlot *slot;

    remaining = track->voiceCount;
    if (remaining) {
        count = field_800BCA80;
        voice = field_800BCA7C;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                if (field_800A81FC && !voice->releasing && !voice->pendingRelease) {
                    slot = track->slotIndex + field_800BCA74;
                    wess_capture_note(track, slot->sequence, voice->trackIndex, voice->key,
                                  voice->velocity, voice->subpatch, voice->wave);
                }
                wess_ramp_voice_off(voice, field_800A81F8);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
