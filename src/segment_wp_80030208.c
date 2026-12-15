#include "actors.h"
typedef struct { short arg; short speed; } StreamPair;
extern StreamPair field_8009F8E4[];
int func_80030208(void)
{
    Actor *a = g_current_controller->actor;
    Controller *c = g_current_controller;
    int speed;
    c->arg0 = field_8009F8E4[a->field78].arg;
    if (a->render & 0x10)
        speed = field_8009F8E4[a->field78].speed << 4;
    else
        speed = -(field_8009F8E4[a->field78].speed << 4);
    c->records = (struct Pickup *)speed;
    g_current_controller->action = 0x307;
    g_current_controller->args[0] = 2;
    return 2;
}
