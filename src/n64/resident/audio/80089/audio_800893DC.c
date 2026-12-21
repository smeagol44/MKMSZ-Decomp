#include "audio_synth.h"
extern const double field_800B3D80, field_800B3D88;

int synth_aligned_samples_for_usec(Synth *synth, int usec)
{
    float samples = (float)usec * synth->outputRate / field_800B3D80 + field_800B3D88;
    return (int)samples & -16;
}
