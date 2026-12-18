#include "action_calls.h"
#include "restart.h"

extern void bridge_802F0174(int amount);
extern int bridge_802F2214;
extern Controller *bridge_802F2228;
extern int field_800BF358;
typedef struct {
    byte pad[0x44];
    int field44;
} BridgeView;
extern BridgeView *field_801AE460;
extern int field_802C1928;
extern Actor *field_802C19C8;
extern int func_800343E8(void);
extern void func_80064C18(int slot, int arg, int value);
extern signed char func_80065200(int x);
extern int func_800672B0(void);
extern void func_80067CD0(byte *base, int index);
extern void func_802F053C(void);
extern void func_802F059C(void);

void func_802F18E0(void)
{
    int frame, sound, step, can_move, x;
    Actor *actor;
    u32 word, *stream;

    step = 0x83A;
    bridge_802F2228->action = 0x503;
    if ((u16)func_800343E8() == 0x4000)
        func_802F053C();
    bridge_802F0174(5);
    if (bridge_802F2228->arg0 > 0)
        step = -0x83A;

    sound = func_80016008(500) == 0x8000 ? 3 : 4;
    func_80064C18(sound, 0, func_80065200(field_802C19C8->x));
    func_80064C18(0x220, 0, func_80065200(field_802C19C8->x));
    func_80067CD0((byte *)bridge_802F2214, 7);
    field_801AE460->field44 = 0;
    stream = (u32 *)g_current_controller->stream;
    do {
        frame = func_800672B0();
        /* Test the current X, not the next one. One step can cross a limit. */
        if (step < 0) {
            actor = field_802C19C8;
            x = actor->x;
            can_move = x > field_800BF358;
        } else {
            actor = field_802C19C8;
            x = actor->x;
            can_move = x < field_802C1928;
        }
        if (can_move)
            actor->x = (u32)x + step;
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
    RESUME_WITH_TARGET(func_802F059C);
}
