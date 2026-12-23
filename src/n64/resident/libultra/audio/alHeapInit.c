#include "audio_synth.h"

typedef unsigned int u32;

void alHeapInit(void *storage, u32 address, u32 length)
{
    Arena *arena = storage;
    int pad = 16 - (address & 15);
    if (pad != 16) arena->start = address + pad;
    else arena->start = address;
    arena->length = length;
    arena->fieldC = 0;
    arena->cursor = arena->start;
}
