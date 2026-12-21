#include "display_task.h"
#include "draw_queue.h"
extern FramebufferSlot field_80111FE0[];
extern int D_802E7DAC;
extern char D_80098340[];
extern char D_80098270[];
extern char D_800A7F60[];

void display_patch_graphics_task(int index)
{
    Gfx *g = field_802C1B38[index].dl;
    g->w0 = 0xBC000406;
    g->w1 = field_80111FE0[D_802E7DAC].address - 0x80000000;
    D_8009A548.ucode_boot_size = D_80098340 - D_80098270;
    D_8009A548.data_ptr = (u32 *)field_802C1B38[index].dl;
    D_8009A548.data_size = field_802C1B38[index].command_bytes;
    D_8009A548.output_buff_size = (u32 *)D_800A7F60;
}
