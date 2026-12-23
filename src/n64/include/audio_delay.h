#ifndef MKMSZ_AUDIO_DELAY_H
#define MKMSZ_AUDIO_DELAY_H

#include "audio_filter.h"

typedef struct {
    short coefficient;
    unsigned short commandGain;
    unsigned field4;
    unsigned short coefficients[16];
    void *state;
    unsigned flags;
} DelayCoefficients;

typedef struct DelaySection {
    int start, end;
    short startToEnd, endToStart, endToOutput, fieldE;
    float step, phase;
    int position;
    float depth;
    DelayCoefficients *coefficients;
    RateFilter *rate;
} DelaySection;

typedef char check_delay[(sizeof(DelayBuffer) == 0x2C && sizeof(DelayCoefficients) == 0x30 &&
                          sizeof(DelaySection) == 0x28) ? 1 : -1];

extern void init_lpfilter(DelayCoefficients *);
extern void alFxNew(DelayBuffer *, SynthConfig *, void *);
extern int alFxParam(void *, int, void *);
extern int alFxParamHdl(DelayBuffer *, int, int *);
extern AudioCommand *alFxPull(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *_loadOutputBuffer(DelayBuffer *, DelaySection *, int, int, AudioCommand *);
extern AudioCommand *_filterBuffer(DelayCoefficients *, int, int, AudioCommand *);
extern float _doModFunc(DelaySection *, int);
extern AudioCommand *_loadBuffer(DelayBuffer *, unsigned, int, int, AudioCommand *);
extern AudioCommand *_saveBuffer(DelayBuffer *, unsigned, int, int, AudioCommand *);

#endif
