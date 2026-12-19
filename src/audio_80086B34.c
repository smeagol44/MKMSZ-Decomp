#include "audio_resume.h"

extern SequenceSlot *field_800BCA74;
extern SequenceVoice *field_800BCA7C;
extern int field_800BCA80, field_800A81F8;
extern void func_80086188(SequenceTrack *, short, short, unsigned char, unsigned char,
                          VoiceSubpatch *, VoiceWave *);
extern void func_800877D8(SequenceVoice *, int);

void func_80086B34(SequenceTrack *track)
{
    static int remaining, count;
    static SequenceVoice *voice;
    static SequenceSlot *slot;

    remaining = track->field11;
    if (remaining) {
        count = field_800BCA80;
        voice = field_800BCA7C;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                if (field_800A81FC && !voice->releasing && !voice->field7) {
                    slot = track->slotIndex + field_800BCA74;
                    func_80086188(track, slot->sequence, voice->trackIndex, voice->key,
                                  voice->velocity, voice->subpatch, voice->wave);
                }
                func_800877D8(voice, field_800A81F8);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
