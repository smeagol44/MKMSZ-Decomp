/* Spawning, culling and removing enemies and auxiliary actors. */
#include "action_calls.h"
#include "actors.h"

extern int sqrt_unsigned_via_float(unsigned int);
extern void controller_wait(int ticks);
extern Controller *controller_find_masked(u16 type, u16 mask);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void enemy_spawn(void);
extern int D_801AE450;
extern int D_800A1684;
extern int D_800A1680;
extern int *D_800BF378;
extern void actor_cull_outside_view(Controller *c);
extern Controller *g_player_controller;
extern void controller_remove(Controller *target);
extern int D_800A1688;
extern int D_800A168C;
typedef struct {
    byte pad0[0x6E0];
    int actor, stream, companion_texture, rope_cooldown, saved_entry, arg0, arg1;
    int args[8];
} SpawnCtl;
extern void D_80071B20(void);
extern SpawnCtl *D_802ECE20;
extern short D_800A5F50;
extern int D_800B9BC0;
extern int D_800B9BC4;
extern int D_800B9BC8;
extern int D_800B9BD4;
extern int D_800B9BD8;
extern int D_802ECD7C;

int combat_any_enemy_has_trait_200(void)
{
    int i;
    Controller *c;
    for (i = 0; i < 4; i++) {
        c = controller_find_masked(i + 2, 0xFFFF);
        if (c && (c->trait_flags & 0x200)) return 0x8000;
    }
    return 0x4000;
}

void auxiliary_spawn_process(void)
{
    Controller *c;
    int *p;
    int t;
    D_801AE450 = 0;
    for (;;) {
    controller_wait(60);
    if (!g_player_controller) continue;
    if (!D_800A1684) continue;
    if (controller_find_masked(3, 0xFFFF)) continue;
    c = g_current_controller;
    c->args[6] = player_actor->x;
    c->args[7] = player_actor->y;
    c->arg0 = player_actor->z + 0x200000;
    p = D_800BF378;
    c->args[6] = p[0] << 8;
    c->args[7] = (p[1] - p[4]) << 8;
    c->arg0 = p[2] << 8;
    t = p[7];
    c->arg1 = 0;
    c->args[0] = 7;
    c->actor = (Actor *)0x22;
    c->stream = 0;
    D_800A1680 = t;
    controller_clone_alloc(3, enemy_spawn);
    controller_wait(60);
    return;
    }
}

/* Clear +6AC on the first eligible minimum. A set flag also selects the
 * fallback decision table at 800061E0. Class five is outside this scan. */
void mark_nearest_enemy_by_x(void)
{
    Controller *c, *best;
    int best_distance, d, i;
    for (;;) {
        controller_wait(60);
        if (!g_player_controller) continue;
        best_distance = 0x7FFFFFFF;
        best = 0;
        for (i = 0; i < 3; i++) {
            c = controller_find_masked(i + 2, 0xFFFF);
            if (!c) continue;
            c->engage_blocked = 1;
            if (c->field69C & 0x8000) continue;
            if (c->action == 0x610) continue;
            if (c->actor->flags & 0x100) continue;
            d = g_player_controller->actor->x - c->actor->x;
            if (d < 0) d = c->actor->x - g_player_controller->actor->x;
            if (d < best_distance) {
                best_distance = d;
                best = c;
            }
        }
        if (best) best->engage_blocked = 0;
    }
}

void actor_remove_when_far(Controller *controller)
{
    Actor *actor = controller->actor;
    if (!actor->path_id && actor->kind != 7) {
        int dx = (player_actor->x >> 8) - (actor->x >> 8);
        int dy = (player_actor->y >> 8) - (actor->y >> 8);
        int dz = (player_actor->z >> 8) - (actor->z >> 8);
        int xy = dx * dx + dy * dy;
        int result = sqrt_unsigned_via_float(xy + dz * dz);
        u16 action = controller->action;
        if (((action == 0x502) & (result > 0x1F400)) ||
            ((action != 0x502) & (result >= 0x601))) {
            actor_list_remove(controller->actor, &active_actors);
            controller_remove(controller);
        }
    }
}

void cull_offscreen_enemies(void)
{
    Controller *c;
    for (;;) {
        controller_wait(1);
        if (g_player_controller == 0)
            continue;
        c = controller_find_masked(2, 0xFFFF);
        if (c)
            actor_cull_outside_view(c);
        c = controller_find_masked(3, 0xFFFF);
        if (c)
            actor_cull_outside_view(c);
        c = controller_find_masked(4, 0xFFFF);
        if (c)
            actor_cull_outside_view(c);
    }
}

void auxiliary_remove_process(void)
{
    int count = 0;
    Controller *c;
    for (;;) {
        controller_wait(15);
        if (!g_player_controller) continue;
        c = controller_find_masked(3, 0xFFFF);
        if (!c) continue;
        if (c->actor->kind != 7) continue;
        if (!D_800A1688) {
            if (++count > 0x50) D_800A1688 = 1;
            if (!D_800A1688) continue;
        }
        if (!D_800A168C) continue;
        D_800A1688 = 0;
        D_800A168C = 0;
        count = 0;
        actor_list_remove(c->actor, &active_actors);
        controller_remove(c);
    }
}

int enemy_spawn_in_free_slot(short a, short b)
{
    int i;
    u16 id;
    SpawnCtl *g;

    for (i = 0; i < D_800A5F50; i++) {
        if (controller_find_masked(i + 2, 0xFFFF))
            continue;
        id = i + 0x71;
        if (controller_find_masked(id, 0xFFFF))
            continue;
        g = D_802ECE20;
        g->arg0 = D_800B9BC8 << 8;
        g->actor = i + 0x21;
        g->arg1 = D_800B9BD8;
        g->args[0] = b;
        g->args[1] = a;
        g->args[2] = D_800B9BD4;
        g->stream = 0;
        g->args[6] = -D_800B9BC0 << 8;
        D_802ECD7C = g->args[7] = -D_800B9BC4 << 8;
        controller_clone_alloc(id, D_80071B20);
        return 1;
    }
    return 0;
}
