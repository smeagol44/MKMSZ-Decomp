#include "actors.h"
extern int controller_opponent_side(Controller *);
extern int controller_test_input(Controller *, int);
u16 controller_test_toward_input(Controller *c) {
    return controller_test_input(c, (controller_opponent_side(c) & 0xFFFF) == 0x8000 ? 0x2000 : 0x8000);
}
