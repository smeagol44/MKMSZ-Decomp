#include "audio_edit.h"

int func_80083650(void)
{
    return field_800A7FC4;
}

int func_80083660(void)
{
    return field_800A7FC8;
}

void func_80083670(int words, int first, int second, int last)
{
    field_800A7FB0 = words;
    field_800A7FB4 = first;
    field_800A7FB8 = second;
    field_800A7FBC = last;
}
