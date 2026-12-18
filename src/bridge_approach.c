#include "action_calls.h"

typedef struct {
    byte pad[0x44];
    int field44;
} BridgeView;

extern int bridge_802F2214;
extern Controller *bridge_802F2228;
extern int field_800BF358;
extern BridgeView *field_801AE460;
extern int field_802C1928;
extern Actor *field_802C19C8;
extern int func_800343E8(void);
extern void func_80064C18(int slot, int arg, int value);
extern signed char func_80065200(int x);
extern int func_800672B0(void);
extern void func_80067C34(void);
extern void func_80067CD0(byte *base, int index);

#define DELTA(a, b) ((int)((u32)(a) - (b)))
#define DIST(a, b) (DELTA(a, b) >= 0 ? DELTA(a, b) : DELTA(b, a))
#define GAP DIST(player_actor->x, field_802C19C8->x)
#define NEXT_X ((int)((u32)field_802C19C8->x + step))

void func_802F02F8(void)
{
    int distance, step, frame;
    step = bridge_802F2228->arg0;
    distance = GAP;
    if (distance > 0x1839C || bridge_802F2228->args[2]) {
        bridge_802F2228->args[2] = 0;
        func_80067CD0((byte *)bridge_802F2214, 3);
        field_801AE460->field44 = 0;
        func_80067C34();
        func_80067CD0((byte *)bridge_802F2214, 1);
        field_801AE460->field44 = 0;
        g_current_controller->action = 0x305;
        /* Keep the saved distance for the action test, then check the live positions. */
        while ((distance > 0x9D24 || g_player_controller->action != 0x210) &&
               GAP > 0x9D24 && (u16)func_800343E8() == 0x8000) {
            frame = func_800672B0();
            if (frame == 8 || frame == 23)
                func_80064C18(0x221, 0, func_80065200(field_802C19C8->x));
            if (step < 0 && NEXT_X < field_800BF358) {
                field_802C19C8->x = field_800BF358;
                break;
            }
            if (step > 0 && NEXT_X > field_802C1928) {
                field_802C19C8->x = field_802C1928;
                break;
            }
            field_802C19C8->x = NEXT_X;
            controller_wait(2);
            distance = GAP;
        }
    }
}
