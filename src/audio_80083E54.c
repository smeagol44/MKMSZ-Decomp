#include "audio_bank_stream.h"

int func_80083E54(AudioStream *stream, unsigned offset, int origin)
{
    if (origin == 0) stream->cursor = stream->base + offset;
    else if (origin == 1) stream->cursor += offset;
    return 0;
}
