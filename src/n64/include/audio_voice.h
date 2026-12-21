#include "sequence.h"

#include "audio_frame.h"
extern void *field_800A8210;
extern SequenceState *field_800BCA70;
extern SequenceSlot *field_800BCA74;
extern SequenceTrack *field_800BCA78;
extern SequenceVoice *field_800BCA7C;
extern int field_800BCA80;
extern SequenceBank *field_800BCA84;
extern volatile unsigned *field_800BCA88;
extern VoicePatch *field_800BCA8C;
extern VoiceSubpatch *field_800BCA90;
extern VoiceWave *field_800BCA94;
extern unsigned char field_800A81EC, field_800A81F0;
extern int field_800A81F8, field_800A8030;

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

extern void synth_release_voice(void *, SynthVoice *);
extern void synth_stop_voice(void *, SynthVoice *);
extern void synth_ramp_voice_level(void *, SynthVoice *, short, int);
extern void synth_set_voice_priority(void *, SynthVoice *, int);
extern void synth_send_control_byte(void *, SynthVoice *, unsigned char);
extern unsigned char field_800A81F4;
