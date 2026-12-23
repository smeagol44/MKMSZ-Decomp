#include "action_calls.h"

typedef struct { byte pad[0x30]; int y; byte pad34[0x14]; } Region;
extern Region *scene_objects;
extern byte input_map_empty[];
extern byte D_800B16C0[];
extern byte *player_package;
extern int palette_acquire(byte *source, short count, short mode);

void player_crushed_action(void)
{
    int pal;
    g_current_controller->action = 0x502;
    g_current_controller->health = 0;
    g_current_controller->field69C = 0xDEADBEEF;
    actor_set_input_map(g_current_controller->actor, (int)input_map_empty);
    actor_clear_motion(g_current_controller->actor);
    gameplay_sfx_wrapper(0x1A, 0, sfx_pan_from_view());
    while (scene_objects[g_player_controller->args[7]].y != g_player_controller->args[6])
        controller_wait(1);
    pal = palette_acquire(D_800B16C0, 0x100, 0);
    player_actor->palette = pal - 0x80;
    player_actor->flags &= ~0x10;
    player_actor->y = g_player_controller->args[6] << 8;
    if (pal >= 0) {
        g_current_controller->stream = player_package + *(int *)(player_package + 0xFC4);
        animation_advance((byte *)player_actor);
        controller_wait(8);
        animation_play_phase(8);
    }
    controller_wait(10000);
}
