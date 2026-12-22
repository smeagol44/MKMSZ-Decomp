/* Research only. See docs/campaigns/omega/12/omega12-models.md for the ownership and
 * compiler holds. All register bindings have local input values. */
#include "scene_model.h"
#include "target_access.h"

extern short field_800A1618[];
extern Actor *actor_alloc(void);
extern void *fill_bytes_signed_count(void *, int, int);
extern void controller_wait(int), controller_exit_current(void);

typedef byte FaceColors[4][4];
typedef struct {
    int count;
    RawFace *faces;
    FaceColors *colors;
    byte padC[12];
    Transform transform;
    u16 layer;
    byte pad3A[14];
} EffectModel;

extern int field_800A1620;
extern RawFace field_800B8D20[];
extern FaceColors field_800B9620[];
extern SceneVertex field_800B9A20[];
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern void controller_remove(Controller *);
extern int func_80015F80(unsigned), func_80015FD8(int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern Transform view_matrix;

#define COLOR(j) field_800B9620[i][j]
#define CORNER(j) field_800B8D20[i].corners[j]
#define SPEED field_800B9A20[piece]
#define SHIFT(c) CORNER(0).c += (SPEED.c >> 8); \
                 CORNER(1).c += (SPEED.c >> 8); \
                 CORNER(2).c += (SPEED.c >> 8); \
                 CORNER(3).c += (SPEED.c >> 8)
#define SHRINK(shift) CORNER(0).x += (CORNER(3).x - CORNER(0).x) >> (shift); \
                      CORNER(0).y += (CORNER(3).y - CORNER(0).y) >> (shift); \
                      CORNER(1).x += (CORNER(3).x - CORNER(1).x) >> (shift); \
                      CORNER(1).y += (CORNER(3).y - CORNER(1).y) >> (shift)

void func_80061700(void)
{
    EffectModel model;
    Controller *owner = (Controller *)g_current_controller->args[6];
    Actor *actor;
    Bounds *bounds;
    register int height __asm__("$5");
    int i, piece;
    register int dv __asm__("$13");
    register int v __asm__("$8");
    register int startY __asm__("$3");
    int origin, x, y, dx, dy, base, u, du;

    if (owner->actor->field78 != 11)
        owner->field654 = 0;
    if (field_800A1620)
        controller_exit_current();
    gameplay_sfx_wrapper(0x34, 0, sfx_pan_at_fixed_x(owner->actor->x));
    owner->actor->flags |= 0x20;
    owner->actor->flags |= 0x100;
    field_800A1620 = (int)owner;
    bounds = owner->actor->bounds;
    transform_install_rotation(&view_matrix);
    transform_install_translation(&view_matrix);
    fill_bytes_signed_count(&model, 0, sizeof(model));
    model.faces = field_800B8D20;
    model.count = 64;
    model.colors = field_800B9620;
    transform_rotation_yxz(field_800A1618, &model.transform);
    model.transform.x = owner->actor->x >> 8;
    model.transform.y = owner->actor->y >> 8;
    model.transform.z = owner->actor->z >> 8;
    for (i = 0; i < 64; i++) {
        COLOR(0)[3] = 0x3E;
        COLOR(0)[0] = COLOR(0)[1] = COLOR(0)[2] =
        COLOR(1)[0] = COLOR(1)[1] = COLOR(1)[2] =
        COLOR(2)[0] = COLOR(2)[1] = COLOR(2)[2] =
        COLOR(3)[0] = COLOR(3)[1] = COLOR(3)[2] = 0x80;
    }
    for (i = 0; i < 64; i++) {
        field_800B9A20[i].x = func_80015FD8(0x800);
        field_800B9A20[i].y = -func_80015F80(0x2100) - 0x2400;
        field_800B9A20[i].z = func_80015FD8(0x200);
    }
    if (owner->actor->render & 0x10) {
        origin = (-bounds->dx + owner->actor->width) * 2;
        dx = -owner->actor->width >> 2;
    } else {
        origin = -bounds->dx * 2;
        dx = ((-bounds->dx + owner->actor->width) * 2 - origin) >> 3;
    }
    x = 0;
    base = 0;
    u = 0;
    startY = (-108 - bounds->dy) * 2;
    height = owner->actor->height;
    __asm__("" : "=r"(startY) : "0"(startY), "r"(height));
    y = startY;
    dy = ((-(bounds->dy + 108) + height) * 2 - y) >> 3;
    du = (unsigned)owner->actor->width >> 3;
    dv = (unsigned)height >> 3;
    v = 0;
    for (i = 0; i < 64; i++) {
        int top;
        __asm__("" : "=r"(y), "=r"(v) : "0"(y), "1"(v), "r"(dv));
        top = v << 8;
        if (owner->actor->render & 0x10) {
            CORNER(0).x = origin + x + dx;
            CORNER(3).x = origin + x + dx;
            CORNER(2).x = origin + x + dx;
            CORNER(1).x = origin + x;
            CORNER(0).y = y;
            CORNER(1).y = y;
            CORNER(3).y = y + dy;
            CORNER(2).y = y + dy;
            CORNER(2).value = (base + u + du) | top;
            CORNER(3).value = (base + u) | top;
            field_800B8D20[i].uv3 = (base + u + du) | ((v + dv) << 8);
            field_800B8D20[i].uv2 = (base + u + du) | ((v + dv) << 8);
        } else {
            CORNER(0).x = origin + x;
            CORNER(1).x = origin + x + dx;
            CORNER(3).x = origin + x + dx;
            CORNER(2).x = origin + x + dx;
            CORNER(0).y = y;
            CORNER(1).y = y;
            CORNER(3).y = y + dy;
            CORNER(2).y = y + dy;
            CORNER(2).value = (base + u) | top;
            CORNER(3).value = (base + u + du) | top;
            field_800B8D20[i].uv3 = (base + u + du) | ((v + dv) << 8);
            field_800B8D20[i].uv2 = (base + u + du) | ((v + dv) << 8);
        }
        CORNER(0).z = CORNER(1).z = CORNER(2).z = CORNER(3).z = 0;
        CORNER(0).value = owner->actor->texture_copy;
        CORNER(1).value = owner->actor->palette;
        x += dx;
        u += du;
        if ((i % 8 == 7) & (i != 0)) {
            x = 0;
            u = 0;
            y += dy;
            v += dv;
        }
    }
    actor = actor_alloc();
    TARGET_AT(EffectModel *, actor, 0x98) = &model;
    TARGET_DELAY_SLOT_AT(u16, actor, 0x8C) = 0x80;
    if (actor) {
        actor_list_insert(actor, &active_actors);
#undef CORNER
#define CORNER(j) field_800B8D20[piece].corners[j]

        for (i = 0; i < 60; i++) {
            for (piece = 0; piece < 64; piece++) {
                if (CORNER(0).y < 0) {
                    SHIFT(x);
                    SHIFT(y);
                    SHIFT(z);
                    if (!(i & 15)) {
                        SHRINK(3);
                    }
                    SPEED.y += 0x500;
                } else {
                    SHRINK(2);
                }
            }
            controller_wait(2);
        }
        actor_list_remove(actor, &active_actors);
    }
    if (owner->actor->field78 == 11) {
        field_800A1620 = 0;
        controller_exit_current();
    }
    actor_list_remove(owner->actor, &active_actors);
    controller_remove(owner);
    field_800A1620 = 0;
    controller_exit_current();
}
