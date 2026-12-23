/* Processes that move a second geometry offset back and forth. */
#include "actors.h"
#include "action_calls.h"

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

/* Complement of geometry_second_offset_increase_decrease. The first bound is tested before subtracting. */
void geometry_second_offset_decrease_increase(void)
{
    Controller *c = g_current_controller;
    Controller *target = (Controller *)c->arg0;
    int upper = (int)c->arg1;
    int lower = (int)c->args[0];
    u32 step = c->args[1];
    int *done = (int *)c->args[2];

    while ((int)target->args[0] > upper) {
        target->args[0] -= step;
        controller_wait(2);
    }
    while ((int)target->args[0] < lower) {
        target->args[0] += step;
        controller_wait(2);
    }
    *done = 0;
    controller_exit_current();
}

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
