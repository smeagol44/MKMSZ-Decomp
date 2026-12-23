/* Effect actors built from a resource package, and mirrored companions. */
#include "actors.h"
#include "floor_search.h"
#include "action_calls.h"
#include "target_access.h"
#include "restart.h"

extern int random_spread(int);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern byte field_800B12A0[];
extern FloorSearchRow *scene_floors;
extern int D_802909E8;
extern int D_802C0FF4;
extern int D_800C244C;
extern int D_802E8224;
extern int D_802909F0;
extern void model_run_xz_quads(void);
extern void model_run_xy_quads(void);
extern int random_permille(int);
extern int texture_acquire(short, short);
extern void texture_release(int);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern void actor_list_insert(Actor *, Actor **);
extern Actor *actor_from_selector(u32 *entry, int arg, byte *base, int flags);
extern byte *pickup_resources;
void animate_mirrored_companion(void);
extern int mirror_frame_ticks;
extern int return_zero(void);
extern Actor *actor_alloc(void);
extern void actor_copy(Actor *, Actor *);
extern byte field_800B1A24[];
extern int texture_mode;
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;
/* Everything after the list link. */
typedef struct { u32 words[0x114 / 4]; } ActorBody;
#define BODY(a) (*(ActorBody *)&TARGET_RECORD(Actor, a)->owner)
#define OWN TARGET_RECORD(Actor, g_current_controller->actor)

void model_request_floor_and_xy_quads(int red, int green, int blue, int radius, int xy_steps)
{
    int x = g_current_controller->arg0;
    int y = (int)g_current_controller->arg1;
    int z = g_current_controller->args[0];
    short idx = find_floor_by_span(0, x >> 8, y >> 8);
    /* The ground layer is optional. The XY layer gets the original
     * position after one tick even if the projection was skipped. */
    if (idx != -1) {
        D_802C0FF4 = 4;
        D_800C244C = -8;
        D_802909E8 = radius;
        D_802E8224 = 6;
        D_802909F0 = 0x18;
        g_current_controller->arg0 = x;
        g_current_controller->arg1 = (struct Pickup *)((u32)scene_floors[idx].y << 8);
        g_current_controller->args[0] = z;
        g_current_controller->args[2] = red;
        g_current_controller->args[3] = green;
        g_current_controller->args[4] = blue;
        controller_clone_alloc(0x15, model_run_xz_quads);
    }
    controller_wait(1);
    D_802C0FF4 = 2;
    D_800C244C = -1;
    D_802909E8 = radius;
    D_802E8224 = xy_steps;
    g_current_controller->arg0 = x;
    g_current_controller->arg1 = (struct Pickup *)y;
    g_current_controller->args[0] = z;
    g_current_controller->args[2] = red;
    g_current_controller->args[3] = green;
    g_current_controller->args[4] = blue;
    controller_clone_alloc(0x15, model_run_xy_quads);
}

void effect_poll_stub_forever(void)
{
    /* o32 scratch at sp+0x10..+0x17. Only the first word is written. */
    int result[2];
    for (;;) {
        result[0] = return_zero();
        controller_wait(6);
    }
}

void actor_mirror_copy_process(void)
{
    u32 dx = g_current_controller->args[6];
    u32 dy = g_current_controller->args[7];
    Actor *source = g_current_controller->actor;
    Actor *copy = actor_alloc();
    if (!copy)
        controller_exit_current();
    actor_copy(copy, g_current_controller->actor);
    actor_list_insert(copy, &active_actors);

    for (;;) {
        /* Preserve the list link created at insertion. */
        __builtin_memcpy((byte *)copy + 4, (byte *)source + 4, sizeof(Actor) - 4);
        copy->x += dx;
        copy->y += dy;
        controller_wait(2);
    }
}

int effect_create_package_actor(int index, byte *source, int x, int y, int layer, int flags)
{
    int palette = palette_acquire(source + 4, 0x100, 0);
    int texture;
    u32 *entry;
    if (palette < 0) return 0;
    texture = texture_acquire(0x3C, 0x33);
    if (texture < 0) {
        palette_release(palette);
        return 0;
    }
    entry = (u32 *)pickup_resources + index;
    if (!actor_from_selector(entry, 0, pickup_resources, 1)) {
        palette_release(palette);
        texture_release(texture);
        return 0;
    }
    index = *entry;
    g_current_controller->stream = pickup_resources + index;
    g_current_controller->actor->texture_copy = texture;
    g_current_controller->actor->palette = palette - 0x80;
    g_current_controller->actor->render = 0x1040;
    if ((flags & 0x10) && random_permille(500) == 0x8000) g_current_controller->actor->render += 0x10;
    if ((flags & 0x20) && random_permille(500) == 0x8000) g_current_controller->actor->render += 0x20;
    g_current_controller->actor->x = x;
    g_current_controller->actor->y = y;
    g_current_controller->actor->layer = layer;
    g_current_controller->actor->body_height = 0;
    g_current_controller->actor->flags = 2;
    actor_list_insert(g_current_controller->actor, &active_actors);
    return 1;
}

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

/* All twelve Fire calls supply a fifth stack word. This entry ignores it. */
void effect_burst_pair_in_box(int x0, int x1, int y0, int y1, int unused)
{
    int cx = x0 + ((x1 - x0) >> 1);
    int cy = y0 + ((y1 - y0) >> 1);
    int i;
    g_current_controller->actor = 0;
    effect_create_actor(3, field_800B12A0, cx + random_spread(x1 - x0), cy + random_spread(y1 - y0), 0, 0x30);
    if (g_current_controller->actor) {
        g_current_controller->actor->velocity_y = 0xFFFF2000;
        i = 0;
        do {
            g_current_controller->actor = 0;
            effect_create_actor(3, field_800B12A0, cx + random_spread(x1 - x0), cy + random_spread(y1 - y0), 0, 0x30);
            if (!g_current_controller->actor) break;
            g_current_controller->actor->velocity_y = 0xFFFF2000;
        } while (i-- > 0);
    }
}
