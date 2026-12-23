#include "action_calls.h"
#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void scene_select_pose_stream(byte *base, int index)
{
    u32 v = *(u32 *)(base + (index << 2));
    int off = SWAP32(v);
    g_current_controller->stream = base + off;
}
