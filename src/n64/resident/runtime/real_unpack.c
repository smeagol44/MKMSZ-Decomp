#include "text_format_state.h"

/* Move the binary exponent of a nonzero double to `exponent` and leave a
 * value from 0.5 up to 1 behind. Returns -1 for such a number, 0 for
 * zero, 1 for infinity and 2 for a value that is not a number. */
short real_unpack(short *exponent, unsigned short *parts)
{
    /* Sign, exponent and the first bits of the fraction. */
    unsigned short *top = parts;
    short biased = (*top & 0x7FF0) >> 4;

    if (biased == 0x7FF) {
        *exponent = 0;
        return *top & 0xF || parts[1] || parts[2] || parts[3] ? 2 : 1;
    } else if (biased > 0) {
        *top = *top & 0x800F | 0x3FF0;
        *exponent = biased - 0x3FE;
        return -1;
    } else if (biased < 0) {
        return 2;
    } else {
        *exponent = 0;
        return 0;
    }
}
