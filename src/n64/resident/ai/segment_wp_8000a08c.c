#include "actors.h"
extern int projectile_predicted_x(void);

int decision_test_projectile_near(void)
{
    if (((projectile_predicted_x() - g_current_controller->actor->x) < 0
             ? (g_current_controller->actor->x - projectile_predicted_x())
             : (projectile_predicted_x() - g_current_controller->actor->x)) > 0x1A400)
        return 0x4000;
    return 0x8000;
}
