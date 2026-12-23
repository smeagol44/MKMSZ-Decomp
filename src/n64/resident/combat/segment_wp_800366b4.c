#include "resource_calls.h"
#include "moving_record.h"

extern int embedded_image_decode_dispatch(byte *p);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void rope_run_motion(void);

void rope_start_all(void)
{
    int i, j;

    if (moving_record_count > 0) {
        byte *base = player_package;
        int *p = (int *)(base + *(int *)(base + 0xF88));
        int v = embedded_image_decode_dispatch(base + *p++);
        init_texture_8bpp(v, (short)((((u16 *)p)[0] + 3) & ~3), ((short *)p)[1], 0x10);
    }
    for (i = 0; i < moving_record_count; i++) {
        for (j = 0; j < 8; j++)
            moving_record_starts[i].parts[j] = moving_records[i].parts[j];
        moving_record_starts[i].flags = moving_records[i].flags;
        moving_record_starts[i].w = moving_records[i].w;
        moving_record_starts[i].active = moving_records[i].active;
        if (moving_records[i].active)
            moving_record_starts[i].active = 1;
        g_current_controller->args[6] = i;
        g_current_controller->args[7] = (u32)&moving_record_starts[i];
        controller_clone_alloc((u16)(i + 0x180), rope_run_motion);
    }
}
