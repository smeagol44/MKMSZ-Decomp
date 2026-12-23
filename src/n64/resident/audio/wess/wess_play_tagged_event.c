#include "sequence.h"

void wess_play_tagged_event(int id, int tag)
{
    wess_claim_slot(sequence_state->table->entries + id, id, tag, 0, 0);
}

void wess_play_tagged_event_with_params(int id, int tag, int paramsAddress)
{
    wess_claim_slot(sequence_state->table->entries + id, id, tag, 0, paramsAddress);
}
