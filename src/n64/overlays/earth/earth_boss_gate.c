/* Earth: rope reaction and the gate after the boss. */
#include "action_calls.h"
#include "triples.h"
#include "restart.h"
#include "actors.h"

extern void pickup_action(void);
extern void sfx_play_hit_37_or_38(void);
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void actor_set_input_map(Actor *a, int value);
extern void scene_advance_from_source(int, int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_at_world_x(int);
extern void D_80062D60(void);
extern void D_802EECAC(void);
extern byte input_map_empty[];
extern byte input_map_standing[];
extern short special_lock;
extern byte *scene_objects;
extern unsigned short g_stage_selector;
extern byte *D_802E729C;

void earth_hold_object_word(void)
{
    *(int *)(g_current_controller->arg0 + 0x44) = 10;
    while ((short)(*(int *)&g_current_controller->arg1)--)
        controller_wait(2);
    *(int *)(g_current_controller->arg0 + 0x44) = 0;
    controller_exit_current();
}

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

void earth_rope_hit_reaction(void)
{
    Actor *companion;

    sfx_play_hit_37_or_38();
    /* The rope must already have its companion. Stock code performs an
     * unconditional write through this pointer after the hit reaction. */
    companion = g_current_controller->companion;
    companion->flags |= 0x20;
    animation_select_stream(0U, 0x30);
    animation_advance((byte *) player_actor);
    controller_wait(4);
    animation_advance((byte *) player_actor);
    controller_wait(4);
    animation_advance((byte *) player_actor);
    controller_wait(4);
    animation_select_stream(0U, 0x28);
    g_current_controller->stream += 0x10;
    animation_rate_init(2U);
    g_current_controller->request = 1;
    RESUME_WITH_TARGET(pickup_action);
}
