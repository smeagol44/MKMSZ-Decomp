#include "animation_frames.h"

/* Alternate frames mirror around the last pixel. Shift unsigned so a
 * negative signed anchor retains the original high-half bit pattern. */
void animation_store_frame_anchor(FrameView *f, u16 render)
{
    switch ((render & ACTOR_FLIP_MASK) >> 4) {
    case 0:
        g_current_controller->args[4] = (u32)f->anchor_x << 16;
        g_current_controller->args[5] = (u32)f->anchor_y << 16;
        break;
    case 1:
        g_current_controller->args[4] = (u32)(f->width - f->anchor_x - 1) << 16;
        g_current_controller->args[5] = (u32)f->anchor_y << 16;
        break;
    case 2:
        g_current_controller->args[4] = (u32)f->anchor_x << 16;
        g_current_controller->args[5] = (u32)(f->height - f->anchor_y - 1) << 16;
        break;
    case 3:
        g_current_controller->args[4] = (u32)(f->width - f->anchor_x - 1) << 16;
        g_current_controller->args[5] = (u32)(f->height - f->anchor_y - 1) << 16;
        break;
    }
}
