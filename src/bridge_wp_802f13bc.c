#include "action_calls.h"
typedef struct {
    byte pad[0x44];
    int field44;
} BridgeView;
extern BridgeView *field_801AE460;
extern Actor *D_802C19C8;
extern int bridge_802F2214, bridge_802F2138;
extern void func_8004F280(void);
extern int func_800672B0(void), func_802F1664(int *, int), func_80065200(int);
extern void func_80067CD0(int, int), func_8002E1FC(Controller *, short *);
void func_802F13BC(void)
{
    short value;
    int triggered = 0, frame;
    u32 *stream, word;
    value = 16;
    gameplay_sfx_wrapper(0x227, 0, (signed char)func_80065200(D_802C19C8->x));
    func_80067CD0(bridge_802F2214, 6);
    stream = (u32 *)g_current_controller->stream;
    field_801AE460->field44 = 0;
    do {
        frame = func_800672B0();
        if (((!triggered) & (frame >= 5)) && frame < 9 &&
            func_802F1664(&bridge_802F2138, 0) == 0x8000) {
            func_8002E1FC(g_player_controller, &value);
            triggered = 1;
            g_player_controller->args[6] = D_802C19C8->x;
            g_player_controller->saved_entry = func_8004F280;
            actor_install_reaction((int)func_8004F280, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
