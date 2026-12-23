#include "resource_calls.h"
#include "moving_record.h"

extern int embedded_image_decode_dispatch(byte *p);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void rope_run_motion(void);

void rope_start_all(void)
{
    int i, j;

    if (D_80291C04 > 0) {
        byte *base = field_80291C10;
        int *p = (int *)(base + *(int *)(base + 0xF88));
        int v = embedded_image_decode_dispatch(base + *p++);
        init_texture_8bpp(v, (short)((((u16 *)p)[0] + 3) & ~3), ((short *)p)[1], 0x10);
    }
    for (i = 0; i < D_80291C04; i++) {
        for (j = 0; j < 8; j++)
            D_80111530[i].parts[j] = field_80111FF0[i].parts[j];
        D_80111530[i].flags = field_80111FF0[i].flags;
        D_80111530[i].w = field_80111FF0[i].w;
        D_80111530[i].active = field_80111FF0[i].active;
        if (field_80111FF0[i].active)
            D_80111530[i].active = 1;
        g_current_controller->args[6] = i;
        g_current_controller->args[7] = (u32)&D_80111530[i];
        controller_clone_alloc((u16)(i + 0x180), rope_run_motion);
    }
}
