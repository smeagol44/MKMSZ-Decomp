#include "animation_frames.h"
#include "paired_animation.h"
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16);
extern int animation_advance(byte *);

void animation_start_primary(short index)
{
    animation_select_stream(ANIMATION_PRIMARY, index);
    animation_advance((byte *)g_current_controller->actor);
}

void animation_play_primary(u16 ticks, short index)
{
    animation_select_stream(ANIMATION_PRIMARY, index);
    animation_play_phase(ticks);
}

void animation_play_secondary(u16 ticks, short index)
{
    animation_select_stream(ANIMATION_SECONDARY, index);
    animation_play_phase(ticks);
}

/* Both offset helpers skip raw words, including commands and their
 * operands. This offset is not a count of displayed frames. */
void animation_step_primary_at_word(u16 words, short index)
{
    animation_select_stream(ANIMATION_PRIMARY, index);
    g_current_controller->stream += words * 4;
    animation_advance((byte *)g_current_controller->actor);
}

void animation_step_secondary_at_word(u16 words, short index)
{
    animation_select_stream(ANIMATION_SECONDARY, index);
    g_current_controller->stream += words * 4;
    animation_advance((byte *)g_current_controller->actor);
}

void fighter_play_primary_5(void)
{
    animation_select_stream(ANIMATION_PRIMARY, 5);
    animation_play_phase(2);
}

void animation_play_throw_start(u16 ticks)
{
    animation_select_stream(ANIMATION_PRIMARY, THROW_START_SLOT);
    animation_play_phase(ticks);
}
