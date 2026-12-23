#include "audio_stream.h"

void wess_append_payload(void *source, int bytes)
{
    if (!audio_queue_full) {
        if (audio_payload - audio_write + AUDIO_PAYLOAD_BYTES >= bytes) {
            wess_copy_payload_bytes(audio_write, source, bytes);
            audio_write += bytes;
        } else {
            /* Drop only the opcode. Earlier payload fragments stay written. */
            if (audio_queue_count > 0) audio_queue_count--;
            audio_queue_full = 1;
        }
    }
}
