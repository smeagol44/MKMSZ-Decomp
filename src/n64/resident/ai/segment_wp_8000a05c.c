#include "actors.h"
extern Controller *find_projectile_controller(void);

int decision_test_projectile_exists(void)
{
    if (!find_projectile_controller()) return 0x4000;
    return 0x8000;
}
