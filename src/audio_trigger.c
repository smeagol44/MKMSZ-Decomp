#include "sequence.h"
extern void wess_play_tagged_event(int, int);

void wess_play_event(int id)
{
    wess_play_tagged_event(id, 0);
}

void wess_play_event_with_params(int id, int paramsAddress)
{
    wess_claim_slot(sequence_state->table->entries + id, id, 0, 0, paramsAddress);
}
