#include "action_calls.h"
/* Temple overlay functions. Struct views below cover only the observed
 * offsets; their names are analysis labels, not original names. */
typedef struct {
    short v[3];
} Vertex;
typedef struct {
    struct {
        short index;
        byte pad2[6];
    } corner[4];
    byte pad20[4];
} Face;
typedef struct {
    int count;
    Face *faces;
} FaceList;
typedef struct {
    byte pad[0x5A00];
    FaceList field5A00;
    byte pad5A08[0x160];
    FaceList field5B68;
    byte pad5B70[0x40];
    FaceList field5BB0;
} FaceSet;
typedef struct {
    byte pad[0x500];
    Vertex *field500;
    byte pad504[0x10];
    Vertex *field514, *field518;
} VertexSet;
extern VertexSet *field_800BF28C;
extern FaceSet *field_80111FF8;
extern int *scene_trigger;

/* Corner k, component j of face i. */
#define BLEND(k, j)                                                                           \
    field_800BF28C->field514[dst[i].corner[k].index].v[j] =                                   \
        ((0x100 - (t & 0xFF)) * field_800BF28C->field518[from[i].corner[k].index].v[j] +      \
         (t & 0xFF) * field_800BF28C->field500[to[i].corner[k].index].v[j]) >> 8
#define BLEND_CORNER(k) BLEND(k, 0); BLEND(k, 1); BLEND(k, 2)

/* Started by temple_802EE1BC (controller_clone_alloc 0x15). Waits until the
 * player is above y 0x3FB87, then blends three face lists' vertices:
 * dst = ((0x100 - t) * from + t * to) >> 8, with t bouncing between 0 and
 * 0x100 in steps of 0x30 until three bounces. Two further volatile words
 * occupy 0x14 and 0x18 of the original frame and are never accessed. */
void temple_802F0AD0(void)
{
    volatile int i;
    volatile int unused14, unused18;
    volatile int count;
    volatile int t = 0;
    volatile int dt = 0x30;
    Face *dst, *from, *to;
    int n;

    while (player_actor->y <= 0x3FB87) {
        if (g_player_controller->action == 0x503) {
            scene_trigger[0x668 / 4] = 1;
            scene_trigger[0x53C / 4] = 1;
        }
        controller_wait(2);
    }
    count = field_80111FF8->field5B68.count;
    dst = field_80111FF8->field5B68.faces;
    from = field_80111FF8->field5BB0.faces;
    to = field_80111FF8->field5A00.faces;
    if (count != field_80111FF8->field5BB0.count || count != field_80111FF8->field5A00.count)
        func_80028564();
    n = 3;
    t = 0;
    for (;;) {
        t += dt;
        if (t < 0 || t > 0x100) {
            dt = -dt;
            n--;
            t += dt;
        }
        for (i = 0; i < count; i++) {
            BLEND_CORNER(0);
            BLEND_CORNER(1);
            BLEND_CORNER(2);
            BLEND_CORNER(3);
        }
        if (n == 0) break;
        if (t == 0x30) controller_wait(2);
        controller_wait(2);
    }
    func_80028564();
}
