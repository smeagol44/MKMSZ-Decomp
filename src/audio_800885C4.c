#include "audio_module.h"

int func_800885C4(void *state, void *rom, int keepOpen, int entries, int capacity)
{
    int size = 0;
    unsigned length, copied;

    field_800BCE20 = 0;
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
        field_800BCE08 = field_800BCDE0.count;
        size = field_800BCDE0.size;
        field_800BCE00->table->entries = (unsigned char *)entries;
        if (!field_800BCDE0.encoding) {
            length = field_800BCDE0.size;
            copied = func_80083E00(field_800BCE00->table->entries, length, field_800BCE18);
            if (length != copied) {
                func_80087FA0(2);
                return 0;
            }
            field_800BCE1C = field_800BCDE0.size + sizeof(ModuleHeader);
        } else {
            if (func_80083BB4(field_800BCDE0.encoding, field_800BCE04, sizeof(ModuleHeader),
                             field_800BCE00->table->entries, field_800BCDE0.size) < 0) return 0;
            field_800BCE1C = field_800BCDE0.encodedSize + sizeof(ModuleHeader);
        }
        if (keepOpen != 1) func_80088098();
        field_800BCE20 = 1;
    }
    return size;
}
