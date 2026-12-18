#include "action_calls.h"
#include "restart.h"

extern byte D_802F220C;
extern int bridge_802F2214;
extern Controller *bridge_802F2228;

typedef struct {
    byte pad[0x44];
    int field44;
} BridgeView;
extern BridgeView *field_801AE460;
extern int func_800343E8(void);
extern void func_80064C18(int slot, int arg, int value);
extern int func_800672B0(void);
extern void func_80067CD0(byte *base, int index);
extern int func_8006A354(void);
extern void func_802F023C(void);
extern void func_802F02F8(void);
extern void func_802F053C(void);
extern void func_802F1538(void);

void func_802F059C(void)
{
    bridge_802F2228->args[2] = 0;
    if (D_802F220C != 0) {
        func_802F1538();
    }
    func_802F023C();
    if ((u16)func_800343E8() == 0x4000) {
        g_current_controller->action = 0x300;
        func_80067CD0((byte *)bridge_802F2214, 0xA);
        field_801AE460->field44 = 0;
        if (func_8006A354() == 0) {
            func_802F053C();
        }
        func_80064C18(0x220, 0, 0x40);
        RESUME_WITH_TARGET(func_802F059C);
    }
    /* Action 0x502 keeps the loop running even when decrement wraps. */
    while (bridge_802F2228->args[0] || g_player_controller->action == 0x502) {
        func_800672B0();
        bridge_802F2228->args[0] -= 1;
        if (D_802F220C != 0) {
            bridge_802F2228->args[0] = 0;
            break;
        }
        controller_wait(2);
    }
    func_802F02F8();
    func_802F1538();
    RESUME_WITH_TARGET(func_802F059C);
}
