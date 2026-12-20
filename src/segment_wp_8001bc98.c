#include "actors.h"
#include "texture_table.h"
#include "upload_queue.h"
extern void controller_wait(int);
void cycle_texture_frames(void)
{
    int delay = g_current_controller->arg0;
    TextureHeader *frame;
    byte *pixels;
    int i;
    int width;
    short slot;
    int size;
    /* The group launcher uses the actor word as a count. This process
     * applies the same remainder mask to both pixel formats. */
    for (;;) {
        frame = (TextureHeader *)g_current_controller->args[6];
        for (i = 0; i < *(int *)&g_current_controller->actor; i++) {
            width = frame->width;
            pixels = (byte *)(frame + 1);
            if (frame->flags) width >>= 1;
            slot = frame->slot;
            queue_image_upload(UPLOAD_TEXTURE, pixels, slot, textures[slot].draw_w, textures[slot].draw_h);
            size = width * frame->height;
            pixels += (size >> 1) * 2;
            if (size & 3) pixels += 2;
            controller_wait((u16)delay);
            frame = (TextureHeader *)pixels;
        }
    }
}
