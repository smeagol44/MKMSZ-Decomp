#include "audio_bank_stream.h"
extern unsigned func_8007CC04(unsigned, void *, unsigned);

unsigned func_80083E00(void *dest, unsigned length, AudioStream *stream)
{
    func_8007CC04(stream->cursor, dest, length);
    stream->cursor += length;
    return length;
}
