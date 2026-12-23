#include "action_calls.h"
#include "target_access.h"
/* Three sibling processes built from the shared package at 80291C10.
 * Offsets inside the package are observed selector records. The negated
 * offset only reproduces GCC's operand order; the value is base + offset. */
extern int field_802C0FF0, field_800C11A0;
extern int random_uniform(int);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern int texture_acquire(short, short);
extern void texture_release(int);
extern byte field_800B1AA8[];
extern byte *field_80291C10;
extern void debris_tick_airborne(void);

void debris_run_piece_f90(void)
{
    int palette = palette_acquire(field_800B1AA8, 0x100, 0);
    int texture;
    byte *base;
    int speed, dx, i, dy;
    if (palette < 0) controller_exit_current();
    texture = texture_acquire(0x20, 0x22);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    base = field_80291C10;
    if (actor_from_selector((u32 *)(base + 0xF90), 0, base, 1)) {
        g_current_controller->actor->texture_copy = texture;
        g_current_controller->actor->x = g_current_controller->args[6];
        g_current_controller->actor->y = g_current_controller->args[7];
        g_current_controller->actor->layer = field_802C0FF0 - 1;
        g_current_controller->floor_y = field_800C11A0 + 0xE000;
        g_current_controller->actor->palette = palette - 0x80;
        g_current_controller->actor->render = 0x1040;
        speed = random_uniform(0x40000) + 0x10000;
        dx = -speed;
        if (g_current_controller->args[6] < (u32)player_actor->x) {
            dx = speed;
            g_current_controller->actor->render += 0x10;
        }
        g_current_controller->actor->flags = 2;
        g_current_controller->actor->body_height = 0x6C;
        g_current_controller->stream = field_80291C10 - -*(int *)(base + 0xF90);
        actor_list_insert(g_current_controller->actor, &active_actors);
        for (i = random_uniform(10); i < 11; i++)
            animation_advance((byte *)g_current_controller->actor);
        g_current_controller->args[4] = (u32)debris_tick_airborne;
        dy = -0x40000 - random_uniform(0x80000);
        g_current_controller->actor->velocity_x = dx + g_current_controller->arg0;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy, 0x8000, 2, -1);
        g_current_controller->floor_y = field_800C11A0 + 0x14400;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy >> 1, 0x8000, 2, -1);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}

extern byte *field_801AE46C, *field_802E7268, *field_802E83E4;
extern int random_spread(int);
extern signed char sfx_pan_at_fixed_x(int);
extern void sfx_play_panned(int, int, int);
#define C g_current_controller
/* The package actor is not checked, so it is a guest record. */
#define OWN TARGET_RECORD(Actor, C->actor)

void debris_run_piece(void)
{
    int rise;
    register int incoming __asm__("$22");
    byte *base = (byte *)C->field684;
    int floor = C->field680;
    int slot = (int)C->field68C;
    int mode = *(int *)C->pad690;
    int palette, texture;
    int selector, index;

    palette = palette_acquire(base + C->field688 + 4, 0x100, 0);
    texture = texture_acquire(0x28, 0x80);
    /* Stock $s6 on entry. The second bounce uses it when mode is not 0. */
    __asm__("" : "=r"(incoming));
    rise = incoming;
    index = slot * 4;
    if (texture < 0)
        controller_exit_current();
    selector = (int)(base + (index + 0x104));
    actor_from_selector((u32 *)selector, 0, base, 1);
    OWN->texture_copy = texture;
    OWN->x = C->args[6];
    OWN->y = C->args[7];
    C->floor_y = floor;
    OWN->render = 0x1040;
    OWN->palette = palette - 128;
    OWN->flags = 2;
    OWN->body_height = 0x6C;
    selector = *(int *)selector;
    C->stream = base + selector;
    actor_list_insert(C->actor, &active_actors);
    animation_advance((byte *)C->actor);
    C->args[4] = (u32)debris_tick_airborne;
    C->field69C = 0xF0;
    if (mode == 0) {
        int limit;
        int drop = random_uniform(0x60000);
        limit = 0x30000;
        __asm__("" : "=r"(limit) : "0"(limit)); /* emits nothing, orders the call */
        rise = -0x80000 - drop;
        actor_run_airborne_motion(C->actor, random_spread(limit), rise, 0x8000, 1, -1);
    } else {
        actor_run_airborne_motion(C->actor, random_spread(0x10000), 0, 0x8000, 1, -1);
    }
    if (base == field_801AE46C)
        sfx_play_panned(0x31, 0, sfx_pan_at_fixed_x(OWN->x));
    if (base == field_802E7268)
        sfx_play_panned(0x113, 0, sfx_pan_at_fixed_x(OWN->x));
    else if (base == field_802E83E4)
        sfx_play_panned(0x205, 0, sfx_pan_at_fixed_x(OWN->x));
    else
        sfx_play_panned(0x22A, 0, sfx_pan_at_fixed_x(OWN->x));
    animation_select_second_phase(slot + 0x41);
    C->floor_y += 0xC800;
    actor_run_airborne_motion(C->actor, 13, rise >> 1, 0x8000, 2, -1);
    actor_list_remove(C->actor, &active_actors);
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}
#undef C
#undef OWN

extern int random_permille(int);
extern byte field_800B1704[];

void debris_run_piece_fbc(void)
{
    int palette = palette_acquire(field_800B1704, 0x100, 0);
    int texture;
    byte *base;
    int dy, dx;
    if (palette < 0) controller_exit_current();
    texture = texture_acquire(0x1B, 0x1B);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    base = field_80291C10;
    if (actor_from_selector((u32 *)(base + 0xFBC), 0, base, 1)) {
        g_current_controller->actor->texture_copy = texture;
        g_current_controller->actor->x = g_current_controller->args[6];
        g_current_controller->actor->y = g_current_controller->args[7];
        g_current_controller->actor->layer = field_802C0FF0 - 1;
        g_current_controller->floor_y = field_800C11A0 + 0xE000;
        g_current_controller->actor->render = 0x1040;
        if (random_permille(500) == 0x8000) g_current_controller->actor->render += 0x10;
        if (random_permille(500) == 0x8000) g_current_controller->actor->render += 0x20;
        g_current_controller->actor->flags = 2;
        g_current_controller->actor->palette = palette - 0x80;
        g_current_controller->actor->body_height = 0x6C;
        g_current_controller->stream = field_80291C10 - -*(int *)(base + 0xFBC);
        actor_list_insert(g_current_controller->actor, &active_actors);
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->args[4] = (u32)debris_tick_airborne;
        dy = -0x30000 - random_uniform(0x70000);
        dx = random_uniform(0x40000) + 0x10000;
        if (random_permille(500) == 0x8000) dx = -dx;
        g_current_controller->actor->velocity_x = dx + g_current_controller->arg0;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy, 0x8000, 2, -1);
        g_current_controller->floor_y = field_800C11A0 + 0x14400;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy >> 1, 0x8000, 2, -1);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}

void debris_run_piece_f98(void)
{
    int palette = palette_acquire(field_800B1AA8, 0x100, 0);
    int texture;
    byte *base;
    int speed, dx, i, dy;
    if (palette < 0) controller_exit_current();
    texture = texture_acquire(0x1C, 0x20);
    if (texture < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    base = field_80291C10;
    if (actor_from_selector((u32 *)(base + 0xF98), 0, base, 1)) {
        g_current_controller->actor->texture_copy = texture;
        g_current_controller->actor->x = g_current_controller->args[6];
        g_current_controller->actor->y = g_current_controller->args[7];
        g_current_controller->actor->layer = field_802C0FF0 - 1;
        g_current_controller->floor_y = field_800C11A0 + 0xE000;
        g_current_controller->actor->palette = palette - 0x80;
        g_current_controller->actor->render = 0x1040;
        speed = random_uniform(0x40000) + 0x10000;
        dx = -speed;
        if (g_current_controller->args[6] < (u32)player_actor->x) {
            dx = speed;
            g_current_controller->actor->render += 0x10;
        }
        if (random_permille(500) == 0x8000) g_current_controller->actor->render += 0x20;
        g_current_controller->actor->flags = 2;
        g_current_controller->actor->body_height = 0x6C;
        g_current_controller->stream = field_80291C10 - -*(int *)(base + 0xF98);
        actor_list_insert(g_current_controller->actor, &active_actors);
        for (i = random_uniform(10); i < 11; i++)
            animation_advance((byte *)g_current_controller->actor);
        g_current_controller->args[4] = (u32)debris_tick_airborne;
        dy = -0x30000 - random_uniform(0x80000);
        g_current_controller->actor->velocity_x = dx + g_current_controller->arg0;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy, 0x8000, 2, -1);
        g_current_controller->floor_y = field_800C11A0 + 0x14400;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy >> 1, 0x8000, 2, -1);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}
