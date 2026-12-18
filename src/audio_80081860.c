#include "sequence.h"

int func_80081860(int arg0)
{
    if (func_8007DDAC(arg0) == 0) {
        return 0;
    }
    return func_8007EC4C(sequence_state->table->entries + (arg0 * 0x10), arg0, 0, 1, 0);
}
