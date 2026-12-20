#include "action_calls.h"
#include "scene_trigger.h"
typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;
extern Region *field_80111FF8;
extern Trigger *scene_trigger;
extern int field_80111E0C, D_8009A8F8, D_800C25CC;
typedef struct { byte pad0[0x6D0]; int field6D0; } Stage729C;
extern Stage729C *field_802E729C;
extern short field_802F5C30[];
extern byte field_802F69A8[];
extern void camera_shake_unit_amplitude(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern void func_80064EC8(int, int, signed char, void *);
extern void scene_advance_frame(int);

void func_802F0700(void)
{
    int unused[36];
    byte buf[0x18];
    int *p;
    int saved, i, j, step;

    scene_trigger[64].active = 0;
    *(int *)&g_current_controller->actor = 2;
    g_current_controller->args[6] = 6;
    controller_clone_alloc(0x15, camera_shake_unit_amplitude);
    D_8009A8F8 = 0x30000;
    D_800C25CC = 0x1C2;
    *(int *)buf = 0x100;
    buf[11] = 1;
    wess_play_tagged_event_with_params(0x216, 1, (int)buf);
    func_80064EC8(0x6C, 0xC, 0, field_802F69A8);
    gameplay_sfx_wrapper(0x6A, 0, 0x40);
    controller_wait(0x3C);
    field_802E729C->field6D0 += 0x200;
    scene_trigger[62].active = 0;
    p = &field_80111E0C;
    saved = *p;
    *p = 0x100;
    for (i = 0; i < 30; i++) {
        for (j = 0; field_802F5C30[j] != -1; j++)
            scene_advance_frame(field_802F5C30[j]);
        controller_wait(2);
    }
    step = 0x10;
    for (i = 0; i < 45; i++) {
        for (j = 0; field_802F5C30[j] != -1; j++)
            field_80111FF8[field_802F5C30[j]].y += step;
        step += 4;
        controller_wait(2);
    }
    field_80111E0C = saved;
    controller_exit_current();
}
