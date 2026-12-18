#include "resource_calls.h"
#include "stage_storage.h"
#include "actors.h"
typedef struct {
    u32 f0;
    u32 f4;
    int f8;
} Rec;
extern Rec field_800A4410[];
extern void func_80001530(u32, u32 *, int, int);

int func_80065CE0(int i)
{
    if (field_800A4410[i].f8 == 1) {
        func_80001530(field_800A4410[i].f0, (u32 *)field_80112014, 0x400, 2);
        return *(u32 *)field_80112014;
    }
    return field_800A4410[i].f4 - field_800A4410[i].f0;
}
