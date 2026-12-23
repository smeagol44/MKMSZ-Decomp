#include "actors.h"
void controller_exit_current(void);
void controller_wait(int ticks);
void geometry_second_offset_increase_decrease(void)
{
    Controller *c = g_current_controller;
    Controller *t = (Controller *)c->arg0;
    int lo = (int)c->arg1;
    int hi = c->args[0];
    int step = c->args[1];
    int *flag = (int *)c->args[2];
    while ((int)t->args[0] < hi) {
        t->args[0] += step;
        controller_wait(2);
    }
    while ((int)t->args[0] > lo) {
        t->args[0] -= step;
        controller_wait(2);
    }
    *flag = 0;
    controller_exit_current();
}
