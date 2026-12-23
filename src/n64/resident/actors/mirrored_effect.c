/* A falling two-actor effect. The second actor is a horizontally mirrored
 * copy of the first, refreshed every two ticks except for its list link.
 *
 * Neither the package actor nor actor_alloc is checked. Both records can
 * be guest address zero. See docs/campaigns/omega/15/omega15.md. */
#include "action_calls.h"
#include "target_access.h"
extern Actor *actor_alloc(void);
extern int field_800A1610;
extern byte field_800B194C[], field_800B1990[];
extern byte *field_80291C10;
extern int field_802C0FF0;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

/* Everything after the list link. */
typedef struct { u32 words[0x114 / 4]; } ActorBody;
#define BODY(a) (*(ActorBody *)&TARGET_RECORD(Actor, a)->owner)
#define OWN TARGET_RECORD(Actor, g_current_controller->actor)

void effect_fall_mirrored_pair(void)
{
    byte *base;
    int side, offset;
    int palette, texture;
    Actor *source, *copy;
    byte *colors;

    if (field_800A1610 >= 5)
        controller_exit_current();
    source = g_current_controller->actor;
    side = (int)g_current_controller->stream;
    if (source && (source->kind == 0xE ||
                   (source->kind >= 0x14 && source->kind <= 0x18) || source->kind == 0xF))
        colors = field_800B1990;
    else
        colors = field_800B194C;
    palette = palette_acquire(colors + 4, 0x100, 0);
    if (palette < 0)
        controller_exit_current();
    texture = texture_acquire(0x2E, 0x46);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    base = field_80291C10;
    field_800A1610++;
    actor_from_selector((u32 *)(base + 0xF8C), 0, base, 1);
    OWN->texture_copy = texture;
    OWN->x = g_current_controller->args[6];
    OWN->y = g_current_controller->args[7];
    OWN->z = g_current_controller->arg0;
    OWN->velocity_x = -0x20000;
    OWN->render = 0x1040;
    if (side != 0x8000) {
        OWN->velocity_x = 0x20000;
        OWN->render |= 0x10;
    }
    OWN->velocity_y = -0x60000;
    g_current_controller->floor_y = 0xE000;
    OWN->flags = 2;
    OWN->layer = field_802C0FF0 - 1;
    OWN->palette = palette - 128;
    OWN->body_height = 0x6C;
    offset = *(int *)(base + 0xF8C);
    g_current_controller->stream = field_80291C10 + offset;
    actor_list_insert(g_current_controller->actor, &active_actors);
    copy = actor_alloc();
    BODY(copy) = BODY(g_current_controller->actor);
    actor_list_insert(copy, &active_actors);
    TARGET_RECORD(Actor, copy)->render ^= 0x10;
    while ((animation_advance((byte *)g_current_controller->actor) & 3) != 2) {
        BODY(copy) = BODY(g_current_controller->actor);
        TARGET_RECORD(Actor, copy)->render ^= 0x10;
        controller_wait(2);
    }
    actor_list_remove(g_current_controller->actor, &active_actors);
    actor_list_remove(copy, &active_actors);
    texture_release(texture);
    palette_release(palette);
    field_800A1610--;
    controller_exit_current();
}
