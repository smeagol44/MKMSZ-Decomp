#include "model_effects.h"
#include "model_grid.h"
#include "target_access.h"

extern short field_800A1618[];
extern Actor *actor_alloc(void);
extern void *fill_bytes_signed_count(void *, int, int);
extern void controller_wait(int), controller_exit_current(void);

extern RawFace model_grid_faces[64];
extern FaceColors model_grid_colors[64];
extern SceneVertex model_grid_velocity[64];
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern void controller_remove(Controller *);
extern int random_uniform(unsigned), random_spread(int);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern Transform view_matrix;

#define COLOR(j) model_grid_colors[i][j]
#define CURRENT_FACE (*(RawFace *)((byte *)&model_grid_faces + offset))
#define CORNER(j) CURRENT_FACE.corners[j]
#define PIECE_CORNER(j) model_grid_faces[piece].corners[j]
#define SPEED model_grid_velocity[piece]
#define SHIFT(c) PIECE_CORNER(0).c += (SPEED.c >> 8); \
                 PIECE_CORNER(1).c += (SPEED.c >> 8); \
                 PIECE_CORNER(2).c += (SPEED.c >> 8); \
                 PIECE_CORNER(3).c += (SPEED.c >> 8)
#define SHRINK(shift) PIECE_CORNER(0).x += (PIECE_CORNER(3).x - PIECE_CORNER(0).x) >> (shift); \
                      PIECE_CORNER(0).y += (PIECE_CORNER(3).y - PIECE_CORNER(0).y) >> (shift); \
                      PIECE_CORNER(1).x += (PIECE_CORNER(3).x - PIECE_CORNER(1).x) >> (shift); \
                      PIECE_CORNER(1).y += (PIECE_CORNER(3).y - PIECE_CORNER(1).y) >> (shift)

/* 800507D0 and 80052898 copy their controller address to +714 for
 * this child. The gate protects shared arrays from a second grid.
 * The owner address is a pool slot, with no generation check. */
void model_run_fragment_grid(void)
{
    EffectModel model;
    Controller *owner = (Controller *)g_current_controller->args[6];
    Actor *actor;
    Bounds *bounds;
    register int height __asm__("$5");
    int i, piece, offset;
    RawFace *face;
    register int dv __asm__("$13");
    register int v __asm__("$8");
    register int startY __asm__("$3");
    int origin, x, y, dx, dy, base, u, du;

    if (owner->actor->field78 != 11)
        owner->field654 = 0;
    if (model_grid_gate)
        controller_exit_current();
    gameplay_sfx_wrapper(0x34, 0, sfx_pan_at_fixed_x(owner->actor->x));
    owner->actor->flags |= 0x20;
    owner->actor->flags |= 0x100;
    model_grid_gate = (u32)owner;
    bounds = owner->actor->bounds;
    transform_install_rotation(&view_matrix);
    transform_install_translation(&view_matrix);
    fill_bytes_signed_count(&model, 0, sizeof(model));
    model.faces = model_grid_faces;
    model.count = 64;
    model.colors = model_grid_colors;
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
        model_grid_velocity[i].x = random_spread(0x800);
        model_grid_velocity[i].y = -random_uniform(0x2100) - 0x2400;
        model_grid_velocity[i].z = random_spread(0x200);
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
    /* GCC 2.7.2 needs separate pointer and byte-offset induction.
     * Both name the same face. Tied inputs keep the row accumulators
     * and address forms distinct. Each register has a local value. */
    for (i = 0, face = model_grid_faces, offset = 0, v = 0;
         i < 64; face++, i++, offset += sizeof(RawFace)) {
        __asm__("" : "=r"(face), "=r"(offset) : "0"(face), "1"(offset));
        __asm__("" : "=r"(y), "=r"(v) : "0"(y), "1"(v), "r"(dv));
        /* The two lower corners coincide, including their UVs. */
        if (owner->actor->render & 0x10) {
            CORNER(0).x = origin + x + dx;
            CORNER(3).x = origin + x + dx;
            CORNER(2).x = origin + x + dx;
            CORNER(1).x = origin + x;
            CORNER(0).y = y;
            CORNER(1).y = y;
            CORNER(3).y = y + dy;
            CORNER(2).y = y + dy;
            CORNER(2).value = (base + u + du) | (v << 8);
            CORNER(3).value = (base + u) | (v << 8);
            CURRENT_FACE.uv3 = (base + u + du) | ((v + dv) << 8);
            CURRENT_FACE.uv2 = (base + u + du) | ((v + dv) << 8);
        } else {
            CORNER(0).x = origin + x;
            CORNER(1).x = origin + x + dx;
            CORNER(3).x = origin + x + dx;
            CORNER(2).x = origin + x + dx;
            CORNER(0).y = y;
            CORNER(1).y = y;
            CORNER(3).y = y + dy;
            CORNER(2).y = y + dy;
            CORNER(2).value = (base + u) | (v << 8);
            CORNER(3).value = (base + u + du) | (v << 8);
            CURRENT_FACE.uv3 = (base + u + du) | ((v + dv) << 8);
            CURRENT_FACE.uv2 = (base + u + du) | ((v + dv) << 8);
        }
        CORNER(0).z = face->corners[1].z = face->corners[2].z = face->corners[3].z = 0;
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
    /* Both stores are attempted on exhaustion, the second in the
     * zero-test delay slot. See docs/campaigns/omega/13/omega13-model.md. */
    TARGET_AT(byte *, actor, 0x98) = (byte *)&model;
    TARGET_DELAY_SLOT_AT(u16, actor, 0x8C) = 0x80;
    if (actor) {
        actor_list_insert(actor, &active_actors);

        for (i = 0; i < 60; i++) {
            for (piece = 0; piece < 64; piece++) {
                if (PIECE_CORNER(0).y < 0) {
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
    /* Sample the actor in this slot now. The clone's inherited actor
     * need no longer be the same after a scheduler interruption. */
    if (owner->actor->field78 == 11) {
        model_grid_gate = 0;
        controller_exit_current();
    }
    actor_list_remove(owner->actor, &active_actors);
    controller_remove(owner);
    model_grid_gate = 0;
    controller_exit_current();
}
