#ifndef MKMSZ_AUDIO_COEFFICIENTS_H
#define MKMSZ_AUDIO_COEFFICIENTS_H

#include "audio_delay.h"

/* The installer expands the same calculation with a separate copy of the
 * 16384.0 constant. Both isolated units emit one entry even with -O0. */
#define BUILD_COEFFICIENTS(filter, scale) { \
    int i; \
    DelayCoefficients *coeff = (filter); \
    int coefficient = coeff->coefficient; \
    short half; \
    double factor, value; \
    coeff->flags = 1; \
    half = (short)coefficient >> 1; \
    coeff->commandGain = 0x4000 - half; \
    for (i = 7; i >= 0; i--) \
        coeff->coefficients[i] = 0; \
    factor = (short)half / (scale); \
    value = factor; \
    coeff->coefficients[8] = half; \
    for (i = 9; i < 16; i++) { \
        value *= factor; \
        coeff->coefficients[i] = (short)(value * (scale)); \
    } \
}

#endif
