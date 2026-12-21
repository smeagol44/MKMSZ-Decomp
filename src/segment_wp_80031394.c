#include "actors.h"
extern void actor_flip_facing(byte *actor);

void actor_align_animation_helper(Actor *src, Actor *dst)
{
    Bounds *b;
    dst->x = src->x;
    dst->y = src->y;
    if (dst->flags & 2) {
        if ((src->render & 0x10) != (dst->render & 0x10)) actor_flip_facing((byte *)dst);
    } else {
        if ((src->render & 0x10) != (dst->render & 0x10)) dst->render ^= 0x10;
        b = dst->bounds;
        if (dst->render & 0x10) {
            u16 flip = b->flip;
            *(u16 *)&dst->x -= b->size.pair.width + flip;
        } else {
            *(u16 *)&dst->x -= b->flip;
        }
        if (dst->render & 0x20)
            *(u16 *)&dst->y -= b->fieldA;
        else
            *(u16 *)&dst->y += b->fieldA;
    }
}
