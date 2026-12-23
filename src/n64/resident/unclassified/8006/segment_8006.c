/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
#include "action_calls.h"
extern void wess_play_event(int id);
extern void prison_bridge_boss_apply_damage(int amount);
extern void prison_bridge_boss_heavy_hit(void);
extern short field_800C11BE;

void audio_play_event(int arg0)
{
    wess_play_event(arg0);
}

void prison_bridge_boss_strong_hit(void)
{
    field_800C11BE = -2;
    prison_bridge_boss_apply_damage(0xA);
    prison_bridge_boss_heavy_hit();
}
