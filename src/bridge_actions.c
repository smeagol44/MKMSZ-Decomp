#include "action_calls.h"
typedef struct {
    byte pad[0x44];
    int field44;
} BridgeView;
extern BridgeView *field_801AE460;
extern byte field_800A132A;
extern int bridge_802F2214, bridge_802F2138;
extern int func_800672B0(void), func_802F1664(int *, int);
extern void func_80067CD0(int, int), func_8002E1FC(Controller *, short *), reaction_uppercut_launch(void);
void func_802F1270(void)
{
    short value;
    int triggered = 0, frame;
    u32 *stream, word;
    value = 16;
    func_80067CD0(bridge_802F2214, 5);
    stream = (u32 *)g_current_controller->stream;
    field_801AE460->field44 = 0;
    do {
        frame = func_800672B0();
        if (((!triggered) & (frame >= 5)) && frame < 9 &&
            func_802F1664(&bridge_802F2138, 0) == 0x8000) {
            func_8002E1FC(g_player_controller, &value);
            field_800A132A = 1;
            triggered = 1;
            actor_install_reaction((int)reaction_uppercut_launch, g_player_controller);
        }
        controller_wait(2);
        /* The stream stores this limit in little-endian order. */
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
