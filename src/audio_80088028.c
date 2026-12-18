#include "audio_module.h"

int func_80088028(void)
{
    if (!field_800BCE0C) {
        field_800BCE18 = func_80083DEC(field_800BCE04);
        if (!field_800BCE18) {
            func_80087FA0(1);
            return 0;
        }
    }
    field_800BCE0C++;
    return 1;
}
