#include "animation_frames.h"

/* Unlike animation_rate_init, neither period setter primes the timer. */
void animation_set_period_three(void)
{
    ANIMATION_PERIOD(g_current_controller) = 3;
}

void animation_set_period_six(void)
{
    ANIMATION_PERIOD(g_current_controller) = 6;
}

void animation_stage_linked_actor(void)
{
    g_current_controller->args[6] = (u32)g_current_controller->opponent_actor;
}

void animation_stage_attachment(void)
{
    g_current_controller->args[6] = (u32)g_current_controller->attachment;
}
