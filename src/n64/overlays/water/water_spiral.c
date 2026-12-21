#include "action_calls.h"
#include "scene_trigger.h"
#include "scene_model.h"

extern Actor *actor_alloc(void);
extern int angle_cosine_q12_alt(int angle), angle_sine_q12(int angle);
extern int angle_from_inverted_y(int x, int y);
extern void animation_start_primary(short index);
extern u32 arena_bump_alloc(u32 payload_bytes);
extern void *fill_bytes_signed_count(void *, int, int);
extern int random_spread(int limit);
extern void palette_free(short id);
extern int palette_new(byte *source, short count, short mode);
extern byte *pickup_resources;
extern int sqrt_unsigned_via_float(unsigned int x);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern short field_802F2C70[];
extern Trigger *field_802F2E78;
extern Transform view_matrix;

/* The same 72-byte storage as a scene object supplies a RawFace model
 * here. On big-endian o32 a halfword 4 at +38 selects model layer 4. */
typedef union {
    SceneModel model;
    SceneObject storage;
} WaterSpiralModel;
typedef char check_water_spiral[sizeof(WaterSpiralModel) == 0x48 ? 1 : -1];

enum { PARTICLES = 40, DORMANT = 3000, SIZE = 9 };

/* Keep the first sample in s1 across the second call at both sites. */
#define RESET(pos) { \
    register int x __asm__("$17") = random_spread(512); \
    int z = random_spread(512); \
    (pos)->x = x; (pos)->y = DORMANT; (pos)->z = z; \
}

void water_draw_spiral(void)
{
    volatile int limit;
    WaterSpiralModel object;
    u32 tick = 0;
    RawFace *faces, *f;
    ModelColors *colors;
    SceneExtra *color;
    RawCorner *points, *velocities, *point, *velocity;
    short *angles, *radii, *radius;
    int i, j, palette, texture, top;
    Actor *actor;

    /* All six arrays reserve 41 entries. Only the first 40 are updated. */
    faces = (RawFace *)arena_bump_alloc((PARTICLES + 1) * sizeof(*faces));
    colors = (ModelColors *)arena_bump_alloc((PARTICLES + 1) * sizeof(*colors));
    points = (RawCorner *)arena_bump_alloc((PARTICLES + 1) * sizeof(*points));
    velocities = (RawCorner *)arena_bump_alloc((PARTICLES + 1) * sizeof(*velocities));
    angles = (short *)arena_bump_alloc((PARTICLES + 1) * sizeof(*angles));
    radii = (short *)arena_bump_alloc((PARTICLES + 1) * sizeof(*radii));
    do {
        controller_wait(30);
    } while (!field_802F2E78);
    palette = palette_new(pickup_resources + 0x4208, 256, 0);
    texture = texture_acquire(32, 32);
    if (texture < 0)
        controller_exit_current();
    transform_install_rotation(&view_matrix);
    transform_install_translation(&view_matrix);
    fill_bytes_signed_count(&object, 0, sizeof(object));
    object.model.count = PARTICLES;
    object.model.colors = colors;
    object.model.faces = faces;
    transform_rotation_yxz(field_802F2C70, &object.model.transform);
    object.model.transform.x = field_802F2E78->x;
    object.model.transform.y = field_802F2E78->y;
    object.model.transform.z = 0;
    for (i = 0; i < PARTICLES; i++) {
        u16 size;
        color = (SceneExtra *)&colors[i];
        (*color)[0][3] = 62;
        (*color)[0][0] = (*color)[0][1] = (*color)[0][2] =
        (*color)[1][0] = (*color)[1][1] = (*color)[1][2] =
        (*color)[2][0] = (*color)[2][1] = (*color)[2][2] =
        (*color)[3][0] = (*color)[3][1] = (*color)[3][2] = 128;
        /* End the color stores before materializing the low UV byte
         * inside the loop. Keep the other two packed UVs live throughout. */
        __asm__ __volatile__("" : : : "memory");
        faces[i].corners[2].value = 0;
        __asm__ __volatile__("" : "=r"(size) : "0"(SIZE) : "memory");
        faces[i].corners[3].value = size;
        {
            int v = SIZE << 8, uv = v | SIZE;
            faces[i].uv2 = uv;
            faces[i].uv3 = v;
        }
        faces[i].corners[0].value = texture;
        faces[i].corners[1].value = palette - 128;
    }
    /* This allocation occurs during the startup gate. The later null
     * branch does not protect these stores. See docs/campaigns/omega/11/omega11-water.md. */
    actor = actor_alloc();
    actor->bounds = &actor->local;
    g_current_controller->actor = actor;
    actor->palette = palette - 128;
    actor->render = 0x40;
    actor->flags = 0x1022;
    actor->texture_copy = texture;
    actor->base = pickup_resources;
    object.storage.flags = 4;
    animation_start_primary(1);
    actor_list_insert(actor, &active_actors);
    controller_wait(2);
    /* Keep the descriptor in the suspended controller's frame while
     * the actor list draws it. The particle arrays live in the arena. */
    actor->base = (byte *)&object.model;
    actor->render = 0x80;
    if (actor) {
        for (j = 0; j < PARTICLES; j++) {
            point = &points[j];
            velocity = &velocities[j];
            RESET(point);
            velocity->x = velocity->y = velocity->z = 0;
        }
        for (;;) {
            object.model.transform.x = field_802F2E78->x;
            object.model.transform.y = field_802F2E78->y;
            top = -field_802F2E78->height + 40;
            /* Start at most one particle on every fourth update.
             * Keep the scan cursor in v1 while the chosen point uses s1. */
            if (((tick++ & 3) ^ 3) == 0) {
                for (i = 0, point = points; i < PARTICLES; i++) {
                    register RawCorner *candidate __asm__("$3") = point;
                    if (candidate->y == DORMANT) {
                        point->y = 0;
                        angles[i] = angle_from_inverted_y(point->x, point->z);
                        radii[i] = sqrt_unsigned_via_float(
                            point->x * point->x + (u32)(point->z * point->z));
                        break;
                    }
                    point = candidate + 1;
                }
            }
            for (i = 0; i < PARTICLES; i++) {
                radius = &radii[i];
                if (points[i].y != DORMANT) {
                    if (points[i].y < top) {
                        points[i].y = DORMANT;
                        velocities[i].y = 0;
                        RESET(&points[i]);
                    } else {
                        points[i].x = (angle_cosine_q12_alt(angles[i]) * *radius) >> 12;
                        points[i].z = (angle_sine_q12(angles[i]) * *radius) >> 12;
                        angles[i] += 112;
                        /* The active trigger's height is positive. Retain
                         * both rounded stages and the intermediate spills. */
                        limit = (-points[i].y * 256) / field_802F2E78->height;
                        limit = ((field_802F2E78->width >> 1) * limit) >> 8;
                        if (limit >= *radius)
                            *radius = limit;
                        else if ((*radius -= 8) < 0)
                            *radius = 0;
                        points[i].y += velocities[i].y;
                        if ((tick & 15) == 15)
                            velocities[i].y -= 2;
                    }
                }
            }
            for (j = 0; j < PARTICLES; j++) {
                point = &points[j];
                f = &faces[j];
                f->corners[0].x = point->x;
                f->corners[1].x = point->x + SIZE;
                f->corners[2].x = point->x + SIZE;
                f->corners[3].x = point->x;
                f->corners[0].y = point->y;
                f->corners[1].y = point->y;
                f->corners[2].y = point->y + SIZE;
                f->corners[3].y = point->y + SIZE;
                f->corners[0].z = point->z;
                f->corners[1].z = point->z;
                f->corners[2].z = point->z;
                f->corners[3].z = point->z;
            }
            controller_wait(2);
        }
    }
    texture_release(texture);
    palette_free(palette);
    actor_list_remove(actor, &active_actors);
    controller_exit_current();
}
