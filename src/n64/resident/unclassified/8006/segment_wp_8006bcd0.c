#include "action_calls.h"
extern Controller *earth_boss;
extern Actor *encounter_actor;
extern byte field_800B12DC[];
extern void effect_create_actor(int, byte *, int, int, int, int);
typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;
extern Region *earth_boss_pose;

void earth_boss_step_dust(void)
{
    int n = 7;
    int dx = 0;
    int dy = 0;
    int fx, off, x;
    if (earth_boss->action == 0x300) {
        n = 6;
    } else if (g_current_controller->args[6] == 6 && (encounter_actor->render & 0x10)) {
        dx = 0x3200;
        n = 6;
        dy = 0x2800;
    } else if (!(encounter_actor->render & 0x10)) {
        dx = 0x2800;
        dy = -0x1400;
        if (g_current_controller->args[6] == 11) {
            n = 6;
            dx = 0;
            dy = 0x1400;
        }
    }
    g_current_controller->actor = 0;
    off = (earth_boss_pose[g_current_controller->args[6]].x * 0xE0 >> 8) << 8;
    fx = encounter_actor->x;
    x = (!(encounter_actor->render & 0x10) ? fx - off : off + fx) + dx;
    effect_create_actor(3, field_800B12DC, x, encounter_actor->y + dy, n, 0x30);
    if (g_current_controller->actor) *(short *)&g_current_controller->actor->draw_priority = -3;
    controller_exit_current();
}
