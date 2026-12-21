#include "action_calls.h"
extern short field_800A1614;

/* The second burst samples the render bit before this process clears it. */
void launch_uppercut_bursts(void)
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
    controller_clone_alloc(0x15, spawn_contact_burst);
    controller_wait(2);
    field_800A1614 = 0x10;
    controller_clone_alloc(0x15, spawn_contact_burst);
    controller_wait(2);
    field_800A1614 = 0;
    controller_exit_current();
}
