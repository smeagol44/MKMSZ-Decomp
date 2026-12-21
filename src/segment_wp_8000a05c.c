#include "actors.h"
extern Controller *find_projectile_controller(void);

int func_8000A05C(void)
{
    if (!find_projectile_controller()) return 0x4000;
    return 0x8000;
}
