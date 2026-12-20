#include "audio_coefficients.h"
extern const double field_800B3F30;

void synth_init_coefficients(DelayCoefficients *filter)
{
    BUILD_COEFFICIENTS(filter, field_800B3F30);
}
