#include "actors.h"
typedef struct { int x, y; } Pos8;
extern Pos8 field_802C0CA8[];
extern int D_800A1710;
extern int D_8009A904;
extern int D_8009A908;
extern int stage_id;
extern byte *field_80111EA8;
extern int *field_801AF418;
extern void controller_wait(int ticks);

void scene_update_layer_origins(void)
{
    int *offsets = field_801AF418;
    int i;
    int *p;
    int dx, v;

    if (D_800A1710) {
        for (i = 0; i < 8; i++) {
            p = (int *)(field_80111EA8 + offsets[i]);
            field_802C0CA8[i].x = p[0];
            field_802C0CA8[i].y = p[1];
        }
        D_800A1710 = 0;
    }
    if (stage_id == 1) {
        for (;;) {
            for (i = 0; i < 8; i++) {
                p = (int *)(field_80111EA8 + offsets[i]);
                dx = D_8009A908;
                if (dx < -64)
                    v = -64;
                else {
                    v = dx;
                    if (v > 64)
                        v = 64;
                }
                p[0] = field_802C0CA8[i].x + v;
                p[1] = field_802C0CA8[i].y + D_8009A904;
            }
            controller_wait(2);
        }
    } else {
        for (;;) {
            for (i = 0; i < 8; i++) {
                p = (int *)(field_80111EA8 + offsets[i]);
                p[0] = field_802C0CA8[i].x + D_8009A908;
                p[1] = field_802C0CA8[i].y + D_8009A904;
            }
            controller_wait(2);
        }
    }
}
