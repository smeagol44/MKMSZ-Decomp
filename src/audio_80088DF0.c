#include "audio_synth.h"

int audio_arena_allocate(int unused0, int unused1, void *storage, int count, int size)
{
    Arena *arena = storage;
    unsigned bytes = (count * size + 15) & -16;
    unsigned result = 0;

    if (arena->cursor + bytes <= arena->start + arena->length) {
        result = arena->cursor;
        arena->cursor += bytes;
    }
    return result;
}
