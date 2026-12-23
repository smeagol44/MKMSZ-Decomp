#include "sequence.h"

#include "audio_frame.h"
extern void *alGlobals;
extern SequenceState *field_800BCA70;
extern SequenceSlot *field_800BCA74;
extern SequenceTrack *field_800BCA78;
extern SequenceVoice *wess_voices;
extern int wess_voice_count;
extern SequenceBank *field_800BCA84;
extern volatile unsigned *field_800BCA88;
extern VoicePatch *field_800BCA8C;
extern VoiceSubpatch *field_800BCA90;
extern VoiceWave *field_800BCA94;
extern unsigned char field_800A81EC, field_800A81F0;
extern int wess_mute_release_ms, field_800A8030;

extern void wess_stop_track(SequenceTrack *);
extern void wess_start_voice(SequenceVoice *);
extern void wess_mute_track_voices(SequenceTrack *);
extern void wess_bind_voice(SequenceVoice *, SequenceTrack *, VoiceSubpatch *, VoiceWave *,
                         unsigned char, unsigned char);
extern void wess_retire_voice(SequenceVoice *);
extern void wess_ramp_voice_off(SequenceVoice *, int);
extern void wess_release_voice(SequenceVoice *);
extern void wess_begin_voice_decay(SequenceVoice *);
extern void wess_select_voice(SequenceTrack *, VoiceSubpatch *, VoiceWave *, unsigned char, unsigned char);

extern void alSynFreeVoice(void *, SynthVoice *);
extern void alSynStopVoice(void *, SynthVoice *);
extern void alSynSetVol(void *, SynthVoice *, short, int);
extern void alSynSetPriority(void *, SynthVoice *, int);
extern void alSynSetPan(void *, SynthVoice *, unsigned char);
extern unsigned char field_800A81F4;
