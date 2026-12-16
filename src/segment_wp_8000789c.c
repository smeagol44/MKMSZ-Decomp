#include "actors.h"
extern int func_80016008(int n);
extern u16 difficulty;
u16 func_8000789C(u16 *table) {
    short level = difficulty + g_current_controller->field6D0;
    int n;
    if (level >= 10) n = table[9];
    else if (level >= 0) n = table[level];
    else n = table[0];
    return func_80016008(n);
}
