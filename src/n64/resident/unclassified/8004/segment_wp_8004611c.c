#include "effect_spawn.h"
#include "actors.h"
extern void texture_release(int);
extern void controller_exit_current(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern void actor_setup_0(u16 id, short mode);

void enemy_pulse_inward_process(void)
{
    int texture;
    spawn_effect_from_actor(g_current_controller->actor->kind, 12, 0x6c, 20, 90, &texture, 0x4ebd0);
    if (g_current_controller->actor->render & 0x10) {
        g_current_controller->actor->x -= 0xd200;
        player_set_horizontal_velocity((byte *)g_current_controller->actor, 0x78000);
    } else {
        g_current_controller->actor->x += 0xd200;
        player_set_horizontal_velocity((byte *)g_current_controller->actor, -0x78000);
    }
    g_current_controller->actor->y += 0x3700;
    actor_setup_0(3, 0x4d);
    texture_release(texture);
    actor_list_remove(g_current_controller->actor, &active_actors);
    controller_exit_current();
}
