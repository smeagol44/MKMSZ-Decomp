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
extern int field_800A81F8, field_800A81FC, field_800A8030;

extern void func_800849FC(SequenceTrack *);
extern void func_80086344(SequenceVoice *);
extern void func_80086B34(SequenceTrack *);
extern void func_80087614(SequenceVoice *, SequenceTrack *, VoiceSubpatch *, VoiceWave *,
                         unsigned char, unsigned char);
extern void func_800876C4(SequenceVoice *);
extern void func_800877D8(SequenceVoice *, int);
extern void func_8008789C(SequenceVoice *);
extern void func_80087964(SequenceVoice *);
extern void func_80087AD8(SequenceTrack *, VoiceSubpatch *, VoiceWave *, unsigned char, unsigned char);

extern void func_80089530(void *, SynthVoice *);
extern void func_800897B0(void *, SynthVoice *);
extern void func_800899C0(void *, SynthVoice *, short, int);
extern void func_80089B10(void *, SynthVoice *, int);
extern void func_80089A80(void *, SynthVoice *, unsigned char);
extern unsigned char field_800A81F4;
