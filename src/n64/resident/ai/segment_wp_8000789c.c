#include "actors.h"
extern int random_permille(int n);
extern u16 difficulty;
u16 enemy_level_chance(u16 *table) {
    short level = difficulty + g_current_controller->difficulty_bias;
    int n;
    if (level >= 10) n = table[9];
    else if (level >= 0) n = table[level];
    else n = table[0];
    return random_permille(n);
}
