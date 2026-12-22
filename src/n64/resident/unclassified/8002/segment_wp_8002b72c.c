#include "actors.h"
int controller_test_input(Controller *c, int mask) { if (*c->input & mask) return 0x8000; return 0x4000; }
