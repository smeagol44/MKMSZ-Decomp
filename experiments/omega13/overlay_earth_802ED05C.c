/* Excluded trial. Failed selector construction does not prevent the
 * resource reads at exit. See docs/campaigns/omega/13/omega13-stages.md. */
#include "action_calls.h"

extern byte *field_802E72C4;
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern void palette_release(short), texture_release(int), sfx_play_panned(int, int, int);

#define SELF g_current_controller
#define CHILD SELF->actor
extern short field_802F5D9C;
extern byte field_802F5D98[];
extern u16 func_8002BA04(int, u16);

void func_802ED05C(void)
{
    Actor *monk = CHILD;
    int palette, texture, offset;
    u32 *table;
    short tick, outcome;
    register int palette_offset __asm__("$4") = 0x1098C;

    palette = palette_acquire(field_802E72C4 + palette_offset, 256, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(110, 24);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    table = (u32 *)field_802E72C4;
    if (actor_from_selector(&table[11], 0, field_802E72C4, 1)) {
        register u32 stream __asm__("$4") = table[11];
        SELF->stream = field_802E72C4 + stream;
        CHILD->texture_copy = texture;
        CHILD->palette = palette - 128;
        CHILD->render = 0x40;
        offset = -0x5500;
        if (monk->x > player_actor->x)
            CHILD->render += 0x10;
        else
            offset = 0x5500;
        CHILD->x = monk->x + offset;
        CHILD->y = monk->y + 0x5000;
        CHILD->z = monk->z - 1;
        CHILD->layer = monk->layer;
        CHILD->fieldD8 = 108;
        CHILD->flags = 0x2002;
        actor_list_insert(CHILD, &active_actors);
        sfx_play_panned(0xC8, 0, func_80064FA4());
        animation_rate_init(1);
        field_802F5D9C = -52;
        outcome = 0x4000;
        for (tick = 0; tick < 8; tick++) {
            if (tick == 1)
                field_802F5D9C = -90;
            if (tick == 2)
                field_802F5D9C = -117;
            if (outcome == 0x4000)
                outcome = func_8002BA04((int)field_802F5D98, 0);
            CHILD->x = monk->x + offset;
            CHILD->y = monk->y + 0x5000;
            animation_rate_advance();
            controller_wait(2);
        }
        actor_list_remove(CHILD, &active_actors);
    }
    texture_release((short)CHILD->texture_copy);
    palette_release(CHILD->palette + 128);
    controller_exit_current();
}
