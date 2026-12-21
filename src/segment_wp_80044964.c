#include "floor_search.h"
#include "action_calls.h"
extern FloorSearchRow *field_800C2568;
extern int D_802909E8, D_802C0FF4, D_800C244C, D_802E8224, D_802909F0;
extern void model_run_xz_quads(void), model_run_xy_quads(void);

void model_request_floor_and_xy_quads(int red, int green, int blue, int radius, int xy_steps)
{
    int x = g_current_controller->arg0;
    int y = (int)g_current_controller->records;
    int z = g_current_controller->args[0];
    short idx = find_floor_by_span(0, x >> 8, y >> 8);
    /* The ground layer is optional. The XY layer gets the original
     * position after one tick even if the projection was skipped. */
    if (idx != -1) {
        D_802C0FF4 = 4;
        D_800C244C = -8;
        D_802909E8 = radius;
        D_802E8224 = 6;
        D_802909F0 = 0x18;
        g_current_controller->arg0 = x;
        g_current_controller->records = (struct Pickup *)((u32)field_800C2568[idx].y << 8);
        g_current_controller->args[0] = z;
        g_current_controller->args[2] = red;
        g_current_controller->args[3] = green;
        g_current_controller->args[4] = blue;
        controller_clone_alloc(0x15, model_run_xz_quads);
    }
    controller_wait(1);
    D_802C0FF4 = 2;
    D_800C244C = -1;
    D_802909E8 = radius;
    D_802E8224 = xy_steps;
    g_current_controller->arg0 = x;
    g_current_controller->records = (struct Pickup *)y;
    g_current_controller->args[0] = z;
    g_current_controller->args[2] = red;
    g_current_controller->args[3] = green;
    g_current_controller->args[4] = blue;
    controller_clone_alloc(0x15, model_run_xy_quads);
}
