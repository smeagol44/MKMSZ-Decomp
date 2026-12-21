#include "actors.h"
extern Controller *find_projectile_controller(void);
int func_80009B84(void) {
    if (!find_projectile_controller()) return 0x8000;
    return 0x4000;
}
