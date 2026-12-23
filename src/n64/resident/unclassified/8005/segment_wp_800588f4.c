#include "actors.h"
extern void reaction_preamble(int, int, int, int);

void reaction_wait_for_attacker(void) {
    reaction_preamble(0, 0, 1, 0);
    for (;;) controller_wait(1);
}
