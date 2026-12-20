#include "audio_bank_stream.h"

/* The adjacent seek writes this cursor. No direct caller is known. */
int wess_stream_cursor(AudioStream *stream)
{
    return (int)stream->cursor;
}
