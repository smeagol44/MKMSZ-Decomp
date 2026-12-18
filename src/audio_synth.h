#ifndef MKMSZ_AUDIO_SYNTH_H
#define MKMSZ_AUDIO_SYNTH_H

#include "audio_config.h"
#include "audio_frame.h"

typedef struct {
    unsigned start, cursor, length, fieldC;
} Arena;

typedef struct PairLink {
    struct PairLink *next, *prev;
} PairLink;

typedef AudioCommand *(*SynthPull)(void *, short *, int, unsigned, AudioCommand *);
typedef int (*SynthParam)(void *, int, void *);

typedef struct SynthFilter {
    struct SynthFilter *input;
    SynthPull pull;
    SynthParam param;
    short fieldC, fieldE;
    unsigned type;
} SynthFilter;

typedef struct {
    SynthFilter filter;
    int count, capacity;
    SynthFilter **inputs;
} SynthBus;

typedef struct {
    SynthBus bus;
    unsigned data[11];
} SynthAux;

typedef struct VoiceUnit {
    PairLink link;
    SynthVoice *voice;
    SynthFilter *filter;
    unsigned char data10[0x48];
    unsigned char data58[0x34];
    unsigned char data8C[0x4C];
    unsigned delay;
} VoiceUnit;

typedef struct Link {
    struct Link *next;
    unsigned sample;
    short type;
    unsigned short fieldA;
    union {
        int integer;
        float rate;
        VoiceUnit *unit;
    } value;
    union {
        int duration;
        struct {
            unsigned short field10;
            unsigned char field12, field13;
        } start;
    } data;
    int field14;
    void *field18;
} Link;

typedef struct {
    AudioPlayer *players;
    PairLink available, active, pending;
    unsigned nextSample, sample;
    AudioDma (*createDma)(void *);
    void *heap;
    Link *head;
    SynthBus *field30;
    SynthAux *aux;
    SynthFilter *output;
    int count, field40, outputRate, frameSize;
} Synth;

typedef char check_synth[(sizeof(Synth) == 0x4C && sizeof(SynthVoice) == 0x1C &&
                          sizeof(VoiceUnit) == 0xDC && sizeof(Link) == 0x1C &&
                          sizeof(SynthAux) == 0x4C) ? 1 : -1];

extern void *field_800A8210;
extern Link *func_800892BC(void);
extern void func_80089300(Synth *);
extern void func_80089354(Synth *, VoiceUnit *);
extern int func_80089394(Synth *, int);
extern int func_800893DC(Synth *, int);
extern unsigned func_80089428(Synth *, AudioPlayer **);
extern unsigned *func_80089B20(Synth *, short, SynthConfig *, void *);
extern int func_80091E60(void *, int, void *);
extern int func_80088DF0(int, int, void *, int, int);

#endif
