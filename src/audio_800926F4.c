#include "audio_delay.h"

extern const double field_800B40E0;

AudioCommand *synth_pull_delay_section(DelayBuffer *buffer, DelaySection *section, int dest, int frames,
                           AudioCommand *commands)
{
    int length, count, align;
    unsigned address;
    float ratio, total, delta;

    if (section->rate) {
        length = section->end - section->start;
        delta = synth_advance_delay_phase(section, frames) / length;
        ratio = field_800B40E0 - (int)(delta * 32768.0f) / 32768.0f;
        total = section->rate->fraction + ratio * frames;
        count = (int)total;
        section->rate->fraction = total - count;
        address = buffer->cursor + (section->position - section->end) * 2;
        align = ((int)address & 7) >> 1;
        commands = synth_load_delay_ring(buffer, address - align * 2, 0x280, count + align, commands);
        PUT_COMMAND(commands, (align * 2) | 0x08000280, ((unsigned)dest << 16) | ((frames * 2) & 0xFFFF));
        PUT_COMMAND(commands, (0x05000000 | ((section->rate->resampleFlags & 0xFF) << 16)) |
                    ((int)(ratio * 32768.0f) & 0xFFFF),
                    func_8008FAC0(section->rate->resampleState));
        section->rate->resampleFlags = 0;
        section->position += count - frames;
    } else {
        commands = synth_load_delay_ring(buffer, buffer->cursor - section->end * 2, dest, frames, commands);
    }
    return commands;
}
