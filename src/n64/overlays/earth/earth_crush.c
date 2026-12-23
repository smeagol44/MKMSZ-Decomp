#include "floor_search.h"
#include "action_calls.h"
#include "trigger_switch.h"
#include "target_access.h"
extern int field_802C0FF0, field_800C11A0;
extern byte field_8009F988[];
extern int actor_bottom_fixed(Actor *);
extern void pad_schedule_pulses(short, short, short, short, u16, u16, u16, u16);
extern void debris_run_piece_f90(void), debris_run_piece_f98(void), debris_run_piece_fbc(void);
extern void continue_panel_run(void);

#define SELF g_current_controller

void earth_player_crush_debris(void)
{
    Controller *child, *self;
    Actor *player;

    pad_schedule_pulses(25, 60, 15, 3, 0, 6, 5, 6);
    player_actor->layer = field_802C0FF0 + 1;
    SELF->args[3] = 25;
    SELF->args[2] = player_actor->z;
    SELF->arg0 = actor_left_fixed(player_actor) - 0x5000;
    SELF->arg1 = (struct Pickup *)((u32)actor_right_fixed(player_actor) + 0x5000);
    /* The platform action receives a floor height in +700. */
    SELF->args[0] = SELF->args[1] + 0xB900;
    SELF->args[1] += 0xE100;
    child = controller_clone_alloc(0x15, spawn_contact_burst);
    player = player_actor;
    self = SELF;
    /* Keep this before the first player-state change after the clone. */
    TARGET_AT(Actor *, child, 0x6E0) = player;
    self->action = 0x502;
    self->health = 0;
    self->field69C = 0xDEADBEEF;
    actor_set_input_map(self->actor, (int)field_8009F988);
    actor_clear_motion(SELF->actor);
    gameplay_sfx_wrapper(0x1A, 0, sfx_pan_from_view());
    player_actor->flags &= ~0x10;
    player_actor->flags |= 0x20;
    /* Keep the temporary floor index, then publish the debris height. */
    field_800C11A0 = find_floor_by_span(0, SELF->actor->x >> 8, (SELF->actor->y >> 8) + 100);
    if (field_800C11A0 != -1)
        field_800C11A0 = (u32)scene_floors[field_800C11A0].y << 8;
    else
        field_800C11A0 = g_player_controller->floor_y;
    SELF->arg0 = 0;
    SELF->args[7] = actor_bottom_fixed(player_actor);
    SELF->args[6] = player_actor->x - 0x4600;
    controller_clone_alloc(0x15, debris_run_piece_f90);
    SELF->args[6] = player_actor->x + 0x4600;
    controller_clone_alloc(0x15, debris_run_piece_f90);
    SELF->args[6] = player_actor->x - 0x1E00;
    controller_clone_alloc(0x15, debris_run_piece_f98);
    SELF->args[6] = player_actor->x + 0x1E00;
    controller_clone_alloc(0x15, debris_run_piece_f98);
    SELF->args[6] = player_actor->x;
    controller_clone_alloc(0x15, debris_run_piece_fbc);
    controller_wait(60);
    continue_panel_run();
}
