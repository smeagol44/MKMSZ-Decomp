#include "target_access.h"
#include "floor_search.h"
#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void sfx_play_random_kind_sound(int, int, int, int, int);
extern void camera_shake_one_tick(void), animation_seek_before_terminator(void), hit_blood_start(void);
extern int controller_opponent_side(Controller *);
extern FloorSearchRow *scene_floors;
void reaction_follow_attacker_x(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *other = g_current_controller->opponent;
    int y = find_floor_by_span(0x30, actor->x >> 8, actor->y >> 8);
    y = TARGET_AT(u32, scene_floors, (u32)y * sizeof(FloorSearchRow) + 4) << 8;
    g_current_controller->stream = (byte *)controller_opponent_side(g_current_controller);
    g_current_controller->args[6] = g_current_controller->actor->x;
    g_current_controller->args[7] = g_current_controller->actor->y;
    g_current_controller->arg0 = g_current_controller->actor->z;
    controller_clone_alloc(0x15, hit_blood_start);
    camera_shake_one_tick();
    sfx_play_random_kind_sound(13, 3, 0, sfx_pan_from_view(), g_current_controller->opponent_actor->kind);
    sfx_play_random_kind_sound(6, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    reaction_preamble(0, 0, 0, 0);
    actor->y = y;
    animation_select_stream(0, 0x20);
    animation_seek_before_terminator();
    animation_advance((byte *)actor);
    controller_wait(1);
    do {
        g_current_controller->actor->x = other->actor->x;
        controller_wait(1);
    } while (g_current_controller->opponent->action == 0x11A);
    action_exit(actor);
}
