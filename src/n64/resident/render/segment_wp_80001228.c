#include "display_task.h"
#include "draw_queue.h"
extern FramebufferSlot field_80111FE0[];
extern int pending_framebuffer;
extern char D_80098340[];
extern char D_80098270[];
extern char D_800A7F60[];

void display_patch_graphics_task(int index)
{
    Gfx *g = display_lists[index].dl;
    g->w0 = 0xBC000406;
    g->w1 = field_80111FE0[pending_framebuffer].address - 0x80000000;
    D_8009A548.ucode_boot_size = D_80098340 - D_80098270;
    D_8009A548.data_ptr = (u32 *)display_lists[index].dl;
    D_8009A548.data_size = display_lists[index].command_bytes;
    D_8009A548.output_buff_size = (u32 *)D_800A7F60;
}
