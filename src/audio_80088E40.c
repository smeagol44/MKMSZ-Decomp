#include "audio_synth.h"

extern void func_80090368(SynthFilter *);
extern void func_800902B0(SynthAux *, void *, int);
extern void func_8009030C(void *, void *, int);
extern void func_80090174(void *, AudioDma (*)(void), void *);
extern int func_80090B90(void *, int, void *);
extern void func_80090224(void *, void *);
extern int func_8009207C(void *, int, void *);
extern void func_800900BC(void *, void *);
extern int func_8009151C(void *, int, void *);
extern int func_80090F9C(SynthAux *, int, void *);
extern int func_80092E20(SynthFilter *, int, void *);

#define ALLOC(count, size) ((void *)func_80088DF0(0, 0, heap, (count), (size)))

void func_80088E40(void *storage, SynthConfig *config)
{
    Synth *synth = storage;
    void *heap = config->heap;
    SynthFilter *output;
    VoiceUnit *units;
    Link *updates;
    void *inputs;
    int i;

    synth->players = 0;
    synth->count = config->count4;
    synth->sample = 0;
    synth->nextSample = 0;
    synth->outputRate = config->outputRate;
    synth->frameSize = 160;
    synth->createDma = config->createDma;

    output = ALLOC(1, 0x1C);
    func_80090368(output);
    synth->output = output;
    synth->aux = ALLOC(1, sizeof(SynthAux));
    synth->field40 = 1;
    inputs = ALLOC(config->count4, sizeof(void *));
    func_800902B0(synth->aux, inputs, config->count4);
    synth->field30 = ALLOC(1, 0x20);
    inputs = ALLOC(config->count4, sizeof(void *));
    func_8009030C(synth->field30, inputs, config->count4);
    if (config->mode)
        func_80089B20(synth, 0, config, heap);
    else
        func_80091E60(synth->field30, 2, synth->aux);

    synth->available.next = 0;
    synth->available.prev = 0;
    synth->pending.next = 0;
    synth->pending.prev = 0;
    synth->active.next = 0;
    synth->active.prev = 0;
    units = ALLOC(config->count4, sizeof(VoiceUnit));
    for (i = 0; i < config->count4; i++) {
        VoiceUnit *unit = &units[i];
        func_80088D5C(unit, &synth->available);
        unit->voice = 0;
        func_80090174(unit->data10, synth->createDma, heap);
        func_80090B90(unit->data10, 1, 0);
        func_80090224(unit->data58, heap);
        func_8009207C(unit->data58, 1, unit->data10);
        func_800900BC(unit->data8C, heap);
        func_8009151C(unit->data8C, 1, unit->data58);
        func_80090F9C(synth->aux, 2, unit->data8C);
        unit->filter = (SynthFilter *)unit->data8C;
    }
    func_80092E20(output, 1, synth->field30);
    updates = ALLOC(config->count8, sizeof(Link));
    synth->head = 0;
    for (i = 0; i < config->count8; i++) {
        updates[i].next = synth->head;
        synth->head = &updates[i];
    }
    synth->heap = heap;
}
