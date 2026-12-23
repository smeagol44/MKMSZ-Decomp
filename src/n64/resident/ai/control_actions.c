#include "frame_origin.h"
#include "actors.h"
extern short field_802E7DE8, difficulty, field_800A3148[];
extern u32 field_800A405C[], field_8009FBF0;
extern void controller_wait(int), enemy_end_action(void), enemy_band_near(void);
extern void enemy_advance_until_near(short *, int), special_transfer(int);
extern void player_move_roundhouse(void), enemy_run_random_action(u32), func_80032D28(void);
extern int func_80008740(void);
extern void func_800063A8(int), func_8000BC54(Controller *, u16);
extern void func_8007077C(int), actor_pool_reset(void);

void enemy_approach(void)
{
    short value;
    if (field_802E7DE8) {
        controller_wait(1);
        enemy_end_action();
    }
    value = 0x1900;
    enemy_advance_until_near(&value, 90);
    enemy_band_near();
}

void func_8000549C(void)
{
    Controller *c = g_current_controller;
    short value = field_800A3148[c->actor->kind];
    c->arg0 = value;
    if (value < 0) enemy_approach();
    else special_transfer(value & 0xffff);
}

void func_80006A84(void)
{
    u32 value = field_800A405C[g_current_controller->actor->kind];
    player_move_roundhouse();
    enemy_end_action();
    if ((u16)func_80008740() == 0x4000) enemy_end_action();
    enemy_run_random_action(value);
}

void func_80008408(void)
{
    func_80032D28();
    g_current_controller->last_reacted_action = 0;
}

void func_8000AE4C(void)
{
    Controller *c = g_current_controller;
    if (difficulty + c->difficulty_bias >= 2 && c->action == 0x309) {
        int x = c->actor->x >> 8;
        int player = g_player_controller->actor->x >> 8;
        int dx = x - player;
        if (dx >= 0) {
            if (dx < 64) goto near;
        } else if (player - x < 64) {
near:
            func_800063A8(player);
            return;
        }
        func_80006A84();
    }
}

void func_8000BBEC(void)
{
    Controller *c = g_current_controller;
    u16 flags = c->trait_flags;
    if ((flags & 2) && c->actor->kind == 10) {
        c->trait_flags = flags & ~2;
        func_8000BC54(c, flags);
        return;
    }
    g_current_controller->trait_flags &= ~2;
}

void actor_reset_world_state(void)
{
    func_8007077C(0);
    actor_pool_reset();
    field_8009FBF0 = 0;
    field_802C1968.word = 0;
}
