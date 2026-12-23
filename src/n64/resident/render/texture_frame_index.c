/* Indexing and cycling animated texture frames. */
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

/* Earth and Prison pass arrays of frame header pointers. The controller's
 * actor word supplies the count, just as it does in the timed uploader. */
void index_texture_frames(TextureHeader **frames)
{
    TextureHeader *frame;
    int i;
    frame = (TextureHeader *)g_current_controller->args[6];
    *frames = frame;
    for (i = 0; i < (int)g_current_controller->actor - 1; i++) {
        int row_bytes = frame->width;
        short *next = (short *)(frame + 1);
        int size;
        if (frame->flags) row_bytes = frame->width >> 1;
        size = row_bytes * frame->height;
        next += size >> 1;
        if (size & 3) next++;
        frame = (TextureHeader *)next;
        frames[1] = frame;
        frames++;
    }
}
