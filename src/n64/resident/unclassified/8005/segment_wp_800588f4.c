#include "actors.h"
extern void func_80053028(int, int, int, int);

void reaction_wait_for_attacker(void) {
    func_80053028(0, 0, 1, 0);
    for (;;) controller_wait(1);
}
