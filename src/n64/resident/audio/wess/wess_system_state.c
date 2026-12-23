#include "sequence.h"
extern int field_800A7F84, field_800A7F88;

SequenceState *wess_state(void)
{
    return sequence_state;
}

int wess_system_ready(void)
{
    if (!field_800A7F84) return 0;
    return 1;
}

int wess_bank_loaded(void)
{
    if (!field_800A7F88) return 0;
    return 1;
}
