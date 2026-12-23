#include "frame_origin.h"
#include "actors.h"
extern short floor_ice_active, difficulty, field_800A3148[];
extern u32 field_800A405C[], backdrop_hidden;
extern void controller_wait(int), enemy_end_action(void), enemy_band_near(void);
extern void enemy_advance_until_near(short *, int), special_transfer(int);
extern void player_move_roundhouse(void), enemy_run_random_action(u32), combo_finish(void);
extern int decision_test_player_in_reaction(void);
extern void enemy_act_repeat_hits_or_end(int), fast_monk_sprint(Controller *, u16);
extern void func_8007077C(int), actor_pool_reset(void);

void enemy_approach(void)
{
    short value;
    if (floor_ice_active) {
        controller_wait(1);
        enemy_end_action();
    }
    value = 0x1900;
    enemy_advance_until_near(&value, 90);
    enemy_band_near();
}

void enemy_approach_or_kind_special(void)
{
    Controller *c = g_current_controller;
    short value = field_800A3148[c->actor->kind];
    c->arg0 = value;
    if (value < 0) enemy_approach();
    else special_transfer(value & 0xffff);
}

void enemy_act_roundhouse(void)
{
    u32 value = field_800A405C[g_current_controller->actor->kind];
    player_move_roundhouse();
    enemy_end_action();
    if ((u16)decision_test_player_in_reaction() == 0x4000) enemy_end_action();
    enemy_run_random_action(value);
}

void enemy_reset_reaction_memory(void)
{
    combo_finish();
    g_current_controller->last_reacted_action = 0;
}

void enemy_strike_during_jump_landing(void)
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
            enemy_act_repeat_hits_or_end(player);
            return;
        }
        enemy_act_roundhouse();
    }
}

void fast_monk_sprint_or_clear(void)
{
    Controller *c = g_current_controller;
    u16 flags = c->trait_flags;
    if ((flags & 2) && c->actor->kind == 10) {
        c->trait_flags = flags & ~2;
        fast_monk_sprint(c, flags);
        return;
    }
    g_current_controller->trait_flags &= ~2;
}

void actor_reset_world_state(void)
{
    func_8007077C(0);
    actor_pool_reset();
    backdrop_hidden = 0;
    field_802C1968.word = 0;
}
