#include "audio_read.h"
extern void wess_apply_sfx_level(byte);

void wess_receive_sfx_level(void)
{
    byte value;

    wess_read_payload(&value, 1);
    wess_apply_sfx_level(value);
}
