#include "audio_synth.h"

void audio_insert_after(void *address, void *after)
{
    PairLink *node = address;
    PairLink *prev = after;
    node->next = prev->next;
    node->prev = prev;
    if (prev->next)
        prev->next->prev = node;
    prev->next = node;
}
