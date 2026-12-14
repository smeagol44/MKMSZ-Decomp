#include "sequence.h"

typedef struct {
    int field0;
    void (*callback)(SequenceState *);
} AudioCallbacks;
extern AudioCallbacks *field_800A7FD0, *field_800A7FD4;
extern int field_800A7F88;
extern void func_8007F548(void), func_80083C20(void), func_8007DF84(void);

void func_8007DFD4(void)
{
    if (field_800A7F88) {
        func_8007F548();
        func_80083C20();
        field_800A7FD0->callback(sequence_state);
        field_800A7FD4->callback(sequence_state);
        func_8007DF84();
        field_800A7F88 = 0;
    }
}
