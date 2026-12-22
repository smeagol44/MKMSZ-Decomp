/* Excluded trial. Failed selector construction does not prevent the
 * resource reads at exit. See docs/campaigns/omega/13/omega13-stages.md. */
#include "action_calls.h"

extern byte *field_802E72C4;
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern void palette_release(short), texture_release(int), sfx_play_panned(int, int, int);

#define SELF g_current_controller
#define CHILD SELF->actor
#include "triples.h"
extern int field_802E83D8, field_802F5E24;
extern volatile int field_802C0CE8;
extern ParticleEmitter field_802F5C98;
extern void func_8004E904(void), func_802ECFE4(void);
extern int func_8002E1FC(Controller *, u16 *);
extern void controller_remove_masked(u16, u16);

#define EMITTER field_802F5C98
#define ABS(n) ((n) >= 0 ? (n) : -(n))

void func_802ED364(void)
{
    Actor *monk;
    int palette, texture;
    u32 *table;
    short tick;
    u16 damage;
    register int palette_offset __asm__("$4");

    monk = CHILD;
    damage = (difficulty + 2) * 4;
    palette_offset = 0x1098C;
    palette = palette_acquire(field_802E72C4 + palette_offset, 256, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(104, 102);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    table = (u32 *)field_802E72C4;
    if (actor_from_selector(&table[10], 0, field_802E72C4, 1)) {
        register u32 stream __asm__("$6") = table[10];
        SELF->stream = field_802E72C4 + stream;
        CHILD->texture_copy = texture;
        CHILD->palette = palette - 128;
        CHILD->render = 0x40;
        if (SELF->arg0 ? player_actor->x < monk->x : monk->x > field_802E83D8)
            CHILD->render += 0x10;
        CHILD->x = monk->x;
        CHILD->y = monk->y + 0x1900;
        CHILD->z = monk->z - 1;
        CHILD->layer = monk->layer;
        CHILD->fieldD8 = 108;
        CHILD->flags = 0x2002;
        actor_list_insert(CHILD, &active_actors);
        if (field_802C0CE8 - field_802F5E24 > 30) {
            field_802F5E24 = field_802C0CE8;
            if (SELF->arg0) {
                func_8002E1FC(g_player_controller, &damage);
                g_player_controller->args[6] = monk->x;
                g_player_controller->saved_entry = func_8004E904;
                actor_install_reaction((int)func_8004E904, g_player_controller);
                sfx_play_panned(0xC7, 0, func_80064FA4());
            }
            EMITTER.limits[0] = ABS(EMITTER.limits[0]);
            EMITTER.bounce_y = SELF->args[0];
            EMITTER.values[0] = -ABS((int)EMITTER.values[0]);
            EMITTER.x = (monk->x >> 8) + 70;
            EMITTER.y = (monk->y >> 8) - 128;
            EMITTER.z = 0;
            if (CHILD->render & 0x10) {
                EMITTER.limits[0] = -ABS(EMITTER.limits[0]);
                EMITTER.values[0] = ABS(EMITTER.values[0]);
                EMITTER.x = (monk->x >> 8) - 70;
            }
            SELF->arg0 = (int)&EMITTER;
            SELF->records = (struct Pickup *)20;
            controller_remove_masked(0x54, 0xFFFF);
            controller_clone_alloc(0x54, func_802ECFE4);
        }
        animation_rate_init(2);
        for (tick = 0; tick < 16 && SELF->args[5]; tick++) {
            CHILD->x = monk->x;
            CHILD->y = monk->y + 0x1900;
            animation_rate_advance();
            controller_wait(2);
        }
        actor_list_remove(CHILD, &active_actors);
    }
    texture_release((short)CHILD->texture_copy);
    palette_release(CHILD->palette + 128);
    if (SELF->args[5])
        ((Controller *)SELF->args[5])->args[4] = 0;
    controller_exit_current();
}
