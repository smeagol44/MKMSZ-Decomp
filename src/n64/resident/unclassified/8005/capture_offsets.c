#include "action_calls.h"

extern short field_802E83E0;
extern short field_800ED8D0[];

/* The index counts halfwords. Convert the wrapped differences to signed
 * pixel offsets on the o32 target before applying the facing correction. */
void debug_adjust_throw_offset(Actor *origin, u32 *index)
{
    do {
        field_802E83E0 = 0x30;
        controller_wait(1);
        if (*g_player_controller->input & 0x8000)
            field_802C194C->actor->x -= 0x100u;
        if (*g_player_controller->input & 0x2000)
            field_802C194C->actor->x += 0x100u;
        if (*g_player_controller->input & 0x1000)
            field_802C194C->actor->y -= 0x100u;
        if (*g_player_controller->input & 0x4000)
            field_802C194C->actor->y += 0x100u;
    } while (!(*g_player_controller->input & 8));

    field_800ED8D0[*index] = (int)((u32)origin->x - field_802C194C->actor->x) >> 8;
    if (!(field_802C194C->actor->render & 0x10))
        field_800ED8D0[*index] = -field_800ED8D0[*index];
    field_800ED8D0[*index + 1] = (int)((u32)field_802C194C->actor->y - origin->y) >> 8;
    *index += 2;
    controller_wait(30);
}
