#include "sequence.h"
extern void func_80080A40(int, int);

void func_8007EF30(int id)
{
    func_80080A40(id, 0);
}

void func_8007EF50(int id, int arg)
{
    func_8007EC4C(sequence_state->table->entries + id * 16, id, 0, 0, arg);
}
