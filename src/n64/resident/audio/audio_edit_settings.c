#include "audio_edit.h"

int wess_edit_buffer(void)
{
    return field_800A7FC4;
}

int wess_edit_size(void)
{
    return field_800A7FC8;
}

void wess_set_edit_limits(int labelCapacity, int firstCount, int secondCount, int thirdCount)
{
    field_800A7FB0 = labelCapacity;
    field_800A7FB4 = firstCount;
    field_800A7FB8 = secondCount;
    field_800A7FBC = thirdCount;
}
