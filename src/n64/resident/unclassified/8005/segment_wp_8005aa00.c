#include "actors.h"

void fighter_wait_forever(void) {
    for (;;) controller_wait(0x100);
}
