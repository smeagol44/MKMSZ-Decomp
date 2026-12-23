/* Enemy answers to projectiles, attacks and recognized player actions. */
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"
#include "restart.h"
#include "actors.h"

void enemy_react_by_repetition(u16 value, Process *entries);

extern void enemy_poll_until_yes(int, Process);
extern void decision_test_no_projectile();
extern void enemy_act_high_kick(void);
extern void enemy_restart_if_strike_connects(int, Process);
extern void fighter_enter_block(void);
extern void enemy_act_approach_or_kind_move(void);
extern void enemy_counter_with_roundhouse(void);
extern int enemy_counter_chance_inverted();
extern void enemy_run_random_action(u32);
extern int field_8009A7CC;
extern int decision_query_player_strike(void);
extern u32 field_8009A7E8;
extern u32 field_8009A7F0;
extern void enemy_restart_jump_away_always(Controller *);
extern u32 field_8009A824;
extern void enemy_poll_until_no(int, int *);
extern void enemy_pursue(void);
extern void enemy_act_play_three_frames(void);
extern void player_enter_crouch(void);
extern void enemy_act_jump_toward_and_kick(void);
extern int enemy_level_chance(u32 *);
extern void enemy_block_while_player_airborne(void);
extern int decision_test_player_approaching(void);
extern void enemy_follow_player_jump(void);
extern u32 field_8009A728;
extern u16 rapid_jump_count;
extern void enemy_act_quan_chi_palette_attack(void);
extern u32 field_8009A7BC;
extern u32 field_8009A7C4;
extern void decision_test_no_special_or_near_110();
extern void enemy_act_armed_shot_record_1(void);
extern void controller_wait(int ticks);
extern int decision_test_player_attacking(void);
typedef struct {
    u16 test, field2;
    Process entry;
} Decision;
extern Decision field_8009A810;
extern void enemy_act_repeat_hits_or_end(void);
extern void enemy_block(void);
int player_floor_test(void);
extern int enemy_counter_chance(void);
extern short difficulty;
extern int random_permille(int n);
extern void enemy_count_repeated_action(u16 value);
extern u16 field_8009A850[];
extern u16 field_8009A864[];
extern u16 field_8009A878[];
extern u32 controller_other_player_action(Controller *c);
extern short input_tape_mode;
extern byte enemies_held;
extern u16 field_802E82B0;
extern Process *field_800A4364[];

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void enemy_wait_for_projectile(void)
{
    enemy_poll_until_no(0x50, &decision_test_no_projectile);
}

void enemy_wait_for_projectile_end(void)
{
    enemy_poll_until_yes(0x50, decision_test_no_projectile);
}

int enemy_wait_until_yes(u16 count, int (*test)(void))
{
    do {
        controller_wait(1);
        if ((u16)test() == 0x8000) return 0x8000;
    } while (--count);
    return 0x4000;
}

void enemy_wait_while_player_attacks(u16 count)
{
    do {
        controller_wait(1);
        if (!--count) break;
    } while ((u16)decision_test_player_attacking() == 0x8000);
}

void enemy_wait_while_player_airborne(u16 ticks)
{
    do {
        controller_wait(1);
        if (!--ticks)
            break;
    } while ((player_floor_test() & 0xFFFF) == 0x8000);
}

void enemy_counter_with_high_kick(void)
{
    enemy_restart_if_strike_connects(0, enemy_act_high_kick);
}

void enemy_block_while_player_airborne(void)
{
    if (g_current_controller->trait_flags & 0x80)
{
        enemy_wait_while_player_attacks(0x80);
        enemy_end_action();
    }
    actor_face_opponent(g_current_controller->actor);
    fighter_enter_block();
    enemy_wait_while_player_airborne(0x100);
    enemy_end_action();
}

void enemy_block_low(void)
{
    actor_clear_motion(g_current_controller->actor);
    actor_face_opponent(g_current_controller->actor);
    animation_select_stream(0U, 6);
    g_current_controller->action = 0x701;
    animation_play_phase(3U);
    enemy_wait_while_player_attacks(0x80);
    enemy_end_action();
}

void enemy_avoid_projectile(void)
{
    if (g_current_controller->trait_flags & 0x80)
{
        enemy_wait_while_player_attacks(5);
    } else {
        enemy_poll_until_no(0x30, &decision_test_no_projectile);
        fighter_enter_block();
        enemy_wait_until_yes(0x50, &decision_test_no_projectile);
    }
    enemy_end_action();
}

void enemy_poll_reactions(void)
{
    Controller *c = g_current_controller;
    int flag;
    u16 id;
    Process *tbl;
    Process *p;

    flag = input_tape_mode;
    *(u32 *)&c->saved_entry |= 0x40000000;
    if (flag == 0 && enemies_held == 0 && c->health != 0 &&
        !(g_player_controller->trait_flags & 0x1000) && field_802E82B0 == 0) {
        do { id = controller_other_player_action(c); } while (0);
        if (id != 0) {
            c = g_current_controller;
            if (c->last_reacted_action != id &&
                (!(c->trait_flags & 0x400) ||
                 *(short *)((byte *)c + 0x6D2) == *(short *)((byte *)g_player_controller + 0x6D2))) {
                c->last_reacted_action = id;
                tbl = (Process *)field_800A4364[c->actor->kind][id >> 8];
                if (tbl) {
                    *(u32 *)&c->saved_entry = 0xDEAD;
                    p = (Process *)((id & 0xFF) * 4 + (int)tbl);
                    if (*p) {
                        *(u32 *)&c->saved_entry = 0xDEADBEEF;
                        c->field698 = c->args[6];
                        c->field694 = c->args[7];
                        c->saved_entry = *p;
                        (*p)();
                        *(u32 *)&g_current_controller->saved_entry = 0xABCDEF;
                    }
                }
            }
        }
    }
}

void enemy_react_to_jump(void)
{
    int temp_a0;
    int temp_a0_2;
    int temp_v0;
    int temp_v0_3;
    int temp_v1;
    int temp_v1_3;

    if (((difficulty != 0) && ((u16) rapid_jump_count >= 0xBU)) || ((enemy_level_chance(&field_8009A728) & 0xFFFF) != 0x4000)) {
        if ((decision_test_player_approaching() & 0xFFFF) == 0x8000) {
            enemy_follow_player_jump();
        } else if (g_current_controller->trait_flags & 0x10) {
            temp_v1 = (int) g_current_controller->actor->x >> 8;
            temp_a0 = (int) g_player_controller->actor->x >> 8;
            temp_v0 = temp_v1 - temp_a0;
            if (temp_v0 >= 0) {
                if (temp_v0 < 0x82) {
                    goto block_10;
                }
            } else if ((temp_a0 - temp_v1) < 0x82) {
block_10:
                RESUME_WITH_TARGET(enemy_block_while_player_airborne);
            }
        } else {
            temp_v1_3 = (int) g_current_controller->actor->x >> 8;
            temp_a0_2 = (int) g_player_controller->actor->x >> 8;
            temp_v0_3 = temp_v1_3 - temp_a0_2;
            if (temp_v0_3 >= 0) {
                if (temp_v0_3 < 0x56) {
                    goto block_17;
                }
            } else if ((temp_a0_2 - temp_v1_3) < 0x56) {
block_17:
                enemy_act_jump_toward_and_kick();
            }
        }
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void enemy_counter_or_wait_projectile(void)
{
    enemy_counter_with_roundhouse();
    enemy_poll_until_no(0x30, &decision_test_no_projectile);
    enemy_pursue();
}

void enemy_react_to_ice_blast(void)
{
    int temp_a0;
    int temp_a1;
    int temp_v1;

    if ((g_current_controller->actor->kind == 0x1B) && ((enemy_level_chance(&field_8009A728) & 0xFFFF) == 0x8000)) {
        temp_a1 = g_current_controller->actor->x;
        temp_v1 = g_player_controller->actor->x;
        temp_a0 = temp_a1 - temp_v1;
        if (temp_a0 >= 0) {
            if (temp_a0 > 0x12C00) {
                goto block_6;
            }
        } else if ((temp_v1 - temp_a1) > 0x12C00) {
block_6:
            RESUME_WITH_TARGET(enemy_act_quan_chi_palette_attack);
        }
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7BC);
}

void enemy_react_to_air_ice_shot(void)
{
    int temp_a0;
    int temp_a1;
    int temp_v1;

    if ((g_current_controller->actor->kind == 0x1B) && ((enemy_level_chance(&field_8009A728) & 0xFFFF) == 0x8000)) {
        temp_a1 = g_current_controller->actor->x;
        temp_v1 = g_player_controller->actor->x;
        temp_a0 = temp_a1 - temp_v1;
        if (temp_a0 >= 0) {
            if (temp_a0 > 0x12C00) {
                goto block_6;
            }
        } else if ((temp_v1 - temp_a1) > 0x12C00) {
block_6:
            RESUME_WITH_TARGET(enemy_act_quan_chi_palette_attack);
        }
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7C4);
}

void enemy_track_projectile_longer(void)
{
    player_enter_crouch();
    enemy_wait_for_player_attack();
    enemy_wait_until_yes(0x50, &decision_test_no_projectile);
    enemy_act_play_three_frames();
}

void enemy_react_to_action_614(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    if ((enemy_counter_chance_inverted() & 0xFFFF) == 0x8000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_counter_with_uppercut();
    enemy_counter_with_roundhouse();
    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0) {
        if (temp_v0 < 0x82) {

        } else {
            goto block_6;
        }
    } else if ((temp_v1 - temp_a0) >= 0x82) {
block_6:
        enemy_act_approach_or_kind_move();
    }
    enemy_end_action();
}

void enemy_react_to_action_61c(void)
{
    if ((enemy_counter_chance_inverted() & 0xFFFF) == 0x8000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_counter_with_uppercut();
    enemy_counter_with_roundhouse();
    enemy_run_random_action((u32) &field_8009A7CC);
}

int enemy_counter_chance_inverted(void) {
    if ((enemy_counter_chance() & 0xFFFF) == 0x4000) return 0x8000;
    return 0x4000;
}

void enemy_block_approaching_slide(void)
{

    if ((decision_test_player_approaching() & 0xFFFF) == 0x4000) {
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_poll_until_yes(0x30, decision_test_no_special_or_near_110);
    RESUME_WITH_TARGET(enemy_block);
}

void enemy_react_to_uppercut(void)
{
    if ((decision_query_player_strike() & 0xFFFF) == 0x4000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7E8);
}

void enemy_react_with_low_guard(void)
{

    if ((u32) (g_current_controller->actor->kind - 0x15) < 4U) {
        enemy_act_armed_shot_record_1();
    }
    if (!(g_current_controller->trait_flags & 8)) {
        enemy_enter_guard_stance();
    } else {
        RESUME_WITH_TARGET(enemy_block);
    }
    enemy_wait_while_player_attacks(0x80);
    enemy_counter_with_uppercut();
    enemy_counter_with_roundhouse();
    enemy_end_action();
}

void enemy_react_to_jump_attack(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0)
{
        if (temp_v0 < 0x57) {
            goto block_4;
        }
    } else if ((temp_v1 - temp_a0) < 0x57) {
block_4:
        enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7F0);
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void enemy_react_to_crouch_attack(void)
{
    if ((decision_query_player_strike() & 0xFFFF) == 0x4000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_block();
}

void enemy_block_or_strike_close(void)
{
    int x, px, dx;
    if ((u16)enemy_level_chance(&field_8009A810) == 0x4000) RESUME_WITH_TARGET(enemy_block);
    x = g_current_controller->actor->x >> 8;
    px = g_player_controller->actor->x >> 8;
    dx = x - px;
    if (dx >= 0) {
        if (dx < 66) goto close;
    } else if (px - x < 66) {
    close:
        RESUME_WITH_TARGET(enemy_act_repeat_hits_or_end);
        return;
    }
    RESUME_WITH_TARGET(enemy_block);
}

void enemy_react_to_roundhouse(void)
{
    u16 temp_v0;

    if ((difficulty + g_current_controller->difficulty_bias) >= 3)
{
        temp_v0 = g_current_controller->action;
        if (((temp_v0 == 0x507) | (temp_v0 == 0x309)) != 0) {
            enemy_restart_jump_away_always(g_current_controller);
        }
    }
    if ((decision_query_player_strike() & 0xFFFF) == 0x8000) {
        enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A824);
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void enemy_react_by_repetition(u16 value, Process *entries)
{
    int level = difficulty + g_current_controller->difficulty_bias;
    if (level >= 10) level = 9;
    if (level < 0) level = 0;
    enemy_count_repeated_action(value);
    if (g_current_controller->args[1] >= field_8009A878[level]) entries++;
    else if (random_permille(field_8009A864[level]) == 0x4000) {
        g_current_controller->args[6] = g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    } else if ((u16)enemy_level_chance(field_8009A850) != 0x4000) entries++;
    (*entries)();
}
