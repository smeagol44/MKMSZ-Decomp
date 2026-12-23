/* A floor effect that starts a hold on fighters standing in it.
 *
 * The palette result is tested, the texture failure only releases the
 * palette, and the package actor is not checked. See
 * docs/campaigns/omega/15/omega15-shared.md. */
#include "action_calls.h"
#include "target_access.h"
extern byte *field_80291C10, field_800B1A24[];
extern short field_802E7DE8;
extern int field_802C0FF0;
/* The leading words of a scene floor, with its points from one end
 * to the other. */
typedef struct {
    int x, y, z, count;
    struct { short dx, dy, dz, w; } points[21];
} FloorPoints;
extern FloorPoints *scene_floors;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);
extern void emit_particles_at_snapshot(void), reaction_ice_floor_hold(void);
extern void sfx_play_panned(int, int, int);

#define MADE TARGET_RECORD(Actor, actor)

void special_ice_floor_hold(void)
{
    Actor *source, *actor, *other;
    Controller *target, *found, *child;
    byte *base;
    FloorPoints *floor;
    u32 *selector;
    int palette, texture;
    int past_first, past_last;
    short index, pass, floor_index;

    target = 0;
    field_802E7DE8 = 1;
    source = g_current_controller->actor;
    floor_index = g_current_controller->arg0;
    palette = palette_acquire(field_800B1A24, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x48, 0xC);
    if (texture < 0)
        palette_release(palette);
    base = field_80291C10;
    selector = (u32 *)(base + 0xFCC);
    actor = actor_from_selector(selector, 0, base, 1);
    selector = (u32 *)*selector;
    g_current_controller->stream = field_80291C10 + (u32)selector;
    MADE->palette = palette - 128;
    MADE->texture_copy = texture;
    MADE->render = 0x1040;
    if (random_permille(500) == 0x8000)
        g_current_controller->actor->render |= 0x10;
    MADE->x = source->x + (source->render & 0x10 ? -0x12200 : 0x12200);
    MADE->y = (scene_floors[floor_index].y << 8) + 0xD800;
    floor = &scene_floors[floor_index];
    MADE->layer = field_802C0FF0 + 1;
    past_first = ((floor->x + floor->points[0].dx) << 8) + 0x4800;
    past_first -= MADE->x;
    past_last = ((floor->x + floor->points[floor->count - 1].dx) << 8) - 0x4800;
    past_last = MADE->x - past_last;
    if ((past_first > 0) & (past_last < past_first))
        MADE->x += past_first;
    else if (past_last > 0)
        MADE->x -= past_last;
    MADE->body_height = 0x6C;
    MADE->flags = 0x2002;
    actor_list_insert(actor, &active_actors);
    animation_advance((byte *)actor);
    controller_wait(8);
    animation_advance((byte *)actor);
    controller_wait(8);
    animation_advance((byte *)actor);
    controller_wait(8);
    animation_advance((byte *)actor);
    for (pass = 0; pass < 0xBC; pass++) {
        for (index = 0; index < 4; index++) {
            found = controller_find_masked(index + 2, 0xFFFF);
            if (found && ((found->action != 0x624) & (found->action != 0x503)) &&
                ((found->action != 0x610) & (found->action != 0x502))) {
                other = found->actor;
                if (!(other->flags & 0x100) && !found->airborne_ticks && other->kind != 11 &&
                    other->y == MADE->y - 0xD800 &&
                    (MADE->x - other->x >= 0 ? MADE->x - other->x < 0x4800
                                             : other->x - MADE->x < 0x4800)) {
                    if (found->actor->kind == 12) {
                        target = found;
                        goto shatter;
                    }
                    target = found;
                    target->args[6] = pass;
                    target->args[7] = MADE->x;
                    target->saved_entry = reaction_ice_floor_hold;
                    actor_install_reaction((int)reaction_ice_floor_hold, target);
                }
            }
        }
        controller_wait(2);
        if (target && target->action != 0x624)
            break;
    }
    goto finish;
shatter:
    sfx_play_panned(0x145, 0, sfx_pan_from_view());
    child = controller_clone_alloc(0x28, emit_particles_at_snapshot);
    TARGET_RECORD(Controller, child)->field680 = 8;
    TARGET_RECORD(Controller, child)->field688 = -0x3C00;
    TARGET_RECORD(Controller, child)->field684 = g_current_controller;
finish:
    animation_advance((byte *)actor);
    controller_wait(8);
    animation_advance((byte *)actor);
    controller_wait(8);
    animation_advance((byte *)actor);
    controller_wait(8);
    animation_advance((byte *)actor);
    controller_wait(8);
    field_802E7DE8 = 0;
    actor_list_remove(actor, &active_actors);
    texture_release(texture);
    controller_exit_current();
}
