#include "audio_synth.h"
extern const double field_800B3D70, field_800B3D78;

int synth_samples_for_usec(Synth *synth, int usec)
{
    float samples = (float)usec * synth->outputRate / field_800B3D70 + field_800B3D78;
    return (int)samples;
}
