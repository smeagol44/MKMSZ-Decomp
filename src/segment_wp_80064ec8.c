#include "stage_sound.h"

extern void func_800008D4(void);
extern void func_800008DC(void);
extern int func_80015FD8(int limit);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);

void sfx_play_tagged(int slot, int tag, int pan, void *record)
{
    int unused[8];
    SoundTrigger *params = record;
    params->flags = SFX_LEVEL_PAN_BEND;
    params->level = field_800A1730[slot].primary.bytes.level + func_80015FD8(field_800A1730[slot].levelRange);
    params->pan = pan;
    params->pitchBend = field_800A1730[slot].baseBend + func_80015FD8(field_800A1730[slot].bendRange);
    func_800008D4();
    func_800008DC();
    wess_play_tagged_event_with_params(field_800A1730[slot].sequence, tag, (int)params);
    func_800008D4();
    func_800008DC();
}
