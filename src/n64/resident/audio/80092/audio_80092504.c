#include "audio_delay.h"
extern const double field_800B40D0, field_800B40D8;

int synth_set_delay_parameter(DelayBuffer *buffer, int mode, int *arg)
{
    int selector = mode - 2;
    int index;
    int field;
    int value;
    /* Keep the selector live through both uses of the signed quotient. */
    __asm__("" :: "r"(selector));
    field = selector / 8;
    __asm__("" :: "r"(field), "r"(selector));
    index = field;
    __asm__("" : "=r"(index) : "0"(index), "r"(selector));
    field = selector - index * 8;
    __asm__("" :: "r"(field), "r"(selector));
    value = *arg;

    switch (field) {
    case 0: buffer->sections[index].start = value & ~7; break;
    case 1: buffer->sections[index].end = value & ~7; break;
    case 3: buffer->sections[index].startToEnd = value; break;
    case 2: buffer->sections[index].endToStart = value; break;
    case 4: buffer->sections[index].endToOutput = value; break;
    case 5:
        buffer->sections[index].step = (value / 1000.0f) * 2.0 / ((Synth *)field_800A8210)->outputRate;
        break;
    case 6: {
        double ratio = (float)value / field_800B40D0;
        int span = (unsigned)buffer->sections[index].end - buffer->sections[index].start;
        double length = span;
        if (span < 0)
            length += field_800B40D8;
        buffer->sections[index].depth = ratio * length;
        break;
    }
    case 7:
        if (buffer->sections[index].coefficients) {
            buffer->sections[index].coefficients->coefficient = value;
            synth_init_coefficients(buffer->sections[index].coefficients);
        }
        break;
    }
    return 0;
}
