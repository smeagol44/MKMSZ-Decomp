#ifndef MKMSZ_AUDIO_FILTER_H
#define MKMSZ_AUDIO_FILTER_H

#include "audio_synth.h"

typedef struct {
    SynthFilter base;
    void *field14, *field18;
    unsigned start, end, loops;
    void *field28;
    int field2C;
    AudioDma dma;
    void *context;
    unsigned field38, field3C, field40, address;
} SampleFilter;

typedef struct {
    SynthFilter base;
    void *field14;
    float rate;
    int field1C;
    float field20;
    int field24, field28, field2C, field30;
} RateFilter;

typedef struct {
    SynthFilter base;
    void *field14;
    short field18, field1A, field1C, field1E;
    short field20, field22, field24, field26;
    short field28, field2A, field2C, field2E;
    int field30, field34, field38;
    Link *head, *tail;
    int field44, field48;
} VoiceFilter;

typedef struct {
    SynthFilter base;
    void *address;
    int field18;
} OutputFilter;

typedef char check_filters[(sizeof(SynthFilter) == 0x14 && sizeof(SynthBus) == 0x20 &&
                            sizeof(SampleFilter) == 0x48 && sizeof(RateFilter) == 0x34 &&
                            sizeof(VoiceFilter) == 0x4C && sizeof(OutputFilter) == 0x1C) ? 1 : -1];

extern void func_80091D00(SynthFilter *, SynthPull, SynthParam, unsigned);
extern AudioCommand *func_800903B0(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *func_800907F4(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *func_80090EC0(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *func_80090FD0(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *func_80091D20(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *func_80091E90(void *, short *, int, unsigned, AudioCommand *);
extern AudioCommand *func_80092D20(void *, short *, int, unsigned, AudioCommand *);

extern int func_80090B90(void *, int, void *);
extern int func_80090F9C(void *, int, void *);
extern int func_8009151C(void *, int, void *);
extern int func_8009207C(void *, int, void *);
extern int func_80092E20(void *, int, void *);

#define PUT_COMMAND(cursor, first, second) { \
    AudioCommand *packet = (cursor)++; \
    packet->words[0] = (first); \
    packet->words[1] = (second); \
}

#endif
