#include "audio_module.h"

int func_80088500(void *state, void *rom)
{
    int size = 0;

    field_800BCE04 = rom;
    field_800BCE00 = state;
    if (field_800BCE00) {
        if (!func_80088028()) {
            func_80087FA0(1);
            return 0;
        }
        if (func_80083E54(field_800BCE18, 0, 0)) {
            func_80087FA0(3);
            return 0;
        }
        if (func_80083E00(&field_800BCDE0, sizeof(ModuleHeader), field_800BCE18) != sizeof(ModuleHeader)) {
            func_80087FA0(2);
            return 0;
        }
        size = field_800BCDE0.size;
        func_80088098();
    }
    return size;
}
