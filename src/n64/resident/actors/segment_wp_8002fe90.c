#include "animation_frames.h"

int animation_find_cursor_word(Controller *c, u16 bank, short index, short count)
{
    Actor *a = c->actor;
    int *table = (int *)a->base;
    int *list;
    short i;

    if (bank)
        table = (int *)(a->base + ANIMATION_SECOND_TABLE);
    list = (int *)(a->base + table[index]);
    for (i = 0; i < count; i++) {
        if (c->stream == (byte *)&list[i])
            return i;
    }
    return -1;
}
