/* Working labels. The indirect action table's original names are unknown. */
#include "actors.h"

extern void actor_clear_motion(Actor *), actor_setup_0(u16, short);
extern Controller *controller_find_masked(u16, u16);
extern void controller_wait(int), controller_exit_current(void), animation_play_phase(u16);
extern void enemy_retreat_until_far(int, int), enemy_approach(void), func_8000549C(void);
extern int enemy_level_at_least_two(void);
extern void func_80005B50(void), func_80005768(void), func_800057E8(void);
extern void func_800062E8(void), func_800068A4(void), func_80007484(int, int, int);
extern void enemy_turn_to_player(void), func_80007FF4(void), func_80043E00(void);
extern void action_exit(Actor *), func_80032FBC(int), func_8003DA84(void);
extern int func_8002E978(int, int, int, int, int, int);
extern void func_80063B74(Controller *);
extern void func_800538A0(int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);

void func_80005740(void);
void enemy_end_action(void);
void func_80032EFC(void);
void func_800338E8(u16, u16);

int enemy_stop_motion(void)
{
    actor_clear_motion(g_current_controller->actor);
    return 2;
}

void func_80004DF4(void)
{
    enemy_retreat_until_far(0x40, 0x73);
    enemy_end_action();
}

void func_80005410(void) { enemy_approach(); }

void func_80005430(void)
{
    if (g_current_controller->actor->render & 0x100) {
        controller_wait(1);
        enemy_end_action();
    }
    if ((u16)enemy_level_at_least_two() == 0x4000) func_80005410();
    func_8000549C();
}

void func_800055CC(void)
{
    func_80005B50();
    func_80005740();
}

void func_80005740(void)
{
    g_current_controller->args[4] = 0;
    func_80005768();
}

void func_800057C0(void)
{
    g_current_controller->args[4] = 0;
    func_800057E8();
}

void func_800062C0(void)
{
    func_800062E8();
    enemy_end_action();
}

void func_80006854(void)
{
    if (g_current_controller->field6BC & 0x10) {
        controller_wait(2);
        enemy_end_action();
    }
    func_800068A4();
    enemy_end_action();
}

void func_80006B54(void)
{
    func_80032EFC();
    enemy_end_action();
}

void func_80006DC4(void)
{
    func_80007484(3, 2, 14);
    enemy_end_action();
}

void enemy_turn_then_end(void)
{
    enemy_turn_to_player();
    enemy_end_action();
}

void enemy_end_action(void)
{
    action_exit(g_current_controller->actor);
}

void func_8000BE30(void)
{
    if (!controller_find_masked(0x800, 0xFFFF)) func_8003DA84();
    else controller_wait(1);
    enemy_end_action();
}

void func_8000C628(void)
{
    func_80007FF4();
    func_80043E00();
    enemy_end_action();
}

void func_80014840(int index, void *base) { controller_exit_current(); }

int func_8002B1F8(void)
{
    u16 buttons = *g_current_controller->input;
    if ((buttons & 0x3000) == 0x3000) return 1;
    return ((buttons & 0x9000) == 0x9000) * 2;
}

void func_8002B2B0(void)
{
    g_current_controller->action = 0x301;
    actor_setup_0(2, 4);
}

void func_8002B640(void)
{
    Controller *c = g_current_controller;
    if (!--c->args[7]) {
        c->args[7] = 8;
        gameplay_sfx_wrapper(19, 0, func_80064FA4());
    }
}

void func_80032E9C(void) { func_80032FBC(11); }
void func_80032EBC(void) { func_80032FBC(16); }
void func_80032EDC(void) { func_80032FBC(23); }
void func_80032EFC(void) { func_80032FBC(22); }
void func_80032F1C(void) { func_80032FBC(21); }
void func_80032F3C(void) { func_80032FBC(20); }
void func_80032F5C(void) { func_80032FBC(19); }
void func_80032F7C(void) { func_80032FBC(18); }
void func_80032F9C(void) { func_80032FBC(17); }

void func_80033880(u16 a, u16 b, u16 c, u16 d)
{
    if ((u16)func_8002E978(2, a, b, c, 6, d) == 0x8000) controller_wait(24);
    func_800338E8(0x60B, 3);
}

void func_800338E8(u16 action, u16 ticks)
{
    g_current_controller->action = action;
    animation_play_phase(ticks);
}

void actor_apply_pair_velocity(Actor *a, Actor *b)
{
    Controller *c = g_current_controller;
    a->field14 = c->args[4];
    b->field14 = c->args[5];
}

void actor_apply_second_velocity(Actor *a)
{
    a->field14 = g_current_controller->args[5];
}

void func_80053880(void) { func_800538A0(0); }

void func_80063BB4(void)
{
    Controller *c = controller_find_masked(2, 0xFFFF);
    if (c) func_80063B74(c);
    c = controller_find_masked(3, 0xFFFF);
    if (c) func_80063B74(c);
    c = controller_find_masked(4, 0xFFFF);
    if (c) func_80063B74(c);
    c = controller_find_masked(0x207, 0xFFFF);
    if (c) func_80063B74(c);
}
