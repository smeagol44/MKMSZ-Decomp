#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_exit_current(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void func_80060A3C(void);
extern void model_launch_long_ice_quads(void);
extern byte field_802C1B88[];
extern int field_80291C10;
extern int field_800A1604;
extern int mirror_frame_ticks;
extern int field_80111DB8;
extern int field_802E7E08;
extern int field_802C0FA4;

void func_8004BA4C(void)
{
    Controller *c;
    Controller *clone;
    byte *stream;
    int a, b;

    g_current_controller->field69C = 0x100;
    sfx_play_panned(1, 0, field_802C1B88[5]);
    c = g_current_controller;
    stream = c->stream;
    a = c->arg0;
    b = (int)c->records;
    field_800A1604 = 1;
    mirror_frame_ticks = 4;
    c->stream = (byte *)0xF88;
    c->args[7] = 7;
    c->args[6] = field_80291C10;
    c->field688 = 0xF0;
    field_80111DB8 = a;
    field_802E7E08 = b;
    field_802C0FA4 = c->args[0];
    c->field680 = a;
    c->field684 = (Controller *)b;
    controller_clone_alloc(0x100, (Process)func_80060A3C);
    g_current_controller->stream = stream;
    clone = controller_clone_alloc(0x100, (Process)model_launch_long_ice_quads);
    clone->arg0 = field_80111DB8;
    clone->records = (struct Pickup *)(field_802E7E08 - 0xD600);
    clone->args[0] = field_802C0FA4;
    controller_exit_current();
}
