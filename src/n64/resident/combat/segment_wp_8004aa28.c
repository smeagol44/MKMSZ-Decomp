#include "action_trigger.h"
extern u32 field_802C0CE8;
/* The call at 8003CC28 also supplies a1. This leaf reads only a0. */
u16 combat_frames_since(u16 *timestamp, Actor *unused)
{
    u16 v = *timestamp;
    if (v == 0) return 0x780;
    return field_802C0CE8 - v;
}
