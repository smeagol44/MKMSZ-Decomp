#include "audio_synth.h"


void alUnlink(void *address)
{
    if (((PairLink *)address)->next) ((PairLink *)address)->next->prev = ((PairLink *)address)->prev;
    if (((PairLink *)address)->prev) ((PairLink *)address)->prev->next = ((PairLink *)address)->next;
}
