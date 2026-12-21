#include "action_calls.h"
extern void player_set_horizontal_velocity(byte *, u32);

void actor_set_stride(void)
{
    Actor *actor;
    register Actor *first __asm__("$2") = g_current_controller->actor;
    register int forward __asm__("$16") = 0xB0000;
    int speed;
    register int mask __asm__("$2");
    int velocity;

    /* Kind 10 selects 0xB0000. The fast constant already includes
     * both set bits of the ordinary 0x90000 magnitude. */
    mask = -(first->field78 == 10);
    speed = (mask & forward) | 0x90000;
    animation_select_stream(0, 16);
    animation_rate_init(2);
    /* Reload the actor after both calls before testing facing. */
    actor = g_current_controller->actor;
    forward = speed;
    if (actor->render & 0x10)
        velocity = -speed;
    else {
        __asm__("" : "=r"(forward) : "0"(forward));
        velocity = forward;
    }
    player_set_horizontal_velocity((byte *)actor, (u32)velocity);
}
