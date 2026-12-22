#include "actors.h"
int actor_history_side(Actor *a) { if (a->render & 0x10) return 0x4000; return 0x8000; }
