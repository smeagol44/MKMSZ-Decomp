#include "action_calls.h"

extern int actor_left_pixels(Actor *), actor_right_pixels(Actor *);
extern int view_offset;
extern u16 field_802909A4;

int func_80049E10(void)
{
    int type = 0x700;
    if (g_current_controller->actor->tag == 2)
        type = 0x800;
    if (!controller_find_masked(type, 0xFFFF))
        return 0x4000;
    return 0x8000;
}

int func_8004CF80(Actor *actor)
{
    if (actor->flags & 2) {
        if ((int)actor->velocity_x < 0) {
            if (actor_right_pixels(actor) <= (int)(-(u32)view_offset - 360))
                return 0x4000;
            return 0x8000;
        }
        if (actor_left_pixels(actor) <= (int)(-(u32)view_offset + 360))
            return 0x8000;
        return 0x4000;
    }
    if ((int)actor->velocity_x < 0) {
        if ((actor->x >> 16) + (short)(actor->dimensions >> 16) >= (short)field_802909A4)
            return 0x8000;
        return 0x4000;
    }
    if ((actor->x >> 16) <= (short)field_802909A4 + 319)
        return 0x8000;
    return 0x4000;
}

int func_8004D18C(void)
{
    if (g_current_controller->opponent->control_flags & 4)
        return 0x8000;
    return 0x4000;
}
