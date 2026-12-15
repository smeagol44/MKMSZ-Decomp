#include "action_calls.h"
typedef struct {
    byte pad[0x44];
    int field44;
} Record44;
extern Record44 *field_8010BCA0;
extern int field_802E829C;
extern int func_800672B0(void), func_80067754(void);
extern void func_80067CD0(int, int);
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void func_80068BB4(void)
{
    int done, count, frame;
    u32 *stream;
    frame = 0;
    g_current_controller->action = 0x700;
    func_80067CD0(field_802E829C, 5);
    done = 0;
    count = 0;
    stream = (u32 *)g_current_controller->stream;
    field_8010BCA0->field44 = 0;
    do {
        if (!done) {
            if (frame < 5)
                frame = func_800672B0();
            else
                count++;
        } else
            frame = func_80067754();
        if (count >= 31 || !g_player_controller->field6B2)
            done = 1;
        if (done && g_player_controller->field6B2) {
            done = 0;
            count = 0;
        }
        controller_wait(2);
    } while ((!done && frame < (int)SWAP32(stream[1]) - 1) || (done && frame >= 2));
}
