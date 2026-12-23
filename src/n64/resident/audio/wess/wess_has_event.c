#include "sequence.h"
extern int wess_event_count(void);

int wess_has_event(int id)
{
    if (id < 0 || id >= wess_event_count())
        return 0;
    if (!sequence_state->table->entries[id].tracks)
        return 0;
    return 1;
}
