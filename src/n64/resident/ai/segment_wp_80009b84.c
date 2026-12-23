#include "actors.h"
extern Controller *find_projectile_controller(void);
int decision_test_no_projectile(void) {
    if (!find_projectile_controller()) return 0x8000;
    return 0x4000;
}
