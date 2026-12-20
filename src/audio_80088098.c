#include "audio_module.h"

void wess_release_event_stream(void)
{
    if (field_800BCE0C == 1) wess_close_stream_stub((int)field_800BCE18);
    if (field_800BCE0C > 0) field_800BCE0C--;
}
