#include "locomotion.h"

extern Locomotion field_8009F86C[];
extern Locomotion field_8009F8E4[];

int actor_prepare_forward_step(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c = g_current_controller;
    int speed;
    c->arg0 = field_8009F86C[a->kind].period;
    if (a->render & ACTOR_FLIP_X)
        speed = -(field_8009F86C[a->kind].speed << 4);
    else
        speed = field_8009F86C[a->kind].speed << 4;
    /* This argument slot carries a signed speed here. */
    c->arg1 = (struct Pickup *)speed;
    g_current_controller->action = 0x305;
    g_current_controller->args[0] = 1;
    return 1;
}

int actor_prepare_backward_step(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c = g_current_controller;
    int speed;
    c->arg0 = field_8009F8E4[a->kind].period;
    if (a->render & ACTOR_FLIP_X)
        speed = field_8009F8E4[a->kind].speed << 4;
    else
        speed = -(field_8009F8E4[a->kind].speed << 4);
    /* This argument slot carries a signed speed here. */
    c->arg1 = (struct Pickup *)speed;
    g_current_controller->action = 0x307;
    g_current_controller->args[0] = 2;
    return 2;
}
