#include "actors.h"
extern int enemy_counter_chance(void);
int enemy_counter_chance_inverted(void) {
    if ((enemy_counter_chance() & 0xFFFF) == 0x4000) return 0x8000;
    return 0x4000;
}
