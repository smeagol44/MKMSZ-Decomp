#include "audio_bank_stream.h"
extern unsigned audio_read_rom_blocking(unsigned, void *, unsigned);

unsigned wess_read_rom_stream(void *dest, unsigned length, AudioStream *stream)
{
    audio_read_rom_blocking(stream->cursor, dest, length);
    stream->cursor += length;
    return length;
}
