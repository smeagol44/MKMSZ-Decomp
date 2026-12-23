/* Vertical extents, wall distances and rope start. */
#include "actors.h"
#include "resource_calls.h"
#include "moving_record.h"

int actor_top_pixels(Actor *a);
int actor_bottom_pixels(Actor *a);
extern int embedded_image_decode_dispatch(byte *p);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void rope_run_motion(void);
typedef struct Platform {
    int x;
    int y;
    int pad8;
    int w;
    int h;
    char pad14[0x28];
} Platform;
extern int D_802C0D58;
extern Platform *D_802E729C;
extern signed char scene_block_active[];

void actor_wall_distances(Actor *a, int *left, int *right)
{
    int best_l = 100000;
    int best_r = 100000;
    int i = 0;
    int x = a->x >> 8;
    int y = a->y >> 8;

    {

        for (i = 0; i < D_802C0D58; i++) {
            int d;
            if (!scene_block_active[i]) continue;
            if (D_802E729C[i].y < y) continue;
            if (y < D_802E729C[i].y - D_802E729C[i].h) continue;
            d = D_802E729C[i].x - x;
            if (d > 0) {
                d -= D_802E729C[i].w >> 1;
                if (d < best_r) best_r = d;
            } else {
                d += D_802E729C[i].w >> 1;
                d = d < 0 ? -d : d;
                if (d < best_l) best_l = d;
            }
        }
    }
    *left = best_l;
    *right = best_r;
}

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

void actor_store_vertical_extents(Actor *a)
{
    int lo = 0xFFF00001; int hi = 0x7FFFFFFF;
    g_current_controller->args[4] = hi;
    g_current_controller->args[5] = lo;
    g_current_controller->args[4] = actor_top_pixels(a);
    g_current_controller->args[5] = actor_bottom_pixels(a);
}
