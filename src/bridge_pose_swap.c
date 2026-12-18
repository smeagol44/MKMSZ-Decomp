#include "action_calls.h"

typedef struct { int words[18]; } Pose;
extern byte *field_80112014;
extern int *field_802C1A00[], *field_802E82A0[];
extern Pose *field_802ECD70;

void func_8006FFC8(void)
{
    /* Keep the two distinct temporaries in the original copy-out registers. */
    register int tmp __asm__("$5");
    register int other __asm__("$4");
    byte *scratch = field_80112014;
    int *first, *second;

    __builtin_memcpy(scratch, &field_802ECD70[9], sizeof(Pose));
    __builtin_memcpy(&field_802ECD70[9], &field_802ECD70[31], sizeof(Pose));
    __builtin_memcpy(&field_802ECD70[31], scratch, sizeof(Pose));
    first = field_802C1A00[0];
    second = field_802E82A0[0];
    tmp = first[9];
    first[9] = first[31];
    first[31] = tmp;
    other = second[9];
    second[9] = second[31];
    second[31] = other;
}
