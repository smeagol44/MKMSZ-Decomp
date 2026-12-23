/* Player state changes: falling, waiting and recovering. */
#include "action_calls.h"
#include "restart.h"
#include "actors.h"

extern byte input_map_empty[];
extern void fighter_land_vertical_jump(void);
extern void actor_apply_normal_palette(void);
extern void monk_drop_weapon(Actor *);
extern void grunt_drop_weapon(Actor *);
extern byte input_map_vertical_jump[];
extern void action_run_recovery(u16 action, u16 ticks);
extern void pickup_action(void);
extern u16 D_802E8290;
extern u16 D_802E8292;
extern int actor_top_pixels(Actor *a);
extern int actor_bottom_pixels(Actor *a);
#define TOP actor_top_pixels(g_current_controller->actor)
#define BOT actor_bottom_pixels(g_current_controller->actor)
extern void actor_flip_facing(byte *actor);
extern void action_begin(Actor *actor);
extern void action_begin_special(Actor *a);

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void fighter_fall_process(void)
{
    actor_set_input_map(g_current_controller->actor, (int) input_map_empty);
    actor_set_input_map(g_current_controller->actor, (int)input_map_vertical_jump);
    g_current_controller->action = 0x30A;
    g_current_controller->args[4] = 0;
    actor_apply_normal_palette();
    monk_drop_weapon(g_current_controller->actor);
    grunt_drop_weapon(g_current_controller->actor);
    if (g_current_controller->trait_flags & 0x10)
{
        actor_run_airborne_motion(g_current_controller->actor, 0xD, 0xD, 0x7851, 4, 0);
    } else {
        animation_select_stream(0U, 0x16);
        g_current_controller->stream += 4;
        animation_advance((byte *) g_current_controller->actor);
        g_current_controller->args[4] = 0;
        actor_run_airborne_motion(g_current_controller->actor, 0xD, 0xD, 0x7851, 4, -1);
        fighter_land_vertical_jump();
    }
    action_exit(g_current_controller->actor);
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void player_catch_floor_end_process(void)
{

    g_current_controller->request = 1;
    RESUME(pickup_action);
}

int fighter_is_low(void)
{
    volatile int d = (TOP - BOT) < 0 ? (BOT - TOP) : (TOP - BOT);
    if (d < 0x50) return 0x8000;
    return 0x4000;
}

void player_wait_projectile_recovery(int arg0)
{
    g_current_controller->action = 0x604;
    controller_wait(arg0 & 0xFFFF);
}

void player_begin_projectile_recovery(void)
{
    g_current_controller->action = 0x604;
}

void action_begin_by_mode(u16 mode, u16 action, u16 flip, Actor *actor)
{
    switch (mode) {
    case 0:
        action_begin_special(actor);
        g_current_controller->action = action;
        break;
    case 1:
        g_current_controller->action = action;
        action_begin(actor);
        break;
    case 2:
        action_begin(actor);
        break;
    }
    if (flip == 1)
        actor_flip_facing((byte *)actor);
}

void player_wait_and_recover(int arg0)
{
    controller_wait(0x10);
    action_run_recovery(0U, arg0 & 0xFFFF);
}

int controller_is_player(void) {
    if (g_current_controller->control_flags & 1) return 0x8000;
    return 0x4000;
}

u16 func_8005ABA0(Actor *actor)
{
    if (actor->tag != 1)
        return D_802E8292;
    return D_802E8290;
}
