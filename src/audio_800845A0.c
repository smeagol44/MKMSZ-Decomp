#include "audio_stream.h"

void wess_copy_payload_bytes(unsigned char *out, unsigned char *in, int bytes)
{
    while (bytes--) *out++ = *in++;
}
