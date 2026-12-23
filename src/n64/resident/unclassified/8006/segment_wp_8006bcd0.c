#include "action_calls.h"
extern Controller *field_800C11CC;
extern Actor *field_802C1900;
extern byte field_800B12DC[];
extern void func_8005EF5C(int, byte *, int, int, int, int);
typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;
extern Region *field_8010BCA0;

void earth_boss_step_dust(void)
{
    int n = 7;
    int dx = 0;
    int dy = 0;
    int fx, off, x;
    if (field_800C11CC->action == 0x300) {
        n = 6;
    } else if (g_current_controller->args[6] == 6 && (field_802C1900->render & 0x10)) {
        dx = 0x3200;
        n = 6;
        dy = 0x2800;
    } else if (!(field_802C1900->render & 0x10)) {
        dx = 0x2800;
        dy = -0x1400;
        if (g_current_controller->args[6] == 11) {
            n = 6;
            dx = 0;
            dy = 0x1400;
        }
    }
    g_current_controller->actor = 0;
    off = (field_8010BCA0[g_current_controller->args[6]].x * 0xE0 >> 8) << 8;
    fx = field_802C1900->x;
    x = (!(field_802C1900->render & 0x10) ? fx - off : off + fx) + dx;
    func_8005EF5C(3, field_800B12DC, x, field_802C1900->y + dy, n, 0x30);
    if (g_current_controller->actor) *(short *)&g_current_controller->actor->draw_priority = -3;
    controller_exit_current();
}
