#include "action_calls.h"
extern void reaction_preamble(int, int, int, int);
extern void player_set_horizontal_velocity(byte *, u32);
extern void sfx_play_random_kind_sound(int, unsigned int, int, int, int);
extern void reaction_thrown_into_background(void), camera_shake_one_tick(void);

/* The installing encounter keeps another fighter in a live type 2..5
 * slot. The search takes the first matching type, skipping this process. */
void approach_reaction(void)
{
    Actor *actor = g_current_controller->actor;
    Controller *other;
    int i;
    u32 ticks;
    int delta;

    reaction_preamble(0, 0, 0, 0);
    for (i = 0; i < 4; i++) {
        other = controller_find_masked(i + 2, 0xFFFF);
        if (other) break;
    }
    actor_face_opponent(actor);
    ticks = 0;
    animation_select_stream(0, 0);
    animation_rate_init(4);
    do {
        animation_rate_advance();
        ticks++;
        controller_wait(1);
    } while ((other->action != 0x303) | ((int)ticks < 20));

    actor_face_opponent(actor);
    animation_select_stream(0, 1);
    animation_rate_init(6);
    if (g_current_controller->actor->render & 0x10)
        player_set_horizontal_velocity((byte *)actor, -0x50000);
    else
        player_set_horizontal_velocity((byte *)actor, 0x50000);
    do {
        int x, target;
        animation_rate_advance();
        controller_wait(1);
        x = actor->x;
        target = other->actor->x;
        delta = (int)((u32)x - target);
        if (delta < 0) delta = (int)((u32)target - x);
    } while (delta > 0x6E00);
    actor_clear_motion(actor);
    animation_select_stream(0, 4);
    animation_play_phase(3);
    controller_wait(20);
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), g_current_controller->actor->kind);
    animation_select_stream(0, 11);
    animation_play_phase(3);
    if (other->actor->x < actor->x)
        other->actor->render &= ~0x10;
    else
        other->actor->render |= 0x10;
    actor_install_reaction((int)reaction_thrown_into_background, other);
    camera_shake_one_tick();
    controller_wait(40);
    animation_play_phase(4);
    animation_select_stream(0, 0);
    animation_play_phase(8);
}
