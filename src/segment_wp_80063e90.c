#include "actors.h"
extern int random_uniform(unsigned int n);
extern Actor *actor_alloc(void);
extern void func_80024650(Actor *, Actor **);
extern void controller_wait(int ticks);
extern int stage_id;
extern Actor *active_actors;
extern byte *field_801AF418;

void scene_animate_layer_actor(void)
{
    Actor *a;
    byte *base;
    int *p1, *p2;
    int v, i, r;

    a = actor_alloc();
    a->render = 0x200;
    a->base = field_801AF418;
    func_80024650(a, &active_actors);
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
