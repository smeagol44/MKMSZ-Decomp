#include "actors.h"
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
