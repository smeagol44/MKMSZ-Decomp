#include "action_calls.h"
extern int *scene_trigger;
extern Actor *field_802C1900;
extern int field_8009A8DC;
extern short prison_802F271E;
extern int func_802F1A40(int);

void func_802F1C6C(void)
{
    prison_802F271E = 1;
    field_802C1900->flags &= ~0x20;
    while (func_802F1A40(0x15) || (scene_trigger[0x4EC / 4] + (scene_trigger[0x4F8 / 4] >> 1)) << 8 < player_actor->x) {
        if (field_8009A8DC)
            func_80028564();
        controller_wait(8);
    }
    prison_802F271E = 0;
    field_802C1900->flags &= ~0x20;
    func_80028564();
}
