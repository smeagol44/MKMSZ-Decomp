#include "audio_bank_stream.h"
extern AudioStream field_800BA580;

AudioStream *wess_open_rom_stream(void *rom)
{
    field_800BA580.base = (unsigned)rom;
    field_800BA580.cursor = (unsigned)rom;
    return &field_800BA580;
}
