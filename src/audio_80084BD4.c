/* Each table entry has its own address. IDO spills the unused argument. */
#include "actors.h"
extern byte field_800BC9C8;
extern byte field_800BC9C9;

void func_80084BD4(int unused) {}

void func_80084BDC(int unused) {}

void func_80084BE4(void *arg0)
{
    byte temp_v0;

    temp_v0 = (*(byte **)((byte *)arg0 + 0x34))[1];
    (*(byte *)((byte *)arg0 + 0xD)) = temp_v0;
    field_800BC9C8 = temp_v0;
}

void func_80084C00(void *arg0)
{
    byte temp_v0;

    temp_v0 = (*(byte **)((byte *)arg0 + 0x34))[1];
    (*(byte *)((byte *)arg0 + 0xE)) = temp_v0;
    field_800BC9C9 = temp_v0;
}

void func_80084C1C(int unused) {}

void func_80084C24(int unused) {}

void func_80084C2C(int unused) {}

void func_80084C34(int unused) {}

void func_80084C3C(int unused) {}
