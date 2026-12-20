#include "audio_frame.h"

int audio_next_task(void)
{
    int task;
    if (!field_800A7F74) return 0;
    task = audio_build_task(field_800BA3E8[field_800A7F6C]);
    field_800A7F70 = field_800BA3E8[field_800A7F6C];
    if (++field_800A7F6C == 3) field_800A7F6C = 0;
    if (task) field_800A7F68 ^= 1;
    return task;
}
