#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_exit_current(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void effect_create_mirrored_pair(void);
extern void model_launch_long_ice_quads(void);
extern byte field_802C1B88[];
extern int player_package;
extern int field_800A1604;
extern int mirror_frame_ticks;
extern int effect_spawn_x;
extern int effect_spawn_y;
extern int effect_spawn_z;

void special_ice_impact(void)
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
    b = (int)c->arg1;
    field_800A1604 = 1;
    mirror_frame_ticks = 4;
    c->stream = (byte *)0xF88;
    c->args[7] = 7;
    c->args[6] = player_package;
    c->field688 = 0xF0;
    effect_spawn_x = a;
    effect_spawn_y = b;
    effect_spawn_z = c->args[0];
    c->field680 = a;
    c->field684 = (Controller *)b;
    controller_clone_alloc(0x100, (Process)effect_create_mirrored_pair);
    g_current_controller->stream = stream;
    clone = controller_clone_alloc(0x100, (Process)model_launch_long_ice_quads);
    clone->arg0 = effect_spawn_x;
    clone->arg1 = (struct Pickup *)(effect_spawn_y - 0xD600);
    clone->args[0] = effect_spawn_z;
    controller_exit_current();
}
