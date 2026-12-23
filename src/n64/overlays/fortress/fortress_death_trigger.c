#include "fortress_lifts.h"

/* Use v1 for the base through the branch. The Y write reloads it. */
void fortress_place_trigger_23(void)
{
    register Trigger *triggers __asm__("$3") = scene_blocks;
    Actor *actor;
    int x;
    triggers[23].width = 0x80;
    triggers[23].height = 0x40;
    actor = g_current_controller->actor;
    x = actor->x >> 8;
    if (actor->render & 0x10)
        x -= 0x3A;
    else
        x += 0x3A;
    triggers[23].x = x;
    scene_blocks[23].y = g_current_controller->actor->y >> 8;
}

extern byte field_800C246F;

void fortress_clear_death_gate(void)
{
    field_800C246F = 0;
}
