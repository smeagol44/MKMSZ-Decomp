#include "actors.h"
void controller_exit_current(void);
void controller_wait(int ticks);
void geometry_offset_decrease_increase(void)
{
    Controller *c = g_current_controller;
    Controller *t = (Controller *)c->arg0;
    int hi = (int)c->records;
    int lo = c->args[0];
    int step = c->args[1];
    int *flag = (int *)c->args[2];
    while ((int)t->records > hi) {
        t->records = (struct Pickup *)((int)t->records - step);
        controller_wait(2);
    }
    while ((int)t->records < lo) {
        t->records = (struct Pickup *)((int)t->records + step);
        controller_wait(2);
    }
    *flag = 0;
    controller_exit_current();
}
