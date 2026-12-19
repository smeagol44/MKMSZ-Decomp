extern void func_80083C18(int value);
#include "audio_edit.h"

void func_80083600(void)
{
    if (field_800A7FC0 != 0) {
        if (field_800A7FC4 != 0) {
            func_80083C18(field_800A7FC4);
            field_800A7FC4 = 0;
        }
        field_800A7FC0 = 0;
    }
}
