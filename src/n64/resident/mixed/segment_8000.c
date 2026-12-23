/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
extern int func_80002540(void);
#include "message_queue.h"
extern int field_800C1140;
extern void *field_80111EB0;
extern Thread field_802C0DA8;
extern Queue field_802C1B68;
extern void pi_completion_thread(void *);
extern int debug_discard_text(unsigned char *);
extern void func_80004DF4(void);
extern int func_80008740(void);
extern void enemy_poll_until_no(int, int (*)());
extern void enemy_poll_until_yes(int, Process);
extern void func_80009B84();
extern void player_somersault_punch(void);
extern void player_somersault_kick(void);
extern void player_vertical_jump_attack(int);
extern void func_80006A84(void);
extern void func_80007F0C(void);
extern void func_80006B7C(void);
extern void enemy_restart_if_strike_connects(int, Process);
extern void func_80007A4C(int);
extern void fighter_enter_block(void);
extern void func_80007AAC(int);
extern int func_800343E8(void);
extern int decision_invert(int (*)());
extern void special_transfer(int);
extern void func_80005430(void);
extern void func_800080A4(void);
extern int func_8000A3E8();
extern void enemy_run_random_action(u32);
extern int field_8009A7CC;
extern int decision_query_player_strike(void);
extern void enemy_react_by_repetition(u16, u32 *);
extern u32 field_8009A7E8;
extern u32 field_8009A7F0;
extern void func_8000AFA8(Controller *);
extern u32 field_8009A824;
extern u32 field_802C0CE8;
extern void enemy_play_vanish(void);
extern u32 field_8009A640;
extern void enemy_launch_raised_projectile(Actor *);
extern void func_802F5A98(void);
extern void wind_boss_push_attack(void);
extern void func_800469B0(int);
extern void func_8000CD3C(void);
extern void arena_hard_reset(void);
extern int field_8009A9D0;
extern short field_800C11F8;
extern void reset_frontend_state(void);
extern void continue_panel_run(void);
extern void wess_stop_all(void);
extern unsigned int lives;
extern void story_show_book_or_credits(int);
extern short field_801AE45C;

void start_pi_worker_and_init(void *unused)
{
    func_8008ECA0(&field_802C1B68, &field_80111EB0, 1);
    func_8008ECD0(&field_802C0DA8, 3, &pi_completion_thread, 0, &field_800C1140, 0x32);
    func_8008F660(&field_802C0DA8);
    func_80002540();
}

void audio_diagnostic_callback(byte *arg0, int arg1, int arg2)
{
    debug_discard_text(arg0);
}

void func_80004D44(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0)
{
        if (temp_v0 < 0x78) {
            goto block_4;
        }
        goto block_6;
    }
    if ((temp_v1 - temp_a0) < 0x78) {
block_4:
        if (!(g_current_controller->actor->render & 0x100)) {
            func_80004DF4();
            return;
        }
        goto block_6;
    }
block_6:
    enemy_poll_until_no(0x60, func_80008740);
    enemy_end_action();
}

void func_80006074(void)
{
    enemy_poll_until_yes(0x50, func_80009B84);
}

void func_80006110(void)
{
    int temp_a0;
    int temp_v1;
    int var_v0;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    var_v0 = temp_a0 - temp_v1;
    if (var_v0 < 0)
{
        var_v0 = temp_v1 - temp_a0;
    }
    if (var_v0 < 0x74) {
        player_somersault_punch();
        enemy_end_action();
    }
}

void func_80006178(void)
{
    int temp_a0;
    int temp_v1;
    int var_v0;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    var_v0 = temp_a0 - temp_v1;
    if (var_v0 < 0)
{
        var_v0 = temp_v1 - temp_a0;
    }
    if (var_v0 < 0xA1) {
        player_somersault_kick();
        enemy_end_action();
    }
}

void func_80006934(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    temp_v0 = temp_a0 - temp_v1;
    if (temp_v0 >= 0)
{
        if (temp_v0 < 0x12C) {
            goto block_4;
        }
    } else if ((temp_v1 - temp_a0) < 0x12C) {
block_4:
        player_somersault_kick();
        enemy_end_action();
    }
}

void func_80006A24(void)
{
    int temp_a0;
    int temp_v1;
    int var_v0;

    temp_a0 = (int) g_current_controller->actor->x >> 8;
    temp_v1 = (int) g_player_controller->actor->x >> 8;
    var_v0 = temp_a0 - temp_v1;
    if (var_v0 < 0)
{
        var_v0 = temp_v1 - temp_a0;
    }
    if (var_v0 < 0x173) {
        player_vertical_jump_attack(1);
    }
}

void func_80006AFC(void)
{
    u16 temp_v1;

    temp_v1 = g_current_controller->trait_flags;
    if (!(temp_v1 & 0x40))
{
        func_80006A84();
    } else if (!(temp_v1 & 8)) {
        enemy_block();
    }
    func_80007F0C();
}

void func_8000807C(void)
{
    enemy_restart_if_strike_connects(0, func_80006B7C);
}

void func_800082B4(void)
{
    if (g_current_controller->trait_flags & 0x80)
{
        func_80007A4C(0x80);
        enemy_end_action();
    }
    actor_face_opponent(g_current_controller->actor);
    fighter_enter_block();
    func_80007AAC(0x100);
    enemy_end_action();
}

void func_80008320(void)
{
    actor_clear_motion(g_current_controller->actor);
    actor_face_opponent(g_current_controller->actor);
    animation_select_stream(0U, 6);
    g_current_controller->action = 0x701;
    animation_play_phase(3U);
    func_80007A4C(0x80);
    enemy_end_action();
}

int func_80008668(void)
{
    return decision_invert(func_800343E8) & 0xFFFF;
}

void func_80008E9C(int arg0)
{
    special_transfer(arg0 & 0xFFFF);
    enemy_end_action();
}

void func_8000A1DC(void)
{
    int temp_a0;
    int temp_v0;
    int temp_v1;

    if ((func_8000A3E8() & 0xFFFF) == 0x8000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    func_8000814C();
    func_800080A4();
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
        func_80005430();
    }
    enemy_end_action();
}

void func_8000A29C(void)
{
    if ((func_8000A3E8() & 0xFFFF) == 0x8000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    func_8000814C();
    func_800080A4();
    enemy_run_random_action((u32) &field_8009A7CC);
}

void func_8000A8F8(void)
{
    if ((decision_query_player_strike() & 0xFFFF) == 0x4000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A7E8);
}

void func_8000AA54(void)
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

void func_8000AAF4(void)
{
    if ((decision_query_player_strike() & 0xFFFF) == 0x4000)
{
        g_current_controller->args[6] = (u32) g_current_controller->field698;
        g_current_controller->args[7] = g_current_controller->field694;
        return;
    }
    enemy_block();
}

void func_8000AEF8(void)
{
    u16 temp_v0;

    if ((difficulty + g_current_controller->difficulty_bias) >= 3)
{
        temp_v0 = g_current_controller->action;
        if (((temp_v0 == 0x507) | (temp_v0 == 0x309)) != 0) {
            func_8000AFA8(g_current_controller);
        }
    }
    if ((decision_query_player_strike() & 0xFFFF) == 0x8000) {
        enemy_react_by_repetition(controller_other_player_action(g_current_controller) & 0xFFFF, &field_8009A824);
    }
    g_current_controller->args[6] = (u32) g_current_controller->field698;
    g_current_controller->args[7] = g_current_controller->field694;
}

void func_8000BED8(void)
{
    field_8009A640 = field_802C0CE8;
    enemy_play_vanish();
    enemy_end_action();
}

void func_8000BF38(void)
{
    Actor *temp_a0;

    temp_a0 = g_current_controller->actor;
    temp_a0->flags &= ~0x20;
    enemy_launch_raised_projectile(temp_a0);
    enemy_end_action();
}

void func_8000C408(void)
{
    if (controller_motion_status(g_current_controller->actor) == MOTION_STATUS_CLEAR)
{
        func_802F5A98();
    }
    enemy_end_action();
}

void func_8000C450(void)
{
    wind_boss_push_attack();
    enemy_end_action();
}

void func_8000CD3C(void)
{
    int temp_a0;

    temp_a0 = g_current_controller->actor->y;
    if ((g_player_controller->actor->y + 0x8200) >= temp_a0)
{
        func_800469B0(temp_a0);
    }
}

void func_8000CD90(void)
{
    fighter_vertical_jump((u32) &func_8000CD3C);
    enemy_end_action();
}

void stage_start_ending(void)
{
    field_800C11F8 = 0;
    wess_stop_all();
    arena_hard_reset();
    reset_frontend_state();
    story_show_book_or_credits(0xD);
    reset_frontend_state();
    field_8009A9D0 = 1;
    story_show_book_or_credits(2);
    field_801AE45C = 0;
    lives = 0;
    continue_panel_run();
}
