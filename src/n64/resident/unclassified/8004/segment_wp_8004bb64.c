#include "actors.h"
extern Controller *controller_clone_alloc(int, Process);
extern void projectile_remove_actor_and_exit(Actor *actor);
extern void sfx_play_panned(int, int, int);
extern short field_80111F98;
extern int field_80111DB8, field_802E7E08, field_802C0FA4;
extern int mirror_frame_ticks;
extern int field_800A1604;
extern byte *field_80291C10;
extern byte field_802C1B88[];
extern void effect_create_mirrored_pair(void);
extern void model_launch_long_ice_quads(void);

typedef struct {
    byte pad[0x680];
    int field680, field684, field688;
} ControllerWords680;

void special_ice_impact_process(void)
{
    Actor *self;
    byte *saved_stream;
    Controller *c;
    int y, x, z;
    Actor *a;

    g_current_controller->field69C = 0x100;
    self = g_current_controller->actor;
    sfx_play_panned(1, 0, field_802C1B88[5]);
    g_current_controller->action = 0x500;
    a = g_current_controller->actor;
    a->velocity_y = 0;
    a->velocity_x = 0;
    y = self->y;
    if (field_80111F98 == 1)
        y = g_current_controller->actor->y - 0x1E00;
    else if (field_80111F98 == 2)
        y += 0xC800;
    x = g_player_controller->opponent_actor->x;
    self->y = y;
    self->x = x;
    saved_stream = g_current_controller->stream;
    g_current_controller->stream = (byte *)0xF88;
    g_current_controller->args[6] = (u32)field_80291C10;
    g_current_controller->args[7] = 7;
    field_800A1604 = 1;
    mirror_frame_ticks = 4;
    if (g_current_controller->actor->render & 0x10)
        field_80111DB8 = self->x + 0x3200;
    else
        field_80111DB8 = self->x - 0x3200;
    z = g_current_controller->actor->z;
    field_802E7E08 = y;
    ((ControllerWords680 *)g_current_controller)->field684 = y;
    ((ControllerWords680 *)g_current_controller)->field680 = field_80111DB8;
    ((ControllerWords680 *)g_current_controller)->field688 = 0xF0;
    field_802C0FA4 = z;
    controller_clone_alloc(0x100, effect_create_mirrored_pair);
    g_current_controller->stream = saved_stream;
    c = controller_clone_alloc(0x100, model_launch_long_ice_quads);
    c->arg0 = field_80111DB8;
    c->arg1 = (struct Pickup *)(field_802E7E08 - 0xD600);
    c->args[0] = field_802C0FA4;
    projectile_remove_actor_and_exit(self);
}
