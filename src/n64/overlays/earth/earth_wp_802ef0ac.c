#include "actors.h"
extern Controller *controller_clone_alloc(int type, Process entry);
extern void controller_wait(int ticks);
extern void actor_set_input_map(Actor *a, int value);
extern void scene_advance_from_source(int, int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void pickup_action(void);
extern void D_80062D60(void);
extern void D_802EECAC(void);
extern byte input_map_empty[];
extern byte input_map_standing[];
extern short special_lock;
extern byte *scene_objects;
extern unsigned short g_stage_selector;
extern byte *D_802E729C;

void earth_reopen_boss_gate(void)
{
    int i;
    int flag;

    g_stage_selector = 5;
    controller_clone_alloc(0x15, D_80062D60);
    while (player_actor->x > 0x1B2778 ||
           ((g_player_controller->action != 0x303) & (g_player_controller->action != 0x305) &&
            (g_player_controller->action != 0x307) & (g_player_controller->action != 0x30E)))
        controller_wait(2);
    actor_set_input_map(player_actor, (int)input_map_empty);
    special_lock = 1;
    flag = 1;
    install_action(g_player_controller, D_802EECAC);
    gameplay_sfx_wrapper(0xCA, 0, sfx_pan_at_world_x(*(int *)(scene_objects + 0x122FC)));
    for (i = 1; i < *(short *)(scene_objects + 0x100BA) - 1; i++) {
        scene_advance_from_source(0x40A, 0x390);
        controller_wait(4);
    }
    if (flag) {
        actor_set_input_map(player_actor, (int)input_map_standing);
        special_lock = 0;
        g_player_controller->request = 1;
        install_action(g_player_controller, pickup_action);
    }
    *(int *)(D_802E729C + 0x784) = 0xDE1;
}
