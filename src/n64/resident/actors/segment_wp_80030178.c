#include "locomotion.h"
extern Locomotion field_8009F86C[];
int actor_prepare_forward_step(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c = g_current_controller;
    int speed;
    c->arg0 = field_8009F86C[a->field78].period;
    if (a->render & ACTOR_FLIP_X)
        speed = -(field_8009F86C[a->field78].speed << 4);
    else
        speed = field_8009F86C[a->field78].speed << 4;
    /* This argument slot carries a signed speed here. */
    c->records = (struct Pickup *)speed;
    g_current_controller->action = 0x305;
    g_current_controller->args[0] = 1;
    return 1;
}
