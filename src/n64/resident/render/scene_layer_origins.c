/* Layer actors and layer origins. */
#include "actors.h"

extern int random_uniform(unsigned int n);
extern Actor *actor_alloc(void);
extern void actor_list_insert(Actor *, Actor **);
extern void controller_wait(int ticks);
extern int stage_id;
extern Actor *active_actors;
extern byte *field_801AF418;
typedef struct { int x, y; } Pos8;
extern Pos8 field_802C0CA8[];
extern int D_800A1710;
extern int D_8009A904;
extern int D_8009A908;
extern byte *field_80111EA8;

void scene_animate_layer_actor(void)
{
    Actor *a;
    byte *base;
    int *p1, *p2;
    int v, i, r;

    a = actor_alloc();
    a->render = 0x200;
    a->base = field_801AF418;
    actor_list_insert(a, &active_actors);
    p2 = (int *)a->base;
    a->channels[2][0] = 0;
    a->channels[1][0] = 0;
    a->channels[0][0] = 0;
    p1 = (int *)((byte *)p2 + p2[3]);
    p2 = (int *)((byte *)p2 + p2[0]);
    *p1 += 0x154;
    v = *p1;
    for (;;) {
        if (stage_id == 0) {
            for (i = 0; i < 0x280; i++) {
                (*p2)++;
                (*p1)--;
                controller_wait(8);
            }
            *p1 = v;
        } else {
            if (stage_id == 5 || stage_id == 7) {
                r = random_uniform(12) - 0x30;
                a->channels[1][0] = r;
                a->channels[0][0] = r;
                a->channels[2][0] = -0x30;
            }
            controller_wait(2);
        }
    }
}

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
