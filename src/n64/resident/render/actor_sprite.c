#include "sprite.h"
#include "matrix_ops.h"

extern Transform view_matrix;
extern int view_translation_x, view_translation_y, view_translation_z;
extern int view_relative_position[3];
extern void transform_copy_current(Transform *);
extern void transform_rotate_words(byte *, int *, int *), transform_install_translation(void *);
extern int actor_bottom_fixed(Actor *);

/* The first three halfwords of each point are written. The fourth is untouched. */
#define POS(i, x, y) { \
    sprite.pos[i][0] = (x) * 2; \
    sprite.pos[i][1] = (y) * 2; \
    sprite.pos[i][2] = 0; \
}
#define SETUP(a) { \
    sprite.texture = (short)actor->texture_copy; \
    sprite.palette = (short)actor->palette; \
    sprite.flags = actor->render; \
    sprite.actor_flags = 0; \
    sprite.crop_width = 0; \
    sprite.combine = 0; \
    sprite.alpha = a; \
    sprite.mode = 0x404240; \
}

/* The regular path submits a flattened black quad. The stage-9 branch
 * below subtracts the bottom extent and reverses the vertical ordering. */
void actor_draw_flat_black_quad(Actor *actor, int unused)
{
    Transform transform;
    Sprite sprite;
    Bounds *bounds;
    int offset;
    int i;

    if ((actor->flags & 0x2010) == 0x10) {
        transform_copy_current(&transform);
        view_relative_position[0] = (actor->previous_x >> 8) + (u32)view_translation_x;
        view_relative_position[1] = (actor->sprite_y >> 8) + (u32)view_translation_y;
        view_relative_position[2] = (actor->previous_z >> 8) + (u32)view_translation_z;
        transform_rotate_words((byte *)&view_matrix, view_relative_position, &transform.x);
        transform_install_translation(&transform);
        bounds = actor->bounds;
        offset = (int)-(u32)actor->body_height >> 3;
        POS(0, -(u16)bounds->dx, offset - (bounds->dy >> 3))
        POS(1, -(u16)bounds->dx + actor->width, offset - (bounds->dy >> 3))
        POS(2, -(u16)bounds->dx + actor->width, ((short)offset + (actor->height >> 4) - bounds->dy) >> 3)
        POS(3, -(u16)bounds->dx, ((short)offset + (actor->height >> 4) - bounds->dy) >> 3)
        SETUP(0xC0)
        for (i = 0; i < 4; ++i) {
            sprite.color[i][0] = 0;
            sprite.color[i][1] = 0;
            sprite.color[i][2] = 0;
        }
        sprite.key = actor->draw_priority + (u16)actor->layer * 32;
        draw_project_sprite_bands(&sprite);
    }
}

void actor_draw_inverted_quad(Actor *actor, int unused)
{
    Transform transform;
    Sprite sprite;
    Bounds *bounds;
    int offset;
    int i;

    if (actor->flags & 0x10) {
        transform_copy_current(&transform);
        view_relative_position[0] = (actor->previous_x >> 8) + (u32)view_translation_x;
        view_relative_position[1] = (actor->sprite_y >> 8)
            - ((actor_bottom_fixed(actor) >> 8) - (actor->y >> 8)) + (u32)view_translation_y;
        view_relative_position[2] = (actor->previous_z >> 8) + (u32)view_translation_z;
        transform_rotate_words((byte *)&view_matrix, view_relative_position, &transform.x);
        transform_install_translation(&transform);
        bounds = actor->bounds;
        offset = actor->height;
        POS(3, -(u16)bounds->dx, offset - (u16)bounds->dy)
        POS(2, -(u16)bounds->dx + actor->width, offset - (u16)bounds->dy)
        POS(1, -(u16)bounds->dx + actor->width, offset + actor->height - (u16)bounds->dy)
        POS(0, -(u16)bounds->dx, offset + actor->height - (u16)bounds->dy)
        SETUP(0x40)
        for (i = 0; i < 4; ++i) {
            sprite.color[i][0] = actor->channels[0][i];
            sprite.color[i][1] = actor->channels[1][i];
            sprite.color[i][2] = actor->channels[2][i];
        }
        sprite.key = actor->draw_priority + (u16)actor->layer * 32;
        draw_project_sprite_bands(&sprite);
    }
}
