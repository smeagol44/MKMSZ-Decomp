#include "audio_synth.h"
extern const double field_800B3D70, field_800B3D78;

int func_80089394(Synth *synth, int usec)
{
    float samples = (float)usec * synth->outputRate / field_800B3D70 + field_800B3D78;
    return (int)samples;
}
