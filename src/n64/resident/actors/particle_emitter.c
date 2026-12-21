#include "triples.h"
#include "target_access.h"
#include "scene_model.h"
#include "upload_queue.h"

extern Actor *actor_alloc(void);
extern u32 arena_bump_alloc(u32);
extern void controller_wait(int);
extern void controller_exit_current(void);
extern int random_spread(int);
extern int random_uniform(unsigned);
extern void *fill_bytes_signed_count(void *, int, int);
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern Transform view_matrix;
extern void draw_brighten_quad_rgb(byte (*)[4]);
extern u32 particle_arena_payload;
extern int stage_id, D_8009FBEC, field_800EEB74;
extern short field_8009FC5C[];
extern int field_8009FC64[];

/* Same 72-byte model storage and big-endian layer as Water's spiral. */
typedef union {
    SceneModel model;
    SceneObject storage;
} ParticleModel;
typedef char check_particle_model[sizeof(ParticleModel) == 0x48 ? 1 : -1];

#define FACE(slot) (((RawFace *)e->vertices)[slot])
#define COLORS(slot) (((SceneExtra *)e->colors)[slot])
#define SET_UVS(slot) { \
    FACE(slot).corners[2].value = 0; \
    FACE(slot).corners[3].value = w; \
    FACE(slot).uv2 = w | (u32)h << 8; \
    FACE(slot).uv3 = (u32)h << 8; \
}
#define TRANSLATE() { \
    object.model.transform.x = e->x; \
    object.model.transform.y = e->y; \
    object.model.transform.z = e->z; \
}
#define PART (phase & 255)
#define LERP(a, b) (((one - PART) * (a) + PART * (b)) >> 8)
#define RGB(slot, k, c) \
    COLORS(slot)[0][c] = COLORS(slot)[1][c] = COLORS(slot)[2][c] = \
    COLORS(slot)[3][c] = LERP(e->rgb[k][c], e->rgb[k + 1][c])
#define INTERPOLATE(slot, k) { \
    phase &= 255; \
    RGB(slot, k, 0); RGB(slot, k, 1); RGB(slot, k, 2); \
    FACE(slot).corners[1].x = FACE(slot).corners[2].x = \
        FACE(slot).corners[0].x + LERP(e->extent[k], e->extent[k + 1]); \
    FACE(slot).corners[2].y = FACE(slot).corners[3].y = \
        FACE(slot).corners[0].y + LERP(e->extent[k], e->extent[k + 1]); \
}
#define WIDTH(t) ((byte)textures[t].draw_w)
#define HEIGHT(t) ((byte)textures[t].draw_h)

void run_particle_emitter(void)
{
    /* Keep the two unexplained zero stores at sp+1C and +20. The
     * reservation and volatile phase reproduce the compiler's frame. */
    volatile int scratch[2];
    volatile int phase;
    volatile int z1 = 0, z2 = 0;
    ParticleModel object;
    int palette;
    Actor *actor;
    ParticleNode *free, *live, *node, *prev, *pool;
    int *ids, last;
    ParticleEmitter *e;
    int delay;
    /* Keep the first capacity load in v0 for the three size products. */
    register u32 cap __asm__("$2");
    int i, j;
    int one;
    int w, h;
    Controller *owner;
    int stage;

    controller_wait(4);
    e = (ParticleEmitter *)g_current_controller->arg0;
    cap = e->capacity;
    pool = (ParticleNode *)arena_bump_alloc(cap * sizeof(*pool) +
                                          cap * sizeof(RawFace) + cap * sizeof(SceneExtra));
    e->pool = pool;
    /* Reload the free head from the shared record. */
    free = ((volatile ParticleEmitter *)e)->pool;
    live = 0;
    particle_arena_payload = (u32)pool;
    e->vertices = (byte *)pool + e->capacity * sizeof(*pool);
    e->colors = (byte *)pool + (e->capacity * sizeof(*pool) + e->capacity * sizeof(RawFace));
    for (i = 0; i < e->capacity - 1; i++)
        e->pool[i].next = &e->pool[i + 1];
    e->pool[i].next = 0;

    delay = e->delay;
    palette = e->palette - 128;
    if (!e->frames)
        e->frames = field_8009FC64;
    last = e->frames[0] - 1;
    ids = &e->frames[1];
    w = WIDTH(ids[0]);
    h = HEIGHT(ids[0]);
    transform_install_rotation(&view_matrix);
    transform_install_translation(&view_matrix);
    fill_bytes_signed_count(&object, 0, sizeof(object));
    object.model.faces = (RawFace *)e->vertices;
    object.model.count = 0;
    object.model.colors = (ModelColors *)e->colors;
    transform_rotation_yxz(field_8009FC5C, &object.model.transform);
    TRANSLATE();
    w--; h--;
    for (i = 0; i < e->capacity; i++) {
        if (e->color_tag_selector == 0x5A5A5A5A)
            COLORS(i)[0][3] = 60;
        else
            COLORS(i)[0][3] = 62;
        COLORS(i)[0][0] = COLORS(i)[0][1] = COLORS(i)[0][2] =
        COLORS(i)[1][0] = COLORS(i)[1][1] = COLORS(i)[1][2] =
        COLORS(i)[2][0] = COLORS(i)[2][1] = COLORS(i)[2][2] =
        COLORS(i)[3][0] = COLORS(i)[3][1] = COLORS(i)[3][2] = 255;
        SET_UVS(i);
        FACE(i).corners[0].value = ids[0];
        FACE(i).corners[1].value = palette;
    }

    /* These three stores precede the null test. Even on exhaustion,
     * first attempt to store 0x108 at address 0x7C. */
    actor = actor_alloc();
    owner = g_current_controller;
    stage = stage_id;
    TARGET_AT(Bounds *, actor, 0x7C) = (Bounds *)((u32)actor + 0x108);
    owner->actor = actor;
    TARGET_AT(byte *, actor, 0x98) = (byte *)&object;
    TARGET_AT(u16, actor, 0x8C) = 128;
    object.storage.flags = 4;
    if (stage == 0)
        object.storage.flags = 1;
    else
        object.storage.flags = 4;

    if (actor) {
        actor_list_insert(actor, &active_actors);
        if (e->countdown-- > 0) {
            one = 256;
            do {
                if (field_800EEB74 > 0)
                    field_800EEB74 = 0;
                TRANSLATE();
                for (i = 0; i <= last; ++i) {
                    textures[ids[i]].flags &= ~96;
                    textures[ids[i]].flags |= (u32)D_8009FBEC << 5;
                }

                if (delay-- < 0) {
                    delay = e->attempts;
                    while (--delay != -1) {
                        if ((u32)random_uniform(10) > e->threshold)
                            continue;
                        node = free;
                        if (!node) break;
                        free = node->next;
                        node->next = live;
                        live = node;
                        node->ticks = 0;
                        node->base[0] = random_spread(e->spread);
                        node->base[1] = random_uniform(e->spread >> 1);
                        node->base[2] = random_spread(e->spread);
                        node->position[0] = node->base[0];
                        node->position[1] = node->base[1];
                        node->position[2] = node->base[2];
                        node->velocity[0] = e->limits[0];
                        node->velocity[1] = e->limits[1];
                        node->velocity[2] = e->limits[2];
                        node->frame = 0;
                        e->initialize(node, e);
                    }
                    delay = e->delay;
                }

                node = live;
                prev = node;
                if (node) do {
                    if (e->expired(node, e)) {
                        if (node == live) {
                            prev = node;
                            live = node = node->next;
                            prev->next = free;
                            free = prev;
                            if (!node) break;
                            /* The successor becomes head. Skip its test and
                             * step this pass, but include it in the model. */
                            prev = node;
                            goto advance;
                        } else {
                            prev->next = node->next;
                            node->next = free;
                            free = node;
                            node = prev;
                        }
                    } else {
                        e->step(node, e);
                    }
                    prev = node;
advance:
                    node = node->next;
                } while ((node != 0) & (live != 0));

                for (node = live, j = 0; node; node = node->next, j++) {
                    if ((short)node->frame > last) node->frame = 0;
                    FACE(j).corners[0].value = ids[(short)node->frame];
                    w = WIDTH(ids[(short)node->frame]);
                    h = HEIGHT(ids[(short)node->frame]);
                    w--; h--;
                    SET_UVS(j);
                    FACE(j).corners[0].value = ids[(short)node->frame];
                    FACE(j).corners[1].value = palette;
                    FACE(j).corners[0].x = (short)node->position[0] >> 3;
                    FACE(j).corners[3].x = (short)node->position[0] >> 3;
                    FACE(j).corners[0].y = (short)node->position[1] >> 3;
                    FACE(j).corners[1].y = (short)node->position[1] >> 3;
                    FACE(j).corners[0].z = (short)node->position[2] >> 3;
                    FACE(j).corners[1].z = (short)node->position[2] >> 3;
                    FACE(j).corners[2].z = (short)node->position[2] >> 3;
                    FACE(j).corners[3].z = (short)node->position[2] >> 3;
                    /* Bits 8 to 11 choose a pair of adjacent keys.
                     * Equality at the expiry test still gets a final step. */
                    phase = (int)((u32)((short)node->ticks * (e->key_count - 1)) << 8)
                          / e->lifetime;
                    if ((phase & 0xf00) < 256)
                        INTERPOLATE(j, 0)
                    else if ((phase & 0xf00) < 512)
                        INTERPOLATE(j, 1)
                    else
                        INTERPOLATE(j, 2)
                    draw_brighten_quad_rgb(COLORS(j));
                }
                object.model.count = j;
                controller_wait(2);
            } while (e->countdown-- > 0);
        }
    }
    /* Removal searches for identity and is safe on a null miss. */
    actor_list_remove(actor, &active_actors);
    controller_exit_current();
}
