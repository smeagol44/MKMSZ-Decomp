#include "actors.h"
void controller_exit_current(void);
void controller_wait(int ticks);
void geometry_offset_decrease_increase(void)
{
    Controller *c = g_current_controller;
    Controller *t = (Controller *)c->arg0;
    int hi = (int)c->arg1;
    int lo = c->args[0];
    int step = c->args[1];
    int *flag = (int *)c->args[2];
    while ((int)t->arg1 > hi) {
        t->arg1 = (struct Pickup *)((int)t->arg1 - step);
        controller_wait(2);
    }
    while ((int)t->arg1 < lo) {
        t->arg1 = (struct Pickup *)((int)t->arg1 + step);
        controller_wait(2);
    }
    *flag = 0;
    controller_exit_current();
}
