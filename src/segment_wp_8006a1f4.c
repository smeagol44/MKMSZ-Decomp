#include "action_calls.h"
typedef struct {
    byte pad[0x44];
    int field44;
} ThrowView;
extern ThrowView *field_8010BCA0;
extern Actor *field_802C1900;
extern Controller *field_800C11CC;
extern int field_802E829C;
extern int D_800A4C38;
extern void func_8004EF08(void);
extern int func_800672B0(void), func_80066EB0(int *);
extern void func_80067CD0(int, int), func_8002E1FC(Controller *, short *);
void func_8006A1F4(void)
{
    short value;
    int triggered = 0, frame, x;
    u32 *stream, word;
    value = 0x19;
    func_80067CD0(field_802E829C, 0xA);
    stream = (u32 *)g_current_controller->stream;
    field_8010BCA0->field44 = 0;
    do {
        frame = func_800672B0();
        if (((!triggered) & (frame >= 13)) && frame < 17 &&
            func_80066EB0(&D_800A4C38) == 0x8000) {
            func_8002E1FC(g_player_controller, &value);
            x = field_802C1900->x;
            g_player_controller->saved_entry = func_8004EF08;
            g_player_controller->args[6] = x;
            actor_install_reaction((int)func_8004EF08, g_player_controller);
            field_800C11CC->args[0] = 5;
            triggered = 1;
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
}
