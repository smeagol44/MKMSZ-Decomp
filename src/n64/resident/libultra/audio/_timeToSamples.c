#include "audio_synth.h"
extern const double field_800B3D80, field_800B3D88;

int _timeToSamples(Synth *synth, int usec)
{
    float samples = (float)usec * synth->outputRate / field_800B3D80 + field_800B3D88;
    return (int)samples & -16;
}
