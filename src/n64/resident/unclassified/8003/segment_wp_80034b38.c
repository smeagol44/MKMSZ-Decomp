#include "actors.h"
void actor_reduce_block_push(Actor *a, int d) {
    int v = a->field14;
    if (v < 0) { d = d + v; if (d > 0) d = 0; } else { d = v - d; if (d < 0) d = 0; }
    a->field14 = d;
    *(int *)((byte *)a + 0x58) = d;
}
