#include "audio_synth.h"

extern void synth_init_output(SynthFilter *);
extern void synth_init_aux_bus(SynthAux *, void *, int);
extern void synth_init_main_bus(void *, void *, int);
extern void synth_init_sample_filter(void *, AudioDma (*)(void *), void *);
extern int synth_sample_parameter(void *, int, void *);
extern void synth_init_rate_filter(void *, void *);
extern int synth_rate_parameter(void *, int, void *);
extern void synth_init_voice_filter(void *, void *);
extern int synth_voice_parameter(void *, int, void *);
extern int synth_add_aux_input(void *, int, void *);
extern int synth_output_parameter(void *, int, void *);

#define ALLOC(count, size) ((void *)audio_arena_allocate(0, 0, heap, (count), (size)))

void synth_build_graph(void *storage, SynthConfig *config)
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
    synth_init_output(output);
    synth->output = output;
    synth->aux = ALLOC(1, sizeof(SynthAux));
    synth->field40 = 1;
    inputs = ALLOC(config->voiceUnits, sizeof(void *));
    synth_init_aux_bus(synth->aux, inputs, config->voiceUnits);
    synth->mainBus = ALLOC(1, sizeof(SynthBus));
    inputs = ALLOC(config->voiceUnits, sizeof(void *));
    synth_init_main_bus(synth->mainBus, inputs, config->voiceUnits);
    if (config->mode)
        synth_attach_effect(synth, 0, config, heap);
    else
        synth_add_main_input(synth->mainBus, SYNTH_ADD_INPUT, synth->aux);

    synth->available.next = 0;
    synth->available.prev = 0;
    synth->pending.next = 0;
    synth->pending.prev = 0;
    synth->active.next = 0;
    synth->active.prev = 0;
    units = ALLOC(config->voiceUnits, sizeof(VoiceUnit));
    for (i = 0; i < config->voiceUnits; i++) {
        VoiceUnit *unit = &units[i];
        audio_insert_after(unit, &synth->available);
        unit->voice = 0;
        synth_init_sample_filter(unit->sampleFilter, synth->createDma, heap);
        synth_sample_parameter(unit->sampleFilter, SYNTH_SET_INPUT, 0);
        synth_init_rate_filter(unit->rateFilter, heap);
        synth_rate_parameter(unit->rateFilter, SYNTH_SET_INPUT, unit->sampleFilter);
        synth_init_voice_filter(unit->voiceFilter, heap);
        synth_voice_parameter(unit->voiceFilter, SYNTH_SET_INPUT, unit->rateFilter);
        synth_add_aux_input(synth->aux, SYNTH_ADD_INPUT, unit->voiceFilter);
        unit->filter = (SynthFilter *)unit->voiceFilter;
    }
    synth_output_parameter(output, SYNTH_SET_INPUT, synth->mainBus);
    updates = ALLOC(config->updateSlots, sizeof(SynthUpdate));
    synth->freeUpdates = 0;
    for (i = 0; i < config->updateSlots; i++) {
        updates[i].next = synth->freeUpdates;
        synth->freeUpdates = &updates[i];
    }
    synth->heap = heap;
}
