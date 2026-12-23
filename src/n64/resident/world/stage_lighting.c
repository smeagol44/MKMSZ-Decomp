#include "actors.h"

typedef struct {
    int x, y, field8;
    int r, g, b;
} StageLight;

extern int field_802E7238;
extern StageLight *field_802E7DA4;

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SPREAD(c) a->channels[c][0] = a->channels[c][1] = a->channels[c][2] = a->channels[c][3]
#define BLEND(c) ((weight * l->c >> 8) + (distance * r->c >> 8))

void actor_apply_stage_lighting(Actor *a)
{
    int left = -1, right = -1;
    int row = -0x40000000;
    int dl = 0x40000000, dr;
    int i, distance, weight;
    int red, green, blue;
    StageLight *l, *r;
    u32 base;

    for (i = 0; i < field_802E7238; i++) {
        distance = ABS((a->y >> 8) - field_802E7DA4[i].y);
        if (distance < dl) {
            dl = distance;
            row = field_802E7DA4[i].y;
        }
    }
    dl = dr = 0x40000000;
    for (i = 0; i < field_802E7238; i++) {
        if (field_802E7DA4[i].y == row) {
            distance = ABS(field_802E7DA4[i].x - (a->x >> 8));
            if (((a->x >> 8) >= field_802E7DA4[i].x) & (distance < dl)) {
                dl = distance;
                left = i;
            }
            if (((a->x >> 8) < field_802E7DA4[i].x) & (distance < dr)) {
                dr = distance;
                right = i;
            }
        }
    }
    if ((right == -1) & (left == -1)) {
        SPREAD(0) = SPREAD(1) = SPREAD(2) = -128;
        return;
    }
    if (right == -1)
        right = left;
    if (left == -1)
        left = right;
    /* Reuse the left distance for the actor offset, and the span for
     * the right weight. The boundary case keeps both references equal. */
    base = (u32)field_802E7DA4;
    r = (StageLight *)(right * sizeof(StageLight) + base);
    l = (StageLight *)(left * sizeof(StageLight) + base);
    distance = r->x - l->x;
    dl = (a->x >> 8) - l->x;
    if (!distance)
        distance = 1;
    distance = (int)((u32)dl << 8) / distance;
    weight = 256 - distance;
    red = BLEND(r);
    green = BLEND(g);
    blue = BLEND(b);
    SPREAD(0) = red;
    SPREAD(1) = green;
    SPREAD(2) = blue;
}
