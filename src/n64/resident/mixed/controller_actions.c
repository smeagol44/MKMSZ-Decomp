#include "paired_animation.h"
#include "actors.h"
#include "encounter_pose.h"

extern void controller_wait(int), animation_play_phase(u16), animation_select_second_phase(int);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void fighter_play_landing_sound(void), fighter_get_up(int), reaction_reset_victim(void);
extern void actor_face_opponent(Actor *), func_80053028(int, int, int, int);
extern void actor_set_velocity_from_opponent(Controller *, Actor *, int), reaction_block_stun(int, int);
extern void fighter_check_defeat(void), animation_repeat_get_up_phase(u16, u16);
extern void animation_step_secondary_at_word(u16, short), action_exit(Actor *);
extern void fighter_land_vertical_jump(void);
extern int controller_is_player(void);
extern u32 field_802E7230, field_802C0CE8;

void reaction_run_launch(void)
{
    int delay;
    Controller *c = g_current_controller;
    c->args[4] = 0;
    actor_run_airborne_motion(c->actor, 0x2B333, -0x7851E, 0x7851, 5, 30);
    fighter_play_landing_sound();
    animation_select_second_phase(30);
    if ((u16)controller_is_player() == 0x8000) {
        animation_play_phase(5);
        delay = 4;
    } else {
        controller_wait(1);
        controller_wait(1);
        delay = 1;
    }
    controller_wait(delay);
    fighter_get_up(33);
}

void reaction_begin_facing_opponent(void)
{
    Actor *actor = g_current_controller->actor;
    reaction_reset_victim();
    actor_face_opponent(actor);
}

void reaction_block_standard(int value)
{
    Controller *c;
    func_80053028(1, 0, 0, value);
    c = g_current_controller;
    actor_set_velocity_from_opponent(c, c->actor, 0x2B333);
    reaction_block_stun(3, 2);
}

void fighter_land_knockdown(void)
{
    fighter_play_landing_sound();
    animation_repeat_get_up_phase(3, 1);
    controller_wait(4);
    fighter_check_defeat();
    fighter_get_up(33);
}

void actor_push_from_opponent(int value)
{
    Controller *c = g_current_controller;
    actor_set_velocity_from_opponent(c, c->actor, value);
}

void special_slide_recover(Actor *actor)
{
    animation_step_secondary_at_word(1, 2);
    controller_wait(4);
    animation_step_secondary_at_word(0, 2);
    controller_wait(4);
    field_802E7230 = field_802C0CE8;
    action_exit(actor);
}

void fighter_drop_from_air_action(void)
{
    Controller *c = g_current_controller;
    c->args[4] = 0;
    actor_run_airborne_motion(c->actor, 0, 0x168F5, 0x7851, 0xFFF, -1);
    fighter_land_vertical_jump();
}

/* Installing a fresh entry replaces the held coroutine, including its
 * stack. Give the release entry the cursor advanced on its behalf. */
void throw_release_partner(Process release)
{
    Controller *c;
    actor_restart_linked_action(0, release);
    c = g_current_controller;
    c->opponent->airborne_ticks = 1;
    c->actor->flags &= ~0x100;
    c->opponent->stream = (byte *)c->args[7];
}

void scene_play_poses_backward(void)
{
    int value;
    do {
        value = encounter_pose_step_reverse();
        controller_wait(2);
    } while (value >= 2);
}
