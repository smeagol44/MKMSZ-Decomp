#include "actors.h"

void reaction_wait_for_replacement(void) {
    for (;;) controller_wait(1);
}
