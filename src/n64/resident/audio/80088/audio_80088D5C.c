#include "audio_synth.h"

void alLink(void *address, void *after)
{
    PairLink *node = address;
    PairLink *prev = after;
    node->next = prev->next;
    node->prev = prev;
    if (prev->next)
        prev->next->prev = node;
    prev->next = node;
}
