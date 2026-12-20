#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern void func_800604CC(void);
extern short field_800A1614;

void func_800566AC(void)
{
    Controller *c = g_current_controller;
    Actor *actor = c->actor;
    int x;
    c->args[3] = 5;
    c->args[2] = actor->z;
    field_800A1614 = 0;
    if (actor->render & 0x10) {
        x = actor->x - 0x5000;
        c->records = (struct Pickup *)x;
        c->arg0 = x;
    } else {
        x = actor->x + 0x3200;
        c->records = (struct Pickup *)x;
        c->arg0 = x;
    }
    g_current_controller->args[0] = g_current_controller->args[1] = actor->y + 0x5000;
    controller_clone_alloc(0x15, func_800604CC);
    controller_wait(2);
    field_800A1614 = 0x10;
    controller_clone_alloc(0x15, func_800604CC);
    controller_wait(2);
    field_800A1614 = 0;
    controller_exit_current();
}
