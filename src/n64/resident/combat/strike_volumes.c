/* Strike test between the current actor and the player or three other targets.
 *
 * Both sides become an eight-corner volume about their own origin, turned
 * by the shared transform. A hit needs a corner or centre of one volume
 * inside the projected hull of the other. Field names and the geometry
 * are described in docs/campaigns/omega/14/omega14-collision.md. The
 * source form and its limits are in docs/campaigns/omega/15/omega15-collision.md. */
#include "action_calls.h"
#include "matrix_ops.h"
#include "target_access.h"
#include "contact_bounds.h"
#include "damage.h"

typedef struct Strike {
    short x, y, width, height;
    u16 reaction, damage, flags, xp;
} Strike;
typedef struct {
    int y, x;
} Point;
/* Big-endian: halves[3] is the low half of x. */
typedef union {
    Point p;
    ContactPointYX fields;
    u16 halves[4];
} BoundsPoint;
/* A doubleword local. Only the point member is used. */
typedef union {
    Point p;
    long long pair;
} LocalPoint;
typedef short Corner[4];
typedef int Vertex[4];

extern int actor_bottom_pixels(Actor *), actor_left_pixels(Actor *), actor_top_pixels(Actor *);
extern int actor_right_pixels(Actor *), actor_pair_spans_block(Actor *, Actor *);
extern int earth_boss_active, prison_bridge_boss_active;
extern byte input_map_empty[];
extern short field_8010BCE8;
extern byte bridge_boss_active;
extern int field_802E83D8, field_802C1BA0;
extern u16 strike_was_blocked;
extern void award_scaled_experience(Controller *, u16);
extern void emit_particles_at_snapshot(void), reaction_knockdown_off_ledge(void);
/* Only the Bridge member of this overlay address has been reviewed. */
extern int overlay_target_802F1B00(short *);
extern void normal_from_three_points(int *, int *, int *, short *);
extern int sqrt_unsigned_via_float(unsigned int);
extern int stage_id;
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern void actor_show(void), actor_disable_blending(void);
extern Transform local_motion_transform;
/* encounter_boxes.h declares these four as records. Reading them through
 * record or cast forms changes the stock instructions here. */
extern int encounter_body_center[3], encounter_blow_center[3];
extern Corner encounter_body_box[2], encounter_blow_box[2];
extern Corner field_800C2408[8], field_8010BCA8[8];
extern Vertex field_800EEC30[9], field_800C1270[9];
/* Eight corners, their mean, then the translation. The fourth word of
 * each row has no established role here. */
extern Vertex field_802C1078[10], field_800EECD8[10];
extern ContactHull field_80111F08, field_802C16C8;
extern Controller *field_802909B4;
extern Process field_800A1190[], field_800A1290[];
extern Strike **strike_lists_by_kind[];
#define CURRENT g_current_controller
#define PLAYER g_player_controller
#define BODY encounter_body_box
#define BLOW encounter_blow_box
#define MATRIX local_motion_transform
#define BODY_CENTER encounter_body_center
#define BLOW_CENTER encounter_blow_center
#define BH field_80111F08
#define TH field_802C16C8

#define FACE(v, h, i, a, b, c)                                                                         \
    normal_from_three_points((v)[a], (v)[b], (v)[c], (h).normal[i]);                                   \
    (h).point[i][0] = (v)[a][0];                                                                       \
    (h).point[i][1] = (v)[a][1];                                                                       \
    (h).point[i][2] = (v)[a][2]
#define ROTATE(c, v, i) transform_current_point((c)[i], (v)[i], &scratch)
#define VOLUME(actor, c, v, h, span, r, publish)                                                       \
    MATRIX.x = (actor)->x >> 8;                                                                        \
    MATRIX.y = ((actor)->y >> 8) - 216;                                                                \
    MATRIX.z = (actor)->z >> 8;                                                                        \
    angles[0] = angles[2] = 0;                                                                         \
    angles[1] = -(actor)->yaw;                                                                     \
    transform_rotation_xyz(angles, &MATRIX);                                                           \
    transform_install_rotation(&MATRIX);                                                               \
    transform_install_translation(&MATRIX);                                                            \
    extent = span##Lo.p.x - span##Hi.p.x;                                                              \
    if (extent < 0) extent = span##Hi.p.x - span##Lo.p.x;                                              \
    extent >>= 1;                                                                                      \
    if (publish) r = extent;                                                                           \
    (c)[0][0] = (u32)span##Lo.p.x << 1;                                                                \
    (c)[3][0] = (u32)span##Lo.p.x << 1;                                                                \
    (c)[4][0] = (u32)span##Lo.p.x << 1;                                                                \
    (c)[7][0] = (u32)span##Lo.p.x << 1;                                                                \
    (c)[1][0] = (u32)span##Hi.p.x << 1;                                                                \
    (c)[2][0] = (u32)span##Hi.p.x << 1;                                                                \
    (c)[5][0] = (u32)span##Hi.p.x << 1;                                                                \
    (c)[6][0] = (u32)span##Hi.p.x << 1;                                                                \
    (c)[0][1] = (u32)span##Lo.p.y << 1;                                                                \
    (c)[1][1] = (u32)span##Lo.p.y << 1;                                                                \
    (c)[4][1] = (u32)span##Lo.p.y << 1;                                                                \
    (c)[5][1] = (u32)span##Lo.p.y << 1;                                                                \
    (c)[2][1] = (u32)span##Hi.p.y << 1;                                                                \
    (c)[3][1] = (u32)span##Hi.p.y << 1;                                                                \
    (c)[6][1] = (u32)span##Hi.p.y << 1;                                                                \
    (c)[7][1] = (u32)span##Hi.p.y << 1;                                                                \
    (c)[0][2] = -extent;                                                                               \
    (c)[1][2] = -extent;                                                                               \
    (c)[2][2] = -extent;                                                                               \
    (c)[3][2] = -extent;                                                                               \
    (c)[4][2] = extent;                                                                                \
    (c)[5][2] = extent;                                                                                \
    (c)[6][2] = extent;                                                                                \
    (c)[7][2] = extent;                                                                                \
    if (publish) {                                                                                     \
        (v)[9][0] = MATRIX.x;                                                                          \
        (v)[9][1] = MATRIX.y;                                                                          \
        (v)[9][2] = MATRIX.z;                                                                          \
    }                                                                                                  \
    ROTATE(c, v, 0);                                                                                   \
    ROTATE(c, v, 1);                                                                                   \
    ROTATE(c, v, 2);                                                                                   \
    ROTATE(c, v, 3);                                                                                   \
    ROTATE(c, v, 4);                                                                                   \
    ROTATE(c, v, 5);                                                                                   \
    ROTATE(c, v, 6);                                                                                   \
    ROTATE(c, v, 7);                                                                                   \
    FACE(v, h, 0, 0, 1, 2);                                                                            \
    FACE(v, h, 1, 1, 5, 6);                                                                            \
    FACE(v, h, 2, 4, 0, 3);                                                                            \
    FACE(v, h, 3, 5, 4, 7);                                                                            \
    FACE(v, h, 4, 4, 5, 0);                                                                            \
    FACE(v, h, 5, 3, 2, 6)
#define CENTER(v, k)                                                                                   \
    (v)[8][k] = 0;                                                                                     \
    for (j = 0; j < 8; j++)                                                                            \
        (v)[8][k] += (v)[j][k];                                                                        \
    (v)[8][k] >>= 3
/* Results nobody reads. The stock body keeps two marks of a removed
 * conditional here: the source pointer is reloaded after the comparison,
 * and the loop optimizer counted 69 to 100 more instructions than the
 * surviving ones when it chose which vertex addresses to keep. The
 * comparison operands are supported by the instruction order. The arms
 * are not recoverable: any work of that size gives the same 9,520 bytes. */
#define DISCARDED_FACING(target)                                                                       \
    if ((source->x >> 8) < ((target)->actor->x >> 8)) {                                                \
        dx = hit->x * 90 / 100;                                                                        \
        dy = hit->y * 94 / 100;                                                                        \
        dz = hit->width * 90 / 100;                                                                    \
        extent = hit->height * 94 / 100;                                                               \
        contact = (hit->x - hit->width) * 90 / 100;                                                    \
        distance = (hit->y + hit->height) * 94 / 100;                                                  \
    }
/* A second removed conditional, on the source pointer alone. */
#define DISCARDED_SOURCE()                                                                             \
    if (source)                                                                                        \
        dx = 0;                                                                                        \
    else                                                                                               \
        dy = 1
#define BOUNDS(target, adjust)                                                                         \
    firstPoint.p.y = actor_top_pixels((target)->actor);                                                \
    if (adjust) firstPoint.p.y += 108 - (target)->actor->body_height;                                      \
    lastPoint.p.y = actor_bottom_pixels((target)->actor);                                              \
    if (adjust) lastPoint.p.y += 108 - (target)->actor->body_height;                                       \
    firstPoint.p.x = actor_left_pixels((target)->actor);                                               \
    lastPoint.p.x = actor_right_pixels((target)->actor);                                               \
    if (!(adjust)) {                                                                                   \
        width = lastPoint.p.x - firstPoint.p.x >= 0                                                    \
                    ? lastPoint.halves[3] - firstPoint.halves[3]                                       \
                    : firstPoint.halves[3] - lastPoint.halves[3];                                      \
    } else {                                                                                           \
        width = lastPoint.p.x - firstPoint.p.x;                                                        \
        if (width < 0) width = firstPoint.p.x - lastPoint.p.x;                                         \
        if ((target)->actor->kind == 0) width *= 2;                                                 \
    }                                                                                                  \
    contact_inset_horizontal(&firstPoint.fields, &lastPoint.fields, width, hit->flags);                \
    BODY_CENTER[0] = (target)->actor->x >> 8;                                                          \
    BODY_CENTER[1] = (target)->actor->y >> 8;                                                          \
    BODY_CENTER[2] = (target)->actor->z >> 8;                                                          \
    bodyLo.p.x = BODY[0][0] = firstPoint.p.x - BODY_CENTER[0];                                         \
    bodyLo.p.y = BODY[0][1] = firstPoint.p.y - BODY_CENTER[1];                                         \
    BODY[0][2] = 0;                                                                                    \
    bodyHi.p.x = BODY[1][0] = lastPoint.p.x - BODY_CENTER[0];                                          \
    bodyHi.p.y = BODY[1][1] = lastPoint.p.y - BODY_CENTER[1];                                          \
    BODY[1][2] = 0;                                                                                    \
    DISCARDED_FACING(target);                                                                          \
    BLOW_CENTER[0] = source->x >> 8;                                                                   \
    BLOW_CENTER[1] = source->y >> 8;                                                                   \
    BLOW_CENTER[2] = source->z >> 8;                                                                   \
    if (source->render & 16)                                                                           \
        blowLo.p.x = BLOW[0][0] = -hit->x * 90 / 100;                                                  \
    else                                                                                               \
        blowLo.p.x = BLOW[0][0] = (hit->x - hit->width) * 90 / 100;                                    \
    blowLo.p.y = BLOW[0][1] = hit->y * 94 / 100;                                                       \
    BLOW[0][2] = 0;                                                                                    \
    blowHi.p.x = BLOW[1][0] = BLOW[0][0] + hit->width * 90 / 100;                                      \
    blowHi.p.y = BLOW[1][1] = BLOW[0][1] + hit->height * 94 / 100;                                     \
    BLOW[1][2] = 0
#define GEOMETRY(target, adjust, attack, defense)                                                      \
    BOUNDS(target, adjust);                                                                            \
    VOLUME(source, field_800C2408, attack, BH, blow, attack_radius, adjust);                           \
    VOLUME((target)->actor, field_8010BCA8, defense, TH, body, body_radius, adjust);                   \
    CENTER(attack, 0);                                                                                 \
    CENTER(attack, 1);                                                                                 \
    CENTER(attack, 2);                                                                                 \
    CENTER(defense, 0);                                                                                \
    CENTER(defense, 1);                                                                                \
    CENTER(defense, 2)
/* The clone request is not checked. Both callers add the last word. */
#define COLD_EFFECT(count)                                                                             \
    field_8010BCE8 = 0x145;                                                                            \
    child = controller_clone_alloc(0x28, emit_particles_at_snapshot);                                  \
    TARGET_AT(u32, child, 0x680) = count;                                                              \
    TARGET_AT(Controller *, child, 0x684) = target

u16 strike_test_volumes(Strike *hit, u16 query)
{
    byte unused[8]; /* Frame space without a known use. */
    short angles[4];
    BoundsPoint firstPoint, lastPoint;
    int scratch;
    short variant;
    u16 damage;
    int i, j, width;
    int body_radius, attack_radius;
    int extent;
    int contact;
    short hits;
    Actor *source;
    Controller *target, *child;
    int dx, dy, dz;
    u32 distance;
    LocalPoint blowLo, blowHi, bodyLo, bodyHi;

    source = CURRENT->actor;
    if (((u32)hit >> 28) != 8) goto miss;
    if (!PLAYER) return 8;
    hits = 0;
    if ((CURRENT->type != 1) & (CURRENT->type != 0x700)) {
        strike_was_blocked = 0;
        if (PLAYER->actor->flags & 0x100) return 0x4000;
        DISCARDED_SOURCE();
        GEOMETRY(PLAYER, 0, field_800EEC30, field_800C1270);
        contact = 0;
        for (i = 0; i < 9; i++)
            if (contact_hull_contains_xy(field_800EEC30[i], &TH)) {
                contact = 1;
                break;
            }
        for (i = 0; i < 9; i++)
            if (contact_hull_contains_xy(field_800C1270[i], &BH)) {
                contact = 1;
                break;
            }
        if (!contact) goto miss;
        if (hit->reaction == 6 && PLAYER->action == 0x302) return 0x4000;
        if (actor_pair_spans_block(PLAYER->actor, CURRENT->actor)) return 0x4000;
        if (query == 1) return 0x8000;
        actor_set_input_map(PLAYER->actor, (int)input_map_empty);
        CURRENT->trait_flags |= 2;
        PLAYER->opponent_actor = CURRENT->actor;
        PLAYER->opponent = CURRENT;
        CURRENT->opponent_actor = PLAYER->actor;
        CURRENT->opponent = PLAYER;
        PLAYER->incoming_action = CURRENT->action;
        if ((u16)strike_test_input_block(&variant, hit->flags) == 0x8000) {
            damage = hit->damage & 255;
            strike_was_blocked = 1;
            if ((short)PLAYER->health - damage > 0) {
                PLAYER->saved_entry = field_800A1290[hit->reaction & 255];
                install_action(PLAYER, field_800A1290[hit->reaction & 255]);
                controller_apply_damage(PLAYER, &damage);
                return 0x8000;
            }
        }
        damage = hit->damage >> 8;
        controller_apply_damage(PLAYER, &damage);
        field_802909B4 = CURRENT;
        if (PLAYER->action == 0x30D) {
            PLAYER->saved_entry = reaction_knockdown_off_ledge;
            actor_install_reaction((int)reaction_knockdown_off_ledge, PLAYER);
        } else if (PLAYER->action == 0x30F) {
            PLAYER->saved_entry = reaction_knockdown_off_ledge;
            actor_install_reaction((int)reaction_knockdown_off_ledge, PLAYER);
        } else {
            PLAYER->saved_entry = field_800A1190[hit->reaction >> 8];
            actor_install_reaction((int)field_800A1190[hit->reaction >> 8], PLAYER);
        }
        return 0x8000;
    }
    if (earth_boss_active && earth_process_pose_strike((short *)hit) == 0x8000) return 0x8000;
    if (prison_bridge_boss_active && encounter_process_pose_strike((short *)hit) == 0x8000) return 0x8000;
    if (bridge_boss_active && overlay_target_802F1B00((short *)hit) == 0x8000) return 0x8000;
    goto targets;
miss:
    /* Emits nothing. It keeps this exit apart from the last return. */
    __asm__("");
    return 0x4000;
targets:
    for (i = 0; i < 3; i++) {
        target = controller_find_masked(i + 2, 0xFFFF);
        if (!target) {
            if (stage_id != 3) continue;
            if (i >= 3) continue; /* Always false. The stock body repeats the test. */
            if (hit != strike_lists_by_kind[player_actor->kind][19]) continue;
            target = controller_find_masked(i + 0x50, 0xFFFF);
        }
        if (!target || target->action == 0x502 || !target->health || target->action == 0x619)
            continue;
        strike_was_blocked = 0;
        if (target->actor->flags & 0x100) continue;
        if (!(player_actor->render & 16) ? player_actor->x > target->actor->x
                                         : player_actor->x < target->actor->x)
            continue;
        DISCARDED_SOURCE();

        GEOMETRY(target, 1, field_802C1078, field_800EECD8);
        contact = 0;
        dx = field_802C1078[8][0] - field_800EECD8[8][0];
        dy = field_802C1078[8][1] - field_800EECD8[8][1];
        dz = field_802C1078[8][2] - field_800EECD8[8][2];
        distance = (u32)dx * dx + (u32)dy * dy + (u32)dz * dz;
        if (distance < 0x300000 && sqrt_unsigned_via_float(distance) < attack_radius + body_radius)
            contact = 1;
        for (j = 0; (j < 9) & !contact; j++)
            if (contact_hull_contains_xy(field_802C1078[j], &TH)) {
                contact = 1;
                break;
            }
        for (j = 0; (j < 9) & !contact; j++)
            if (contact_hull_contains_xy(field_800EECD8[j], &BH)) {
                contact = 1;
                break;
            }
        if (!contact) continue;
        if (actor_pair_spans_block(target->actor, CURRENT->actor)) return 0x4000;
        if (PLAYER->action == 0x1A && target->actor->kind == 10 && (target->actor->flags & 0x2000))
            continue;
        if (target->action == 0x610 && PLAYER->action == 0x1E) continue;
        if (target->actor->kind == 12 && PLAYER->action == 0x1E) {
            COLD_EFFECT(5);
            TARGET_DELAY_SLOT_AT(int, child, 0x688) = -0x3C00;
            continue;
        }
        if (target->action == 0x50B && PLAYER->action == 0x215) continue;
        if (query == 1) return 0x8000;
        if (source->tag == 0x700) {
            field_802E83D8 = target->actor->x;
            field_802C1BA0 = target->actor->y;
        }
        actor_set_input_map(CURRENT->opponent_actor, (int)input_map_empty);
        PLAYER->opponent_actor = target->actor;
        PLAYER->opponent = target;
        target->opponent_actor = PLAYER->actor;
        target->opponent = PLAYER;
        target->incoming_action = CURRENT->action;
        if ((u16)strike_test_action_block(target, &variant, hit->flags) == 0x8000) {
            damage = hit->damage & 255;
            strike_was_blocked = 1;
            if (target->type == i + 0x50) {
                if ((int)source->velocity_x > 0)
                    field_802E83D8 = (u32)firstPoint.p.x << 8;
                else
                    field_802E83D8 = (u32)lastPoint.p.x << 8;
                target->health--;
            } else {
                if ((target->actor->kind == 10) | (target->actor->kind == 8)) {
                    actor_disable_blending();
                    actor_show();
                }
                install_action(target, field_800A1290[hit->reaction & 255]);
                controller_apply_damage(target, &damage);
                award_scaled_experience(target, hit->xp & 255);
            }
            hits++;
        } else {
            damage = hit->damage >> 8;
            if (target->actor->kind == 29 && source->tag == 0x700 &&
                ((target->action != 0x21) & (target->action != 0x610)) &&
                (((int)source->velocity_x > 0 && target->actor->render & 16) ||
                 ((int)source->velocity_x < 0 && !(target->actor->render & 16))))
                goto skip_reaction;
            if (!(target->actor->kind == 8 && target->action == 0x117) &&
                !(target->actor->kind == 12 && source->tag == 0x700) &&
                !(target->actor->kind == 29 && target->actor->tag == 0x40)) {
                actor_install_reaction((int)field_800A1190[hit->reaction >> 8], target);
                controller_apply_damage(target, &damage);
                award_scaled_experience(target, hit->xp >> 8);
            }
skip_reaction:
            if (target->actor->kind == 12 && source->tag == 0x700) {
                COLD_EFFECT(8);
                TARGET_AT(int, child, 0x688) = -0x3C00;
            }
            hits++;
        }
    }
    if (hits) return 0x8000;
    return 0x4000;
}
