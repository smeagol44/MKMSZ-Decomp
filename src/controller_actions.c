#include "paired_animation.h"
#include "actors.h"
#include "encounter_pose.h"

extern void controller_wait(int), animation_play_phase(u16), animation_select_second_phase(int);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void func_800546E8(void), func_80054218(int), func_80053520(void);
extern void func_80031EF0(Actor *), func_80053028(int, int, int, int);
extern void func_80032734(Controller *, Actor *, int), func_80053A4C(int, int);
extern void func_80054038(void), func_8005480C(u16, u16);
extern void animation_step_secondary_at_word(u16, short), func_800328FC(Actor *);
extern void func_800320A4(void);
extern int func_80055FBC(void);
extern u32 field_802E7230, field_802C0CE8;

void func_80051EB0(void)
{
    int delay;
    Controller *c = g_current_controller;
    c->args[4] = 0;
    actor_run_airborne_motion(c->actor, 0x2B333, -0x7851E, 0x7851, 5, 30);
    func_800546E8();
    animation_select_second_phase(30);
    if ((u16)func_80055FBC() == 0x8000) {
        animation_play_phase(5);
        delay = 4;
    } else {
        controller_wait(1);
        controller_wait(1);
        delay = 1;
    }
    controller_wait(delay);
    func_80054218(33);
}

void func_80053674(void)
{
    Actor *actor = g_current_controller->actor;
    func_80053520();
    func_80031EF0(actor);
}

void func_800538A0(int value)
{
    Controller *c;
    func_80053028(1, 0, 0, value);
    c = g_current_controller;
    func_80032734(c, c->actor, 0x2B333);
    func_80053A4C(3, 2);
}

void func_800541D4(void)
{
    func_800546E8();
    func_8005480C(3, 1);
    controller_wait(4);
    func_80054038();
    func_80054218(33);
}

void func_80054650(int value)
{
    Controller *c = g_current_controller;
    func_80032734(c, c->actor, value);
}

void func_8005A750(Actor *actor)
{
    animation_step_secondary_at_word(1, 2);
    controller_wait(4);
    animation_step_secondary_at_word(0, 2);
    controller_wait(4);
    field_802E7230 = field_802C0CE8;
    func_800328FC(actor);
}

void func_8005AAE4(void)
{
    Controller *c = g_current_controller;
    c->args[4] = 0;
    actor_run_airborne_motion(c->actor, 0, 0x168F5, 0x7851, 0xFFF, -1);
    func_800320A4();
}

/* Installing a fresh entry replaces the held coroutine, including its
 * stack. Give the release entry the cursor advanced on its behalf. */
void throw_release_partner(Process release)
{
    Controller *c;
    actor_restart_linked_action(0, release);
    c = g_current_controller;
    c->field640->field6B2 = 1;
    c->actor->flags &= ~0x100;
    c->field640->stream = (byte *)c->args[7];
}

void func_80067BF4(void)
{
    int value;
    do {
        value = encounter_pose_step_reverse();
        controller_wait(2);
    } while (value >= 2);
}
