#include "stage_sound.h"

extern void critical_enter_stub(void);
extern void critical_leave_stub(void);
extern int random_spread(int limit);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);

void sfx_play_tagged(int slot, int tag, int pan, void *record)
{
    int unused[8];
    SoundTrigger *params = record;
    params->flags = SFX_LEVEL_PAN_BEND;
    params->level = field_800A1730[slot].primary.bytes.level + random_spread(field_800A1730[slot].levelRange);
    params->pan = pan;
    params->pitchBend = field_800A1730[slot].baseBend + random_spread(field_800A1730[slot].bendRange);
    critical_enter_stub();
    critical_leave_stub();
    wess_play_tagged_event_with_params(field_800A1730[slot].sequence, tag, (int)params);
    critical_enter_stub();
    critical_leave_stub();
}
