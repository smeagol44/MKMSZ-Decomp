#include "sequence.h"
extern int func_80087FEC(void);

int func_8007DDAC(int id)
{
    if (id < 0 || id >= func_80087FEC())
        return 0;
    if (!*(int *)(sequence_state->table->entries + id * 16 + 12))
        return 0;
    return 1;
}
