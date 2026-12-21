#include "stage_sound.h"

extern void func_800008D4(void);
extern void func_800008DC(void);
extern int random_spread(int limit);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);

void sfx_play_at_level(int slot, int tag, int pan, int level)
{
    int unused[4];
    SoundTrigger *params = &D_802C1188.trigger;
    params->flags = SFX_LEVEL_PAN_BEND;
    params->level = level;
    params->pan = pan;
    params->pitchBend = field_800A1730[slot].baseBend + random_spread(field_800A1730[slot].bendRange);
    func_800008D4();
    func_800008DC();
    wess_play_tagged_event_with_params(field_800A1730[slot].sequence, tag, (int)params);
    func_800008D4();
    func_800008DC();
}
