#include "animation_frames.h"

/* Keep the anchor in place while changing frames. The helper returns x/y
 * through controller argument words, which must survive this operation. */
void animation_bind_bounds_frame(u16 mode, Bounds *bounds, u16 render)
{
    Actor *actor;
    u32 saved4, saved5;
    u32 old_x, old_y;
    Bounds *old;
    u16 old_render;

    actor = g_current_controller->actor;
    saved5 = g_current_controller->args[5];
    old = actor->bounds;
    saved4 = g_current_controller->args[4];
    old_render = actor->render;
    if (((mode == 1) & (old == bounds)) && render == old_render) {
        return;
    }
    animation_store_frame_anchor((FrameView *)old, old_render);
    old_x = g_current_controller->args[4];
    old_y = g_current_controller->args[5];
    actor->dimensions = bounds->size.packed;
    actor->frame_pixels = bounds->pixels;
    animation_store_frame_anchor((FrameView *)bounds, render);
    actor->render = render;
    actor->bounds = bounds;
    actor->x += old_x - g_current_controller->args[4];
    actor->y += old_y - g_current_controller->args[5];
    g_current_controller->args[5] = saved5;
    g_current_controller->args[4] = saved4;
}
