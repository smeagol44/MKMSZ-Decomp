#include "audio_stream.h"

void wess_read_payload(void *destination, int bytes)
{
    wess_copy_payload_bytes(destination, audio_read, bytes);
    audio_read += bytes;
}
