#include "audio_synth.h"

extern void alSaveNew(SynthFilter *);
extern void alAuxBusNew(SynthAux *, void *, int);
extern void alMainBusNew(void *, void *, int);
extern void alLoadNew(void *, AudioDma (*)(void *), void *);
extern int alLoadParam(void *, int, void *);
extern void alResampleNew(void *, void *);
extern int alResampleParam(void *, int, void *);
extern void alEnvmixerNew(void *, void *);
extern int alEnvmixerParam(void *, int, void *);
extern int alAuxBusParam(void *, int, void *);
extern int alSaveParam(void *, int, void *);

#define ALLOC(count, size) ((void *)alHeapDBAlloc(0, 0, heap, (count), (size)))

void alSynNew(void *storage, SynthConfig *config)
{
    Synth *synth = storage;
    void *heap = config->heap;
    SynthFilter *output;
    VoiceUnit *units;
    SynthUpdate *updates;
    void *inputs;
    int i;

    synth->players = 0;
    synth->voiceUnits = config->voiceUnits;
    synth->sample = 0;
    synth->nextSample = 0;
    synth->outputRate = config->outputRate;
    synth->frameSize = 160;
    synth->createDma = config->createDma;

    output = ALLOC(1, 0x1C);
    alSaveNew(output);
    synth->output = output;
    synth->aux = ALLOC(1, sizeof(SynthAux));
    synth->field40 = 1;
    inputs = ALLOC(config->voiceUnits, sizeof(void *));
    alAuxBusNew(synth->aux, inputs, config->voiceUnits);
    synth->mainBus = ALLOC(1, sizeof(SynthBus));
    inputs = ALLOC(config->voiceUnits, sizeof(void *));
    alMainBusNew(synth->mainBus, inputs, config->voiceUnits);
    if (config->mode)
        alSynAllocFX(synth, 0, config, heap);
    else
        alMainBusParam(synth->mainBus, SYNTH_ADD_INPUT, synth->aux);

    synth->available.next = 0;
    synth->available.prev = 0;
    synth->pending.next = 0;
    synth->pending.prev = 0;
    synth->active.next = 0;
    synth->active.prev = 0;
    units = ALLOC(config->voiceUnits, sizeof(VoiceUnit));
    for (i = 0; i < config->voiceUnits; i++) {
        VoiceUnit *unit = &units[i];
        alLink(unit, &synth->available);
        unit->voice = 0;
        alLoadNew(unit->sampleFilter, synth->createDma, heap);
        alLoadParam(unit->sampleFilter, SYNTH_SET_INPUT, 0);
        alResampleNew(unit->rateFilter, heap);
        alResampleParam(unit->rateFilter, SYNTH_SET_INPUT, unit->sampleFilter);
        alEnvmixerNew(unit->voiceFilter, heap);
        alEnvmixerParam(unit->voiceFilter, SYNTH_SET_INPUT, unit->rateFilter);
        alAuxBusParam(synth->aux, SYNTH_ADD_INPUT, unit->voiceFilter);
        unit->filter = (SynthFilter *)unit->voiceFilter;
    }
    alSaveParam(output, SYNTH_SET_INPUT, synth->mainBus);
    updates = ALLOC(config->updateSlots, sizeof(SynthUpdate));
    synth->freeUpdates = 0;
    for (i = 0; i < config->updateSlots; i++) {
        updates[i].next = synth->freeUpdates;
        synth->freeUpdates = &updates[i];
    }
    synth->heap = heap;
}
