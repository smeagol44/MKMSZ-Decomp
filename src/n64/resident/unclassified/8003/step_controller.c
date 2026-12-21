#include "action_calls.h"

/* Complement of func_8003AD68. The first bound is tested before subtracting. */
void func_8003ACB0(void)
{
    Controller *c = g_current_controller;
    Controller *target = (Controller *)c->arg0;
    int upper = (int)c->records;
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
