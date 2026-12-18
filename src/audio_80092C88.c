#include "audio_delay.h"

extern const double field_800B40E8, field_800B40F0, field_800B40F8;

float func_80092C88(DelaySection *section, int frames)
{
    float wave, phase;

    phase = section->phase + section->step * frames;
    section->phase = phase;
    if (phase > field_800B40E8)
        phase -= field_800B40F0;
    section->phase = phase;
    wave = phase;
    if (phase < 0) wave = -phase;
    phase = wave - field_800B40F8;
    return section->depth * phase;
}
