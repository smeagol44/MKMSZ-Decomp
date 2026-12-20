#include "audio_delay.h"
extern char field_800B40A0[], field_800B40A4[];
extern void func_8008FB70(char *, char *, int);

#define MIX(gain, a, b) PUT_COMMAND(commands, 0x0C000000 | ((gain) & 0xFFFF), \
                                  ((unsigned)(a) << 16) | ((b) & 0xFFFF))

AudioCommand *synth_pull_delay(void *storage, short *offset, int frames, unsigned sample,
                               AudioCommand *cursor)
{
    DelayBuffer *buffer = storage;
    SynthFilter *input = buffer->base.input;
    AudioCommand *commands = cursor;
    unsigned previous = 0;
    short src, dest;
    short output;
    short index;
    DelaySection *section;
    unsigned start, end;

    output = 0x800;
    if (!input)
        func_8008FB70(field_800B40A0, field_800B40A4, 0x4C);
    commands = input->pull(input, offset, frames, sample, commands);
    src = 0;
    index = 0;
    PUT_COMMAND(commands, 0x08000000, (frames * 2) & 0xFFFF);
    MIX(0xDA83, 0x6C0, 0x6C0);
    MIX(0x5A82, 0x800, 0x6C0);
    commands = synth_save_delay_ring(buffer, buffer->cursor, 0x6C0, frames, commands);
    PUT_COMMAND(commands, 0x02000800, frames * 2);
    dest = 0x140;
    for (; index < buffer->count; index++) {
        section = &buffer->sections[index];
        start = buffer->cursor - section->start * 2;
        end = buffer->cursor - section->end * 2;
        if (start == previous) {
            short temp = dest;
            dest = src;
            src = temp;
        } else {
            commands = synth_load_delay_ring(buffer, start, src, frames, commands);
        }
        commands = synth_pull_delay_section(buffer, section, dest, frames, commands);
        if (section->startToEnd) {
            short gain = section->startToEnd;
            __asm__("" : "=r"(gain) : "0"(gain));
            MIX(gain, src, dest);
            if (!section->rate && !section->coefficients)
                commands = synth_save_delay_ring(buffer, end, dest, frames, commands);
        }
        if (section->endToStart) {
            /* The save arguments stay live while the two mix words are written. */
            AudioCommand *packet;
            register short gain __asm__("$3") = section->endToStart;
            register unsigned header __asm__("$2");
            register DelayBuffer *ring __asm__("$4");
            register unsigned address __asm__("$5");
            register int source __asm__("$6");
            register int count __asm__("$7");
            packet = commands++;
            ring = buffer;
            address = start;
            source = src;
            count = frames;
            __asm__("" : "=r"(gain) : "0"(gain));
            header = 0x0C000000 | (gain & 0xFFFF);
            packet->words[0] = header;
            packet->words[1] = ((unsigned)dest << 16) | (source & 0xFFFF);
            commands = synth_save_delay_ring(ring, address, source, count, commands);
        }
        if (section->coefficients) {
            commands = synth_filter_delay(section->coefficients, dest, frames, commands);
        }
        if (!section->rate)
            commands = synth_save_delay_ring(buffer, end, dest, frames, commands);
        if (section->endToOutput) {
            short gain = section->endToOutput;
            __asm__("" : "=r"(gain) : "0"(gain));
            MIX(gain, dest, 0x800);
        }
        /* The reuse test compares against cursor PLUS the previous end offset. */
        previous = buffer->cursor + section->end * 2;
    }

    buffer->cursor += frames * 2;
    if (buffer->cursor > buffer->start + buffer->length * 2)
        buffer->cursor -= buffer->length * 2;
    PUT_COMMAND(commands, 0x0A000000 | (output & 0xFFFFFF), 0x06C00000 | ((frames * 2) & 0xFFFF));
    return commands;
}
