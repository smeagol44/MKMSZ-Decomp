/* Two effects of the flying Earth monk. Each acquires a palette and a
 * texture, then builds an actor from the 802E72C4 bank. When the selector
 * finds no free actor the bodies are skipped, but the exit path still reads
 * both handles through the zero actor. Those reads are spelled LEFT. See
 * docs/campaigns/omega/15/omega15-shared.md. */
#include "action_calls.h"
#include "target_access.h"
#include "triples.h"
#include "damage.h"

extern byte *field_802E72C4;
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern void palette_release(short), texture_release(int), sfx_play_panned(int, int, int);

#define SELF g_current_controller
#define CHILD SELF->actor
/* Zero when the selector found no free actor. */
#define LEFT TARGET_RECORD(Actor, SELF->actor)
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
    texture_release((short)LEFT->texture_copy);
    palette_release(LEFT->palette + 128);
    controller_exit_current();
}

extern int field_802E83D8, field_802F5E24;
extern volatile int field_802C0CE8;
extern ParticleEmitter field_802F5C98;
extern void reaction_hazard_hit(void), func_802ECFE4(void);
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
                controller_apply_damage(g_player_controller, &damage);
                g_player_controller->args[6] = monk->x;
                g_player_controller->saved_entry = reaction_hazard_hit;
                actor_install_reaction((int)reaction_hazard_hit, g_player_controller);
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
    texture_release((short)LEFT->texture_copy);
    palette_release(LEFT->palette + 128);
    if (SELF->args[5])
        ((Controller *)SELF->args[5])->args[4] = 0;
    controller_exit_current();
}
