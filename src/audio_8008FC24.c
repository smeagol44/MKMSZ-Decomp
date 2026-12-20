#include "audio_coefficients.h"
extern AudioCommand *func_80092140(void *, short *, int, unsigned, AudioCommand *);
extern int func_80092504(DelayBuffer *, int, int *);
extern int field_800A9010[], field_800A9078[], field_800A9100[];
extern int field_800A9128[], field_800A9150[], field_800A9178[];
extern const double field_800B3F50, field_800B3F58, field_800B3F60;

void synth_init_delay(DelayBuffer *buffer, SynthConfig *config, void *heap)
{
    int *params;
    unsigned short i, j, next;

    synth_init_filter(&buffer->base, 0, synth_effect_parameter, 5);
    buffer->base.pull = func_80092140;
    buffer->setParameter = func_80092504;
    switch (config->mode) {
    case 1: params = field_800A9010; break;
    case 2: params = field_800A9078; break;
    case 5: params = field_800A9100; break;
    case 3: params = field_800A9128; break;
    case 4: params = field_800A9150; break;
    case 6: params = config->params; break;
    default: params = field_800A9178; break;
    }
    buffer->count = params[0];
    buffer->length = params[1];
    buffer->sections = (void *)audio_arena_allocate(0, 0, heap, buffer->count, sizeof(DelaySection));
    buffer->start = audio_arena_allocate(0, 0, heap, buffer->length, 2);
    buffer->cursor = buffer->start;
    next = 2;
    for (j = 0; j < (unsigned)buffer->length; j++)
        ((short *)buffer->start)[j] = 0;

    for (i = 0; i < buffer->count; i++) {
        int initial = 1;
        double scale = field_800B3F50;
        DelaySection *section = &buffer->sections[i];
        section->start = params[next++];
        section->end = params[next++];
        section->fieldA = params[next++];
        section->field8 = params[next++];
        section->fieldC = params[next++];
        if (params[next]) {
            double ratio, length;
            int span;
            section->step = (params[next++] / 1000.0f) * 2.0 / config->outputRate;
            ratio = (float)params[next++] / field_800B3F58;
            span = (unsigned)section->end - section->start;
            length = span;
            if (span < 0)
                length += field_800B3F60;
            section->depth = ratio * length;
            section->phase = 1;
            section->position = 0;
            section->rate = (void *)audio_arena_allocate(0, 0, heap, 1, sizeof(RateFilter));
            section->rate->resampleState = (void *)audio_arena_allocate(0, 0, heap, 1, 0x20);
            section->rate->fraction = 0;
            section->rate->resampleFlags = initial;
        } else {
            section->rate = 0;
            next += 2;
        }
        if (params[next]) {
            section->coefficients = (void *)audio_arena_allocate(0, 0, heap, 1, sizeof(DelayCoefficients));
            section->coefficients->state = (void *)audio_arena_allocate(0, 0, heap, 1, 8);
            section->coefficients->coefficient = params[next++];
            BUILD_COEFFICIENTS(section->coefficients, scale);
        } else {
            section->coefficients = 0;
            next++;
        }
    }
}
