#include "actors.h"
extern int enemy_counter_chance(void);
int func_8000A3E8(void) {
    if ((enemy_counter_chance() & 0xFFFF) == 0x4000) return 0x8000;
    return 0x4000;
}
