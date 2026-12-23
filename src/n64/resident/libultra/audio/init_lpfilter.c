#include "audio_coefficients.h"
extern const double field_800B3F30;

void init_lpfilter(DelayCoefficients *filter)
{
    BUILD_COEFFICIENTS(filter, field_800B3F30);
}
