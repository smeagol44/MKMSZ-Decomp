#include "scene_model.h"
#include "target_access.h"

extern int D_800C244C, D_802909E8, D_802C0FF4, D_802E8224;
extern byte field_800B1808[];
extern short field_800A1618[];
extern u16 field_802EA970[];
extern Actor *actor_alloc(void);
extern int palette_acquire(byte *, short, short);
extern void *fill_bytes_signed_count(void *, int, int);
extern void controller_wait(int), controller_exit_current(void);

/* Producer view of the stack allocation. The raw model consumer reads
 * the low byte of layer. The producer writes a halfword. */
typedef SceneExtra FaceColors;
typedef struct {
    int count;
    RawFace *faces;
    FaceColors *colors;
    byte padC[12];
    Transform transform;
    u16 layer;
    byte pad3A[14];
} EffectModel;
typedef char check_effect_model[sizeof(EffectModel) == 0x48 ? 1 : -1];

/* Only corner zero gets byte 3. Preserve the separate channel stores
 * and the placement of the control reads for GCC 2.7.2. */
#define SET_CHANNEL(f, rgb, value) \
    colors[f][0][rgb] = colors[f][1][rgb] = colors[f][2][rgb] = colors[f][3][rgb] = (value)

/* Both controllers snapshot the shared steps and duration on entry.
 * Position comes from the three consecutive inherited words at +6F4.
 * The frame remains live across waits while the actor is on the list.
 * The two target stores precede the allocation test even on failure.
 * See docs/omega12-models.md for the attempted accesses and limits. */

void model_run_xz_quads(void)
{
    EffectModel model;
    RawFace faces[2];
    FaceColors colors[2];
    int palette, ticks, i;
    u32 radiusStep, blueStep, radius;
    Controller *c = g_current_controller;
    Actor *actor;

    colors[0][0][3] = 0x3E;
    SET_CHANNEL(0, 0, c->args[2]);
    SET_CHANNEL(0, 1, c->args[3]);
    SET_CHANNEL(0, 2, c->args[4]);
    colors[1][0][3] = 0x3E;
    SET_CHANNEL(1, 0, c->args[2]);
    SET_CHANNEL(1, 1, c->args[3]);
    blueStep = D_802C0FF4;
    radiusStep = D_800C244C;
    ticks = D_802E8224;
    SET_CHANNEL(1, 2, c->args[4]);

    palette = palette_acquire(field_800B1808, 0x100, 0);
    if (palette < 0)
        controller_exit_current();

    radius = D_802909E8;
    faces[0].corners[0].y = 0;
    faces[0].corners[1].x = 0;
    faces[0].corners[1].y = 0;
    faces[0].corners[2].x = 0;
    faces[0].corners[2].y = 0;
    faces[0].corners[3].y = 0;
    faces[0].corners[0].x = radius;
    faces[0].corners[0].z = -radius;
    faces[0].corners[1].z = -radius;
    faces[0].corners[2].z = radius;
    faces[0].corners[3].x = radius;
    faces[0].corners[3].z = radius;
    field_802EA970[0] |= 0x60; /* texture 600 */
    faces[0].corners[2].value = 0;
    faces[0].corners[3].value = 0x1F;
    faces[0].uv2 = 0x3F1F;
    faces[0].uv3 = 0x3F00;
    faces[0].corners[1].value = palette - 0x80;
    faces[0].corners[0].value = 600;
    faces[1].corners[0].x = 0;
    faces[1].corners[0].y = 0;
    faces[1].corners[1].y = 0;
    faces[1].corners[2].y = 0;
    faces[1].corners[3].x = 0;
    faces[1].corners[3].y = 0;
    faces[1].corners[0].z = -radius;
    faces[1].corners[1].x = -radius;
    faces[1].corners[1].z = -radius;
    faces[1].corners[2].x = -radius;
    faces[1].corners[2].z = radius;
    faces[1].corners[3].z = radius;
    faces[1].corners[3].value = 0;
    faces[1].corners[2].value = 0x1F;
    faces[1].uv3 = 0x3F1F;
    faces[1].uv2 = 0x3F00;
    faces[1].corners[1].value = palette - 0x80;
    faces[1].corners[0].value = 600;

    fill_bytes_signed_count(&model, 0, sizeof(model));
    model.faces = faces;
    model.count = 2;
    model.colors = colors;
    transform_rotation_yxz(field_800A1618, &model.transform);
    model.transform.x = g_current_controller->arg0 >> 8;
    model.transform.y = (int)g_current_controller->records >> 8;
    model.transform.z = (int)g_current_controller->args[0] >> 8;
    actor = actor_alloc();
    model.layer = player_actor->layer;
    TARGET_AT(byte *, actor, 0x98) = (byte *)&model;
    TARGET_DELAY_SLOT_AT(u16, actor, 0x8C) = 0x80;
    if (actor) {
        actor_list_insert(actor, &active_actors);
        for (i = 0; i < ticks; i++) {
            colors[0][0][2] += blueStep;
            colors[0][1][2] += blueStep;
            colors[0][2][2] += blueStep;
            colors[0][3][2] += blueStep;
            colors[1][0][2] += blueStep;
            colors[1][1][2] += blueStep;
            colors[1][2][2] += blueStep;
            colors[1][3][2] += blueStep;
            faces[0].corners[0].x += radiusStep;
            faces[0].corners[0].z -= radiusStep;
            faces[0].corners[1].z -= radiusStep;
            faces[0].corners[2].z += radiusStep;
            faces[0].corners[3].x += radiusStep;
            faces[0].corners[3].z += radiusStep;
            faces[1].corners[0].z -= radiusStep;
            faces[1].corners[1].x -= radiusStep;
            faces[1].corners[1].z -= radiusStep;
            faces[1].corners[2].x -= radiusStep;
            faces[1].corners[2].z += radiusStep;
            faces[1].corners[3].z += radiusStep;
            controller_wait(2);
        }
        actor_list_remove(actor, &active_actors);
    }
    controller_exit_current();
}

void model_run_xy_quads(void)
{
    RawFace faces[2];
    FaceColors colors[2];
    EffectModel model;
    int palette, ticks, i;
    u32 radiusStep, blueStep, radius;
    Controller *c = g_current_controller;
    Actor *actor;

    colors[0][0][3] = 0x3E;
    SET_CHANNEL(0, 0, c->args[2]);
    SET_CHANNEL(0, 1, c->args[3]);
    SET_CHANNEL(0, 2, c->args[4]);
    colors[1][0][3] = 0x3E;
    SET_CHANNEL(1, 0, c->args[2]);
    SET_CHANNEL(1, 1, c->args[3]);
    blueStep = D_802C0FF4;
    radiusStep = D_800C244C;
    ticks = D_802E8224;
    SET_CHANNEL(1, 2, c->args[4]);

    palette = palette_acquire(field_800B1808, 0x100, 0);
    if (palette < 0)
        controller_exit_current();

    radius = D_802909E8;
    faces[0].corners[0].z = 0;
    faces[0].corners[3].x = 0;
    faces[0].corners[3].z = 0;
    faces[0].corners[2].x = 0;
    faces[0].corners[2].z = 0;
    faces[0].corners[1].z = 0;
    faces[0].corners[0].x = radius;
    faces[0].corners[0].y = -radius;
    faces[0].corners[3].y = -radius;
    faces[0].corners[2].y = radius;
    faces[0].corners[1].x = radius;
    faces[0].corners[1].y = radius;
    field_802EA970[0] |= 0x60; /* texture 600 */
    faces[0].corners[2].value = 0;
    faces[0].uv3 = 0x1F;
    faces[0].uv2 = 0x3F1F;
    faces[0].corners[3].value = 0x3F00;
    faces[0].corners[1].value = palette - 0x80;
    faces[0].corners[0].value = 600;
    faces[1].corners[0].x = 0;
    faces[1].corners[0].z = 0;
    faces[1].corners[1].x = 0;
    faces[1].corners[1].z = 0;
    faces[1].corners[2].z = 0;
    faces[1].corners[3].z = 0;
    faces[1].corners[0].y = -radius;
    faces[1].corners[1].y = radius;
    faces[1].corners[2].x = -radius;
    faces[1].corners[2].y = radius;
    faces[1].corners[3].x = -radius;
    faces[1].corners[3].y = -radius;
    faces[1].corners[2].value = 0x1F;
    faces[1].corners[3].value = 0x3F1F;
    faces[1].uv2 = 0x3F00;
    faces[1].uv3 = 0;
    faces[1].corners[1].value = palette - 0x80;
    faces[1].corners[0].value = 600;

    fill_bytes_signed_count(&model, 0, sizeof(model));
    model.faces = faces;
    model.count = 2;
    model.colors = colors;
    transform_rotation_yxz(field_800A1618, &model.transform);
    model.transform.x = g_current_controller->arg0 >> 8;
    model.transform.y = (int)g_current_controller->records >> 8;
    model.transform.z = (int)g_current_controller->args[0] >> 8;
    actor = actor_alloc();
    model.layer = player_actor->layer;
    TARGET_AT(byte *, actor, 0x98) = (byte *)&model;
    TARGET_DELAY_SLOT_AT(u16, actor, 0x8C) = 0x80;
    if (actor) {
        actor_list_insert(actor, &active_actors);
        for (i = 0; i < ticks; i++) {
            colors[0][0][2] += blueStep;
            colors[0][1][2] += blueStep;
            colors[0][2][2] += blueStep;
            colors[0][3][2] += blueStep;
            colors[1][0][2] += blueStep;
            colors[1][1][2] += blueStep;
            colors[1][2][2] += blueStep;
            colors[1][3][2] += blueStep;
            faces[0].corners[3].y -= radiusStep;
            faces[0].corners[2].y += radiusStep;
            faces[0].corners[1].x += radiusStep;
            faces[0].corners[1].y += radiusStep;
            faces[0].corners[0].x += radiusStep;
            faces[0].corners[0].y -= radiusStep;
            faces[1].corners[0].y -= radiusStep;
            faces[1].corners[1].y += radiusStep;
            faces[1].corners[2].x -= radiusStep;
            faces[1].corners[2].y += radiusStep;
            faces[1].corners[3].x -= radiusStep;
            faces[1].corners[3].y -= radiusStep;
            controller_wait(2);
        }
        actor_list_remove(actor, &active_actors);
    }
    controller_exit_current();
}
