#include "action_calls.h"
typedef struct {
    byte pad[0x44];
    int field44;
} Record44;
extern Record44 *field_802ECD70;
extern Actor *field_802C1900;
extern int field_802C1AB8;
extern byte D_800A4DC8[];
extern void D_8004F468(void);
extern int func_800672B0(void), func_8006C954(byte *, int);
extern void func_80067CD0(int, int), func_8002E1FC(Controller *, short *);
void func_8006EA34(void)
{
    short value;
    int triggered = 0, frame;
    u32 *stream, word;
    value = 16;
    func_80067CD0(field_802C1AB8, 12);
    stream = (u32 *)g_current_controller->stream;
    field_802ECD70->field44 = 0;
    do {
        frame = func_800672B0();
        if (((!triggered) & (frame >= 12)) && frame < 17 &&
            func_8006C954(frame == 12 ? D_800A4DC8 : D_800A4DC8 + 0x18, 0) == 0x8000) {
            func_8002E1FC(g_player_controller, &value);
            triggered = 1;
            g_player_controller->args[6] = field_802C1900->x;
            g_player_controller->args[7] = 1;
            g_player_controller->saved_entry = D_8004F468;
            actor_install_reaction((int)D_8004F468, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)((((word & 0xff000000) >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word & 0xff) << 24)) -
                           1));
}
