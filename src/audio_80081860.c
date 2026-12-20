#include "sequence.h"

int wess_reserve_event(int id)
{
    if (wess_has_event(id) == 0) {
        return 0;
    }
    return wess_claim_slot(sequence_state->table->entries + id, id, 0, 1, 0);
}
