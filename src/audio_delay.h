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

extern void synth_init_coefficients(DelayCoefficients *);
extern void synth_init_delay(DelayBuffer *, SynthConfig *, void *);
extern int synth_effect_parameter(void *, int, void *);
extern int synth_set_delay_parameter(DelayBuffer *, int, int *);
extern AudioCommand *synth_pull_delay(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *synth_pull_delay_section(DelayBuffer *, DelaySection *, int, int, AudioCommand *);
extern AudioCommand *synth_filter_delay(DelayCoefficients *, int, int, AudioCommand *);
extern float synth_advance_delay_phase(DelaySection *, int);
extern AudioCommand *synth_load_delay_ring(DelayBuffer *, unsigned, int, int, AudioCommand *);
extern AudioCommand *synth_save_delay_ring(DelayBuffer *, unsigned, int, int, AudioCommand *);

#endif
