#ifndef MKMSZ_AUDIO_FILTER_H
#define MKMSZ_AUDIO_FILTER_H

#include "audio_synth.h"

typedef struct {
    SynthFilter base;
    void *decodeState, *loopState;
    unsigned start, end, loops;
    struct VoiceWave *wave;
    int bookBytes;
    AudioDma dma;
    void *context;
    unsigned position, blockOffset, decodeFlags, address;
} SampleFilter;

typedef struct {
    SynthFilter base;
    void *resampleState;
    float rate;
    int bypass;
    float fraction;
    int resampleFlags, field28, field2C, field30;
} RateFilter;

typedef struct {
    SynthFilter base;
    void *mixState;
    short pan, level, levelA, levelB;
    short mixA, mixB, fractionA, wholeA;
    short targetA, fractionB, wholeB, targetB;
    int elapsed, duration, resetMix;
    SynthUpdate *head, *tail;
    int field44, active;
} VoiceFilter;

extern short synth_build_ramp(double level, double target, int samples, short *fraction);

typedef struct {
    SynthFilter base;
    void *address;
    int field18;
} OutputFilter;

typedef char check_filters[(sizeof(SynthFilter) == 0x14 && sizeof(SynthBus) == 0x20 &&
                            sizeof(SampleFilter) == 0x48 && sizeof(RateFilter) == 0x34 &&
                            sizeof(VoiceFilter) == 0x4C && sizeof(OutputFilter) == 0x1C) ? 1 : -1];

extern void synth_init_filter(SynthFilter *, SynthPull, SynthParam, unsigned);
extern AudioCommand *synth_pull_adpcm(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *synth_pull_pcm(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *synth_pull_aux_bus(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *synth_pull_voice(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *synth_pull_main_bus(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *synth_pull_rate(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *synth_pull_output(void *, short *, int, unsigned, AudioCommand *);

extern int synth_sample_parameter(void *, int, void *);
extern int synth_add_aux_input(void *, int, void *);
extern int synth_voice_parameter(void *, int, void *);
extern int synth_rate_parameter(void *, int, void *);
extern int synth_output_parameter(void *, int, void *);

#define PUT_COMMAND(cursor, first, second) { \
    AudioCommand *packet = (cursor)++; \
    packet->words[0] = (first); \
    packet->words[1] = (second); \
}

#endif
