#include "action_calls.h"
typedef struct {
    byte pad[0x44];
    int field44;
} Record44;
extern Record44 *field_802ECD70;
extern Actor *field_802C1900;
extern int field_802C1AB8;
extern int func_800672B0(void), func_80067754(void);
extern signed char func_80065200(int);
extern void func_80067CD0(int, int);
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))
void func_8006E15C(short state)
{
    int frame = 0, flag = 0, count = 0;
    u32 *stream, word;
    g_current_controller->action = 0x700;
    func_80067CD0(field_802C1AB8, 8);
    stream = (u32 *)g_current_controller->stream;
    field_802ECD70->field44 = 0;
    gameplay_sfx_wrapper(0x209, 0, func_80065200(field_802C1900->x));
    do {
        if (!flag) {
            if (frame < 3)
                frame = func_800672B0();
            else
                count++;
        } else
            frame = func_80067754();
        if (count > 60 || !g_player_controller->field6B2) flag = 1;
        if (flag && g_player_controller->field6B2) {
            flag = 0;
            count = 0;
        }
        controller_wait(2);

    } while ((!flag && frame < (int)(word = stream[1], SWAP32(word)) - 1) || (flag && frame >= 2));
}
