#include "actors.h"
typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;
extern Region *field_80111FF8;
extern byte field_800B12DC[];
extern void func_8005EF5C(int, byte *, int, int, int, int);
extern void controller_swap(Controller *a, Controller *b);

/* The first request starts the owner. Reuse its actor as the template
 * for four duplicates, then swap the newest child with the owner. */
void temple_launch_five_effects(int index)
{
    Actor *template_actor;

    g_current_controller->actor = 0;
    func_8005EF5C(3, field_800B12DC, ((u32)field_80111FF8[index].x << 8) - 0x8000, (u32)field_80111FF8[index].y << 8, 0, 0x30);
    g_current_controller->args[6] = (u32)g_current_controller->next;
    template_actor = g_current_controller->actor;
    func_8005EF5C(3, field_800B12DC, ((u32)field_80111FF8[index].x << 8) + 0x4000, ((u32)field_80111FF8[index].y << 8) + 0xE00, 0, 0);
    g_current_controller->actor = template_actor;
    func_8005EF5C(3, field_800B12DC, (u32)field_80111FF8[index].x << 8, ((u32)field_80111FF8[index].y << 8) + 0x1800, 0, 0);
    g_current_controller->actor = template_actor;
    func_8005EF5C(3, field_800B12DC, ((u32)field_80111FF8[index].x << 8) - 0x4000, ((u32)field_80111FF8[index].y << 8) + 0xE00, 0, 0);
    g_current_controller->actor = template_actor;
    func_8005EF5C(3, field_800B12DC, ((u32)field_80111FF8[index].x << 8) + 0x8000, (u32)field_80111FF8[index].y << 8, 0, 0);
    controller_swap((Controller *)g_current_controller->args[6], g_current_controller->next);
}
