#include "audio_voice.h"

typedef struct { short count, shortCount, longCount, bookCount; } LoopHeader;
typedef struct { unsigned words[4]; } ShortLoop;
typedef struct { unsigned words[12]; } LongLoop;
typedef struct { unsigned words[66]; } PredictorBook;

extern int wess_voice_limit, field_800BCCF8;
extern unsigned *field_800BCA98;
extern LoopHeader *field_800BCA9C;
extern ShortLoop *field_800BCAA0, field_800BCAB0;
extern LongLoop *field_800BCAA4, field_800BCAC0;
extern PredictorBook *field_800BCAA8;

#define ALIGN8(ptr) ((void *)(((unsigned)(ptr) + 7) & ~7))

void wess_initialize_voice_driver(SequenceState *state)
{
    static int i;

    field_800BCA70 = state;
    field_800BCA88 = field_800BCA70->elapsed;
    field_800BCA74 = field_800BCA70->slots;
    field_800BCA78 = field_800BCA70->tracks;
    wess_voices = field_800BCA70->voices;
    field_800BCA84 = field_800BCA70->bank;
    wess_voice_count = wess_voice_limit;

    field_800BCA8C = (VoicePatch *)field_800BCA84->payload;
    field_800BCA90 = (VoiceSubpatch *)&field_800BCA8C[field_800BCA84->patchCount];
    field_800BCA90 = ALIGN8(field_800BCA90);
    field_800BCA94 = (VoiceWave *)&field_800BCA90[field_800BCA84->subpatchCount];
    field_800BCA94 = ALIGN8(field_800BCA94);
    field_800BCA98 = (unsigned *)&field_800BCA94[field_800BCA84->waveformCount];
    field_800BCA98 = ALIGN8(field_800BCA98);
    field_800BCA9C = (LoopHeader *)&field_800BCA98[field_800BCA84->count10];
    field_800BCA9C = ALIGN8(field_800BCA9C);
    field_800BCAA0 = (ShortLoop *)(field_800BCA9C + 1);
    field_800BCAA4 = (LongLoop *)&field_800BCAA0[field_800BCA9C->shortCount];
    field_800BCAA8 = (PredictorBook *)&field_800BCAA4[field_800BCA9C->longCount];

    for (i = 0; i < field_800BCA84->waveformCount; i++) {
        field_800BCA94[i].address += field_800BCCF8;
        field_800BCA94[i].field9 = 1;
        field_800BCA94[i].tuningCents = field_800BCA94[i].tuningOrLoop;
        if (field_800BCA94[i].kind == 1) {
            if (field_800BCA94[i].loopOrBook != -1) {
                field_800BCA94[i].tuningOrLoop = (unsigned)&field_800BCAA0[field_800BCA94[i].loopOrBook];
            } else {
                field_800BCA94[i].tuningOrLoop = (unsigned)&field_800BCAB0;
            }
        } else {
            if (field_800BCA94[i].loopOrBook != -1) {
                field_800BCA94[i].tuningOrLoop = (unsigned)&field_800BCAA4[field_800BCA94[i].loopOrBook];
            } else {
                field_800BCA94[i].tuningOrLoop = (unsigned)&field_800BCAC0;
            }
            field_800BCA94[i].loopOrBook = (int)&field_800BCAA8[i];
        }
    }
}
