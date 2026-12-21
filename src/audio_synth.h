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

typedef struct DelayBuffer {
    SynthFilter base;
    unsigned start, cursor;
    int length;
    struct DelaySection *sections;
    unsigned char count, pad25[3];
    int (*setParameter)(struct DelayBuffer *, int, int *);
} DelayBuffer;

typedef struct {
    SynthBus bus;
    DelayBuffer delay;
} SynthAux;

typedef struct VoiceUnit {
    PairLink link;
    SynthVoice *voice;
    SynthFilter *filter;
    unsigned char sampleFilter[0x48];
    unsigned char rateFilter[0x34];
    unsigned char voiceFilter[0x4C];
    unsigned delay;
} VoiceUnit;

/* Dispatch values go to the filter callback. Update types live in
 * the queued record and select a separate payload interpretation. */
enum {
    SYNTH_SET_INPUT = 1,
    SYNTH_ADD_INPUT = 2,
    SYNTH_QUEUE_UPDATE = 3,
    SYNTH_SET_OUTPUT = 6
};
enum {
    SYNTH_RELEASE_UNIT = 0,
    SYNTH_CHANGE_RATE = 7,
    SYNTH_RAMP_LEVEL = 11,
    SYNTH_CONTROL_BYTE = 12,
    SYNTH_START_VOICE = 13,
    SYNTH_STOP_VOICE = 15
};

typedef struct SynthUpdate {
    struct SynthUpdate *next;
    unsigned sample;
    short type;
    short bypass;
    union {
        int integer;
        float rate;
        VoiceUnit *unit;
    } value;
    union {
        int duration;
        struct {
            unsigned short level;
            unsigned char pan, control15;
        } start;
    } data;
    int attackSamples;
    void *wave;
} SynthUpdate;

typedef struct {
    AudioPlayer *players;
    PairLink available, active, pending;
    unsigned nextSample, sample;
    AudioDma (*createDma)(void *);
    void *heap;
    SynthUpdate *freeUpdates;
    SynthBus *mainBus;
    SynthAux *aux;
    SynthFilter *output;
    int voiceUnits, field40, outputRate, frameSize;
} Synth;

typedef char check_synth[(sizeof(Synth) == 0x4C && sizeof(SynthVoice) == 0x1C &&
                          sizeof(VoiceUnit) == 0xDC && sizeof(SynthUpdate) == 0x1C &&
                          sizeof(SynthAux) == 0x4C) ? 1 : -1];

extern void *field_800A8210;
extern SynthUpdate *synth_take_update(void);
extern int synth_select_unit(Synth *, VoiceUnit **, short);
extern void synth_collect_pending(Synth *);
extern void synth_defer_unit(Synth *, VoiceUnit *);
extern int synth_samples_for_usec(Synth *, int);
extern int synth_aligned_samples_for_usec(Synth *, int);
extern unsigned synth_next_player(Synth *, AudioPlayer **);
extern DelayBuffer *synth_attach_effect(Synth *, short, SynthConfig *, void *);
extern int synth_add_main_input(void *, int, void *);
extern int audio_arena_allocate(int, int, void *, int, int);

#endif
