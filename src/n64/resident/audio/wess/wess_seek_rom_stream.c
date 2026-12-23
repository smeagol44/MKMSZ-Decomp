#include "audio_bank_stream.h"

int wess_seek_rom_stream(AudioStream *stream, unsigned offset, int origin)
{
    if (origin == 0) stream->cursor = stream->base + offset;
    else if (origin == 1) stream->cursor += offset;
    return 0;
}
