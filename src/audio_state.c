#include "sequence.h"
extern int field_800A7F84, field_800A7F88;

SequenceState *func_8007DD54(void)
{
    return sequence_state;
}

int func_8007DD64(void)
{
    if (!field_800A7F84) return 0;
    return 1;
}

int func_8007DD88(void)
{
    if (!field_800A7F88) return 0;
    return 1;
}
