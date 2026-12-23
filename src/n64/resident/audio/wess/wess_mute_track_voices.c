#include "audio_resume.h"

extern SequenceSlot *field_800BCA74;
extern SequenceVoice *wess_voices;
extern int wess_voice_count, wess_mute_release_ms;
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
        count = wess_voice_count;
        voice = wess_voices;
        while (count--) {
            if (voice->active && voice->trackIndex == track->index) {
                if (wess_note_capture && !voice->releasing && !voice->pendingRelease) {
                    slot = track->slotIndex + field_800BCA74;
                    wess_capture_note(track, slot->sequence, voice->trackIndex, voice->key,
                                  voice->velocity, voice->subpatch, voice->wave);
                }
                wess_ramp_voice_off(voice, wess_mute_release_ms);
                if (!--remaining) break;
            }
            voice++;
        }
    }
}
