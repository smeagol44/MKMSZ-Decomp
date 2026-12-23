#include "actors.h"
extern Controller *controller_clone_alloc(int, Process);
extern void projectile_remove_actor_and_exit(Actor *actor);
extern void sfx_play_panned(int, int, int);
extern short ice_direction;
extern int effect_spawn_x, effect_spawn_y, effect_spawn_z;
extern int mirror_frame_ticks;
extern int field_800A1604;
extern byte *player_package;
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
    if (ice_direction == 1)
        y = g_current_controller->actor->y - 0x1E00;
    else if (ice_direction == 2)
        y += 0xC800;
    x = g_player_controller->opponent_actor->x;
    self->y = y;
    self->x = x;
    saved_stream = g_current_controller->stream;
    g_current_controller->stream = (byte *)0xF88;
    g_current_controller->args[6] = (u32)player_package;
    g_current_controller->args[7] = 7;
    field_800A1604 = 1;
    mirror_frame_ticks = 4;
    if (g_current_controller->actor->render & 0x10)
        effect_spawn_x = self->x + 0x3200;
    else
        effect_spawn_x = self->x - 0x3200;
    z = g_current_controller->actor->z;
    effect_spawn_y = y;
    ((ControllerWords680 *)g_current_controller)->field684 = y;
    ((ControllerWords680 *)g_current_controller)->field680 = effect_spawn_x;
    ((ControllerWords680 *)g_current_controller)->field688 = 0xF0;
    effect_spawn_z = z;
    controller_clone_alloc(0x100, effect_create_mirrored_pair);
    g_current_controller->stream = saved_stream;
    c = controller_clone_alloc(0x100, model_launch_long_ice_quads);
    c->arg0 = effect_spawn_x;
    c->arg1 = (struct Pickup *)(effect_spawn_y - 0xD600);
    c->args[0] = effect_spawn_z;
    projectile_remove_actor_and_exit(self);
}
