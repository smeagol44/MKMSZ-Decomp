#include "action_calls.h"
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
extern void func_8005DEF4(void);

void func_8005DF48(void)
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
        g_current_controller->actor->fieldD8 = 0x6C;
        g_current_controller->stream = field_80291C10 - -*(int *)(base + 0xF90);
        actor_list_insert(g_current_controller->actor, &active_actors);
        for (i = random_uniform(10); i < 11; i++)
            animation_advance((byte *)g_current_controller->actor);
        g_current_controller->args[4] = (u32)func_8005DEF4;
        dy = -0x40000 - random_uniform(0x80000);
        g_current_controller->actor->field14 = dx + g_current_controller->arg0;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy, 0x8000, 2, -1);
        g_current_controller->floor_y = field_800C11A0 + 0x14400;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy >> 1, 0x8000, 2, -1);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}

extern int random_permille(int);
extern byte field_800B1704[];

void func_8005E530(void)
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
        g_current_controller->actor->fieldD8 = 0x6C;
        g_current_controller->stream = field_80291C10 - -*(int *)(base + 0xFBC);
        actor_list_insert(g_current_controller->actor, &active_actors);
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->args[4] = (u32)func_8005DEF4;
        dy = -0x30000 - random_uniform(0x70000);
        dx = random_uniform(0x40000) + 0x10000;
        if (random_permille(500) == 0x8000) dx = -dx;
        g_current_controller->actor->field14 = dx + g_current_controller->arg0;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy, 0x8000, 2, -1);
        g_current_controller->floor_y = field_800C11A0 + 0x14400;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy >> 1, 0x8000, 2, -1);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}

void func_8005E7F4(void)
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
        g_current_controller->actor->fieldD8 = 0x6C;
        g_current_controller->stream = field_80291C10 - -*(int *)(base + 0xF98);
        actor_list_insert(g_current_controller->actor, &active_actors);
        for (i = random_uniform(10); i < 11; i++)
            animation_advance((byte *)g_current_controller->actor);
        g_current_controller->args[4] = (u32)func_8005DEF4;
        dy = -0x30000 - random_uniform(0x80000);
        g_current_controller->actor->field14 = dx + g_current_controller->arg0;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy, 0x8000, 2, -1);
        g_current_controller->floor_y = field_800C11A0 + 0x14400;
        actor_run_airborne_motion(g_current_controller->actor, 13, dy >> 1, 0x8000, 2, -1);
        actor_list_remove(g_current_controller->actor, &active_actors);
    }
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}
