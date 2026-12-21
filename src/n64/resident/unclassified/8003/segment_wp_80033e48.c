#include "actors.h"
void actor_clear_motion(Actor *a);
void func_80031EF0(Actor *actor);
void func_80032B48(void);
extern Controller *func_80031D00(void);
extern void func_80028C68(void);
extern void func_8002B74C(void);
extern signed char func_80064FA4(void);
extern void func_80064B98(int, int, int, int, int);
extern u16 func_80033FC8(int, int, int, int, int);
extern u16 func_80033BB4(Actor *, int);
extern void func_800341AC(Actor *);

void func_80033E48(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *c = func_80031D00();
    int d;
    if (c) {
#define ABS(x) ((x) < 0 ? -(x) : (x))
        if (ABS(c->actor->x - g_player_controller->actor->x) < 0x19000 || (c->field6BC & 0x200))
            func_80031EF0(actor);
    }
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    g_current_controller->field6C2 = 12;
    g_current_controller->action = 0x201;
    g_current_controller->args[2] = 4;
    if (func_80033FC8(12, 16, 3, 0x7851, 0x18) == 0x8000) {
        g_current_controller->action = 0x60C;
        actor_clear_motion(actor);
        if (func_80033BB4(actor, 8) == 0x4000) {
            g_current_controller->field68C = 0;
            actor->step = 0xB47A;
            func_800341AC(actor);
        }
    }
    g_current_controller->action = 0x60C;
    func_80032B48();
}
