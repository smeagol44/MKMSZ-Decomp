#include "action_calls.h"
extern int *scene_trigger;

void overlay_prison_func_802F1D34(void)
{
    scene_trigger[0x500 / 4] ^= 1;
    scene_trigger[0x53C / 4] ^= 1;
}
