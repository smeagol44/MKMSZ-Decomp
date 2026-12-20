#include "audio_decode.h"

void wess_set_decoder(AudioDecode callback)
{
    field_800BA594 = callback;
}
