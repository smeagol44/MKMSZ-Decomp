#include "actors.h"
extern int field_800A600C[];
int func_80075370(int *index, int *count)
{
    int i = *index;
    int old = *count;
    while (i < 9) {
        i++;
        if (field_800A600C[i] != -1) {
            (*count)++;
            *index = i;
            break;
        }
    }
    if (*count == old) return 0x4000;
    return 0x8000;
}
