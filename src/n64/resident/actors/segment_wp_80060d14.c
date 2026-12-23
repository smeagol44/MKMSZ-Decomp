#include "action_calls.h"
#include "target_access.h"
#include "restart.h"
extern Actor *actor_alloc(void);
void animate_mirrored_companion(void);
extern byte field_800B1A24[];
extern int texture_mode;
extern int effect_spawn_x, effect_spawn_y, effect_spawn_z;
extern int palette_acquire(byte *source, short count, short mode);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

/* Everything after the list link. */
typedef struct { u32 words[0x114 / 4]; } ActorBody;
#define BODY(a) (*(ActorBody *)&TARGET_RECORD(Actor, a)->owner)
#define OWN TARGET_RECORD(Actor, g_current_controller->actor)
extern int mirror_frame_ticks;

/* Builds the pair for the process below. Neither actor allocation is
 * checked. See docs/campaigns/omega/15/omega15-shared.md. */
void effect_create_mirrored_pair(void)
{
    int palette, texture;
    u32 *selector;
    byte *base;
    Actor *mirror;

    texture_mode = 1;
    base = (byte *)g_current_controller->args[6];
    texture = texture_acquire(0x50, 0x50);
    if (texture < 0)
        controller_exit_current();
    selector = (u32 *)(base + (u32)(g_current_controller->stream + g_current_controller->args[7] * 4));
    palette = palette_acquire(field_800B1A24, 0x100, 0);
    if (palette < 0) {
        texture_release(texture);
        controller_exit_current();
    }
    actor_from_selector(selector, 0, base, 1);
    mirror = actor_alloc();
    OWN->texture_copy = texture;
    OWN->palette = palette - 128;
    OWN->x = effect_spawn_x;
    OWN->y = effect_spawn_y;
    OWN->z = effect_spawn_z + 0x80;
    OWN->heading_x = g_player_controller->actor->heading_x;
    OWN->yaw = g_player_controller->actor->yaw;
    OWN->heading_z = g_player_controller->actor->heading_z;
    g_current_controller->floor_y = 0xE000;
    OWN->render = 0x40;
    OWN->flags = 0x2002;
    OWN->body_height = 0x6C;
    OWN->channels[0][0] = OWN->channels[0][1] = OWN->channels[0][2] = OWN->channels[0][3] =
        OWN->channels[1][0] = OWN->channels[1][1] = OWN->channels[1][2] = OWN->channels[1][3] =
        OWN->channels[2][0] = OWN->channels[2][1] = OWN->channels[2][2] = OWN->channels[2][3] = -1;
    OWN->layer = player_actor->layer;
    *(short *)&OWN->draw_priority = -1;
    selector = (u32 *)*selector;
    g_current_controller->stream = base + (u32)selector;
    BODY(mirror) = BODY(g_current_controller->actor);
    actor_list_insert(mirror, &active_actors);
    actor_list_insert(g_current_controller->actor, &active_actors);
    g_current_controller->args[6] = (u32)mirror;
    RESUME_WITH_TARGET(animate_mirrored_companion);
}

/* The constructor replaces inherited +714 with the second actor.
 * Both actors borrow one texture. Save its ID before either free. */
void animate_mirrored_companion(void)
{
    int ticks = mirror_frame_ticks;
    Actor *mirror = (Actor *)g_current_controller->args[6];
    Bounds *bounds;
    int texture;

    if (*(u32 *)g_current_controller->stream) {
        do {
            animation_advance((byte *)g_current_controller->actor);
            /* Preserve the list link. The bounds pointer still addresses
             * the primary's local bounds after the payload copy. */
            __builtin_memcpy((byte *)mirror + 4,
                             (byte *)g_current_controller->actor + 4, sizeof(Actor) - 4);
            bounds = mirror->bounds;
            mirror->x = (u32)mirror->x + ((u32)bounds->dx << 9);
            mirror->previous_x = (u32)mirror->previous_x + ((u32)bounds->dx << 9);
            mirror->render |= 0x10;
            mirror->frame_pending = 0;
            controller_wait((u16)ticks);
        } while (*(u32 *)g_current_controller->stream);
    }
    texture = (short)g_current_controller->actor->texture_copy;
    actor_list_remove(g_current_controller->actor, &active_actors);
    actor_list_remove(mirror, &active_actors);
    controller_wait(2);
    texture_release(texture);
    controller_exit_current();
}
