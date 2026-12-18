#include "audio_delay.h"

extern const double field_800B40E0;

AudioCommand *func_800926F4(DelayBuffer *buffer, DelaySection *section, int dest, int frames,
                           AudioCommand *commands)
{
    int length, count, align;
    unsigned address;
    float ratio, total, delta;

    if (section->rate) {
        length = section->end - section->start;
        delta = func_80092C88(section, frames) / length;
        ratio = field_800B40E0 - (int)(delta * 32768.0f) / 32768.0f;
        total = section->rate->field20 + ratio * frames;
        count = (int)total;
        section->rate->field20 = total - count;
        address = buffer->cursor + (section->position - section->end) * 2;
        align = ((int)address & 7) >> 1;
        commands = func_8009290C(buffer, address - align * 2, 0x280, count + align, commands);
        PUT_COMMAND(commands, (align * 2) | 0x08000280, ((unsigned)dest << 16) | ((frames * 2) & 0xFFFF));
        PUT_COMMAND(commands, (0x05000000 | ((section->rate->field24 & 0xFF) << 16)) |
                    ((int)(ratio * 32768.0f) & 0xFFFF),
                    func_8008FAC0(section->rate->field14));
        section->rate->field24 = 0;
        section->position += count - frames;
    } else {
        commands = func_8009290C(buffer, buffer->cursor - section->end * 2, dest, frames, commands);
    }
    return commands;
}
