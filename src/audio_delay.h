#ifndef MKMSZ_AUDIO_DELAY_H
#define MKMSZ_AUDIO_DELAY_H

#include "audio_filter.h"

typedef struct {
    SynthFilter base;
    unsigned start, cursor;
    int length;
    struct DelaySection *sections;
    unsigned char count, pad25[3];
    unsigned field28;
} DelayBuffer;

typedef struct {
    unsigned short field0, field2;
    unsigned field4;
    unsigned short coefficients[16];
    void *state;
    unsigned flags;
} DelayCoefficients;

typedef struct DelaySection {
    int start, end;
    short field8, fieldA, fieldC, fieldE;
    float step, phase;
    int position;
    float depth;
    DelayCoefficients *coefficients;
    RateFilter *rate;
} DelaySection;

typedef char check_delay[(sizeof(DelayBuffer) == 0x2C && sizeof(DelayCoefficients) == 0x30 &&
                          sizeof(DelaySection) == 0x28) ? 1 : -1];

extern AudioCommand *func_800926F4(DelayBuffer *, DelaySection *, int, int, AudioCommand *);
extern AudioCommand *func_80092BEC(DelayCoefficients *, int, int, AudioCommand *);
extern float func_80092C88(DelaySection *, int);
extern AudioCommand *func_8009290C(DelayBuffer *, unsigned, int, int, AudioCommand *);
extern AudioCommand *func_80092A7C(DelayBuffer *, unsigned, int, int, AudioCommand *);

#endif
