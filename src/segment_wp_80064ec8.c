#include "stage_sound.h"

extern void func_800008D4(void);
extern void func_800008DC(void);
extern int func_80015FD8(int limit);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);

typedef struct {
    u16 sequence;
    byte field2;
    byte field3;
    u16 field4, field6, field8;
} SoundRow;

extern SoundRow field_800A1730[];

void func_80064EC8(int slot, int arg, int value, SoundParams *params)
{
    int unused[8];
    params->kind = 11;
    params->field4 = field_800A1730[slot].field3 + func_80015FD8(field_800A1730[slot].field4);
    params->field5 = value;
    params->field8 = field_800A1730[slot].field6 + func_80015FD8(field_800A1730[slot].field8);
    func_800008D4();
    func_800008DC();
    wess_play_tagged_event_with_params(field_800A1730[slot].sequence, arg, (int)params);
    func_800008D4();
    func_800008DC();
}
