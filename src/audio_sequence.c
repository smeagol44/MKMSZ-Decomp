#include "sequence.h"

void func_80080A40(int id, int arg)
{
    func_8007EC4C(sequence_state->table->entries + id * 16, id, arg, 0, 0);
}

void func_80080A88(int id, int arg, int extra)
{
    func_8007EC4C(sequence_state->table->entries + id * 16, id, arg, 0, extra);
}
