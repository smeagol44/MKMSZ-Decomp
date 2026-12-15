#include "action_calls.h"
extern int func_800672B0(void);
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void func_80067C34(void)
{
    int frame;
    u32 *stream = (u32 *)g_current_controller->stream;
    do {
        frame = func_800672B0();
        controller_wait(2);
    } while (frame < (int)SWAP32(stream[1]) - 1);
}
