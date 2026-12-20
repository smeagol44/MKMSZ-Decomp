#include "actors.h"
#include "texture_table.h"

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
