#include "actors.h"
extern int func_8007DD88(void);
extern byte field_800A81EC;
extern byte field_800A81F0;

byte func_8007FA00(void)
{
    if (func_8007DD88() == 0) {
        return 0U;
    }
    return field_800A81EC;
}

byte func_8007FA38(void)
{
    if (func_8007DD88() == 0) {
        return 0U;
    }
    return field_800A81F0;
}
