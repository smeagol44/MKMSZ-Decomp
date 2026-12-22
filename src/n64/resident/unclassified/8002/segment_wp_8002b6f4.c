#include "actors.h"
extern int controller_test_input(Controller *, int);
int controller_test_back_input(Controller *c)
{
    return controller_test_input(c, (c->actor->render & 0x10) ? 0x2000 : 0x8000) & 0xFFFF;
}
