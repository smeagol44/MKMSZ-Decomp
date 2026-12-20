#include "scene_geometry.h"
extern int D_80290998, D_80291C04, D_802C0D58;
extern u32 arena_bump_alloc(u32 size);
extern int field_8009A630;
extern byte *field_800C2568;
extern int *field_802C0FA8;
extern byte *field_802E6E40;
extern int display_wait_for_swap_idle(int), func_80003138(unsigned char *message);
extern int func_8001CA60(void);
extern void draw_clear_palette_first_color(int slot);
extern int *scene_trigger;
extern int scene_trigger_count;
extern void draw_brighten_quad_rgb(byte (*)[4]);
extern byte field_800A9FA8;
extern void *field_80111FF0;
extern int field_801AE6F0;
extern int field_802E7238;
extern byte *field_802E729C;
extern void *field_802E7DA4;

typedef struct {
    int count;
    union { int index; RawFace *data; } faces;
    SceneExtra *extra;
    byte padC[0x2E];
    short animation_count;
    byte *frames;
    int extra_source;
    int field44;
} Object;
typedef struct { u32 magic; int count, faces; int fieldC[3]; } Scene;

/* Publish each table pointer before advancing and publishing its count.
 * The empty barrier preserves GCC's scheduling at this boundary. */
#define LINK_RECORDS(count, array, stride) do { \
    int records = *(int *)geometry; \
    geometry += 4; \
    array = (void *)geometry; \
    __asm__("" : : : "memory"); \
    geometry += records * (stride); \
    count = records; \
} while (0)

#define HEADER ((Scene *)scene)
#define VERTICES ((SceneVertex ***)out_vertices)
#define COUNTS ((int **)out_counts)

#define ANIMATE(stride) do { \
    for (i = 0; i < HEADER->count; ++i) { \
        if (objects[i].animation_count > 0) { \
            objects[i].frames = frames + frame_index * (stride); \
            frame_index += objects[i].animation_count; \
        } \
    } \
    faces = (RawFace *)(frames + frame_index * (stride)); \
} while (0)

void scene_link_tables(byte *scene, byte *geometry, Bounds **out_objects, void *out_vertices, void *out_counts)
{
    volatile int i;
    byte pad14[0x20];
    int face_index, frame_index, cursor, index, magic;
    register Object *objects __asm__("$17");
    byte *frames, *tree;
    RawFace *faces;
    SceneExtra *extras;

    face_index = 0;
    if (HEADER->magic == 0xAABBCCDD || HEADER->magic == 0xAABBCCDE) {
        field_8009A630 = HEADER->count;
        *VERTICES = (SceneVertex **)arena_bump_alloc(HEADER->count * sizeof(SceneVertex *));
        *COUNTS = (int *)arena_bump_alloc(HEADER->count * sizeof(int));
        /* Reuse this word as the extra-record index after locating frames. */
        cursor = (int)scene;
        objects = (Object *)(scene + 0x18);
        for (i = 0; i < HEADER->count; ++i) {
            if (!objects[i].extra_source) face_index += objects[i].count;
        }
        frames = (byte *)cursor + (0x18 + HEADER->count * sizeof(Object));
        frame_index = 0;
        if (HEADER->magic == 0xAABBCCDE) ANIMATE(18);
        else ANIMATE(32);
        extras = (SceneExtra *)&faces[HEADER->faces];
        tree = (byte *)&extras[face_index];
        /* Keep the color table base live here for register allocation. */
        __asm__("" : : "r"(extras));
        for (i = 0; i < face_index; ++i) draw_brighten_quad_rgb(extras[i]);
        field_802E6E40 = tree;
        face_index = 0;
        cursor = 0;
        for (i = 0; i < HEADER->count; ++i) {
            if (objects[i].count) {
                if (objects[i].faces.index == -1) {
                    objects[i].faces.data = &faces[face_index];
                    (*VERTICES)[i] = scene_index_face_vertices(objects[i].faces.data, objects[i].count,
                                                   &(*COUNTS)[i]);
                    face_index += objects[i].count;
                } else {
                    (*VERTICES)[i] = (*VERTICES)[objects[i].faces.index];
                    (*COUNTS)[i] = (*COUNTS)[objects[i].faces.index];
                    objects[i].faces.data = objects[objects[i].faces.index].faces.data;
                }
                if (!objects[i].extra_source) {
                    objects[i].extra = &extras[cursor];
                    cursor += objects[i].count;
                }
            }
        }
        display_wait_for_swap_idle(0);
        __asm__("" : : "r"(objects));
    }
    /* 80002A90 joins with s1 holding the table on valid inputs.
     * The failed magic check at 800025D8 bypasses its assignment and
     * leaves the incoming s1 in place. Capture that same register. */
    __asm__("" : "=r"(objects) : : "memory");

    /* Mesh reuse indices are zero-based, extra links are one-based. */
    for (i = 0; i < HEADER->count; ++i) {
        if (objects[i].extra_source) {
            if (objects[objects[i].extra_source - 1].extra_source) {
                func_80003138(&field_800A9FA8);
                objects[i].extra = objects[16].extra;
            } else {
                objects[i].extra = objects[objects[i].extra_source - 1].extra;
            }
        }
    }
    for (i = 0; i < HEADER->count; ++i) {
        for (index = 0; index < objects[i].count; ++index)
            if (objects[i].extra[index][0][3] & 2)
                draw_clear_palette_first_color((short)objects[i].faces.data[index].corners[1].value);
    }
    *out_objects = (Bounds *)objects;
    if (geometry) {
        D_802C0D58 = 0;
        magic = *(int *)geometry;
        geometry += 4;
        if (magic == 0x112233) {
            int last;
            LINK_RECORDS(D_802C0D58, field_802E729C, 60);
            LINK_RECORDS(D_80290998, field_800C2568, 184);
            LINK_RECORDS(D_80291C04, field_80111FF0, 184);
            LINK_RECORDS(scene_trigger_count, scene_trigger, 60);
            LINK_RECORDS(field_802E7238, field_802E7DA4, 24);
            last = *(int *)geometry;
            geometry += 4;
            field_802C0FA8 = (int *)geometry;
            field_801AE6F0 = last;
        }
        func_8001CA60();
    }
}
