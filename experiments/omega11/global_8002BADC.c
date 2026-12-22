/* Excluded comparison draft. This is a model of the two branches of
 * 8002BADC. Field meanings, geometry and caller contracts remain under
 * review. The two COLD_EFFECT requests can yield zero. Model the guest
 * store attempts, including the first path's final branch delay slot.
 * See docs/campaigns/omega/14/omega14-collision.md for differential checks and limits. */
#include "action_calls.h"
#include "matrix_ops.h"
#include "target_access.h"
#include "contact_bounds.h"

typedef struct {
    short x, y, width, height;
    u16 reaction, damage, flags, xp;
} Strike;
typedef struct {
    int y, x;
} Point;
/* On this big-endian target halves[3] is the low half of x. */
typedef union {
    Point p;
    ContactPointYX fields;
    u16 halves[4];
} BoundsPoint;
/* Force a two-word local for GCC 2.7.2. Only the point member is used. */
typedef union {
    Point p;
    long long pair;
} LocalPoint;
typedef short Corner[4];
typedef int Vertex[4];

extern int actor_bottom_pixels(Actor *), actor_left_pixels(Actor *), actor_top_pixels(Actor *);
extern int actor_right_pixels(Actor *), actor_pair_spans_block(Actor *, Actor *);
extern void award_scaled_experience(Controller *, u16);
extern int field_8009A8D8, field_8009A8DC;
extern byte field_8009F988[];
extern short field_8010BCE8;
extern byte field_802C0C80;
extern int field_802E83D8, field_802C1BA0;
extern u16 field_802ECD88;
extern int func_8002E1FC(Controller *, u16 *);
extern void emit_particles_at_snapshot(void), func_8004E3F0(void);
/* Only the Bridge member of this overlay address has been reviewed. */
extern int overlay_target_802F1B00(short *);
extern void normal_from_three_points(int *, int *, int *, short *);
extern int sqrt_unsigned_via_float(unsigned int);
extern int stage_id;
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern void actor_clear_20(void), actor_clear_2000(void);
extern Transform field_800B8CC0;
extern int field_802E71E8[3], field_802C1758[3];
extern Corner field_802E7278[2], field_80111DD0[2];
extern Corner field_800C2408[8], field_8010BCA8[8];
extern Vertex field_800EEC30[9], field_800C1270[9];
/* Slot 9 models the three translation stores after the eight corners
 * and their mean. The fourth word has no established role here. */
extern Vertex field_802C1078[10], field_800EECD8[10];
extern ContactHull field_80111F08, field_802C16C8;
extern Controller *field_802909B4;
extern Process field_800A1190[], field_800A1290[];
extern Strike **field_800AF340[];
#define CURRENT g_current_controller
#define PLAYER g_player_controller
#define BODY field_802E7278
#define BLOW field_80111DD0
#define MATRIX field_800B8CC0
#define BODY_CENTER field_802E71E8
#define BLOW_CENTER field_802C1758
#define BH field_80111F08
#define TH field_802C16C8

#define FACE(v, h, i, a, b, c)                                                                         \
    normal_from_three_points((v)[a], (v)[b], (v)[c], (h).normal[i]);                                   \
    (h).point[i][0] = (v)[a][0];                                                                       \
    (h).point[i][1] = (v)[a][1];                                                                       \
    (h).point[i][2] = (v)[a][2]
/* Empty input constraints below influence live ranges and reloads.
 * They consume initialized C values and emit no instructions. GCC 2.7.2
 * reloads both spilled Y values for unsigned doubling by shift. */
#define ROTATE(c, v, i, publish)                                                                       \
    transform_current_point((c)[i], (v)[i], (publish) ? scratch_ptr : &scratch)
#define VOLUME(actor, c, v, h, span, r, publish, finish)                                               \
    MATRIX.x = (actor)->x >> 8;                                                                        \
    MATRIX.y = ((actor)->y >> 8) - 216;                                                                \
    MATRIX.z = (actor)->z >> 8;                                                                        \
    angles[0] = angles[2] = 0;                                                                         \
    angles[1] = -(actor)->fieldAE;                                                                     \
    transform_rotation_xyz(angles, &MATRIX);                                                           \
    transform_install_rotation(&MATRIX);                                                               \
    transform_install_translation(&MATRIX);                                                            \
    if (!(publish)) __asm__("" : : "r"(span##Hi.p.y));                                                 \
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
    ROTATE(c, v, 0, publish);                                                                          \
    ROTATE(c, v, 1, publish);                                                                          \
    ROTATE(c, v, 2, publish);                                                                          \
    ROTATE(c, v, 3, publish);                                                                          \
    finish(c, v, h, publish)
#define REGULAR_FACES(c, v, h, publish)                                                                \
    ROTATE(c, v, 4, publish);                                                                          \
    ROTATE(c, v, 5, publish);                                                                          \
    ROTATE(c, v, 6, publish);                                                                          \
    ROTATE(c, v, 7, publish);                                                                          \
    FACE(v, h, 0, 0, 1, 2);                                                                            \
    FACE(v, h, 1, 1, 5, 6);                                                                            \
    FACE(v, h, 2, 4, 0, 3);                                                                            \
    FACE(v, h, 3, 5, 4, 7);                                                                            \
    FACE(v, h, 4, 4, 5, 0);                                                                            \
    FACE(v, h, 5, 3, 2, 6)
/* In the attack path use the saved pointers as inputs to the normals.
 * The anchor copies still come from the fixed vertex array. The tied
 * input keeps the initialized hull pointer in s0 for all six calls. */
#define KEEP_VERTEX(c, v, n)                                                                           \
    vert##n = (v)[n];                                                                                  \
    transform_current_point((c)[n], vert##n, scratch_ptr)
#define STRIKE_FACE(v, h, i, k, a, b, c)                                                               \
    normal_from_three_points(a, b, c, hull->normal[i]);                                                \
    (h).point[i][0] = (v)[k][0];                                                                       \
    (h).point[i][1] = (v)[k][1];                                                                       \
    (h).point[i][2] = (v)[k][2]
#define STRIKE_FACES(c, v, h, publish)                                                                 \
    KEEP_VERTEX(c, v, 4);                                                                              \
    KEEP_VERTEX(c, v, 5);                                                                              \
    KEEP_VERTEX(c, v, 6);                                                                              \
    KEEP_VERTEX(c, v, 7);                                                                              \
    hull = &(h);                                                                                       \
    __asm__("" : "=r"(hull) : "0"(hull));                                                              \
    STRIKE_FACE(v, h, 0, 0, (v)[0], (v)[1], (v)[2]);                                                   \
    STRIKE_FACE(v, h, 1, 1, (v)[1], vert5, vert6);                                                     \
    STRIKE_FACE(v, h, 2, 4, vert4, (v)[0], (v)[3]);                                                    \
    STRIKE_FACE(v, h, 3, 5, vert5, vert4, vert7);                                                      \
    STRIKE_FACE(v, h, 4, 4, vert4, vert5, (v)[0]);                                                     \
    STRIKE_FACE(v, h, 5, 3, (v)[3], (v)[2], vert6)
#define CENTER(v, k)                                                                                   \
    (v)[8][k] = 0;                                                                                     \
    for (j = 0; j < 8; j++)                                                                            \
        (v)[8][k] += (v)[j][k];                                                                        \
    (v)[8][k] >>= 3
#define BOUNDS(target, adjust)                                                                         \
    firstPoint.p.y = actor_top_pixels((target)->actor);                                                \
    if (adjust) firstPoint.p.y += 108 - (target)->actor->fieldD8;                                      \
    lastPoint.p.y = actor_bottom_pixels((target)->actor);                                              \
    if (adjust) lastPoint.p.y += 108 - (target)->actor->fieldD8;                                       \
    firstPoint.p.x = actor_left_pixels((target)->actor);                                               \
    lastPoint.p.x = actor_right_pixels((target)->actor);                                               \
    if (!(adjust)) {                                                                                   \
        width = lastPoint.p.x - firstPoint.p.x >= 0                                                    \
                    ? lastPoint.halves[3] - firstPoint.halves[3]                                       \
                    : firstPoint.halves[3] - lastPoint.halves[3];                                      \
    } else {                                                                                           \
        width = lastPoint.p.x - firstPoint.p.x;                                                        \
        if (width < 0) width = firstPoint.p.x - lastPoint.p.x;                                         \
        if ((target)->actor->field78 == 0) width *= 2;                                                 \
    }                                                                                                  \
    contact_inset_horizontal(&firstPoint.fields, &lastPoint.fields, width, hit->flags);                \
    BODY_CENTER[0] = (target)->actor->x >> 8;                                                          \
    BODY_CENTER[1] = (target)->actor->y >> 8;                                                          \
    BODY_CENTER[2] = (target)->actor->z >> 8;                                                          \
    BODY[0][0] = firstPoint.p.x - BODY_CENTER[0];                                                      \
    BODY[0][1] = firstPoint.p.y - BODY_CENTER[1];                                                      \
    BODY[0][2] = 0;                                                                                    \
    BODY[1][0] = lastPoint.p.x - BODY_CENTER[0];                                                       \
    BODY[1][1] = lastPoint.p.y - BODY_CENTER[1];                                                       \
    BODY[1][2] = 0;                                                                                    \
    bodyLo.p.x = BODY[0][0];                                                                           \
    bodyLo.p.y = BODY[0][1];                                                                           \
    bodyHi.p.x = BODY[1][0];                                                                           \
    bodyHi.p.y = BODY[1][1];                                                                           \
    {                                                                                                  \
        register int x __asm__("$3") = source->x >> 8;                                                 \
        __asm__("" : : "r"(bodyLo.p.x), "r"(bodyHi.p.y) : "memory");                                   \
        BLOW_CENTER[0] = x;                                                                            \
    }                                                                                                  \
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
#define GEOMETRY(target, adjust, attack, defense, finish)                                              \
    BOUNDS(target, adjust);                                                                            \
    VOLUME(source, field_800C2408, attack, BH, blow, attack_radius, adjust, finish);                   \
    VOLUME((target)->actor, field_8010BCA8, defense, TH, body, body_radius, adjust, REGULAR_FACES);    \
    CENTER(attack, 0);                                                                                 \
    CENTER(attack, 1);                                                                                 \
    CENTER(attack, 2);                                                                                 \
    CENTER(defense, 0);                                                                                \
    CENTER(defense, 1);                                                                                \
    CENTER(defense, 2)
#define COLD_EFFECT(count, last_store)                                                                 \
    field_8010BCE8 = 0x145;                                                                            \
    child = controller_clone_alloc(0x28, emit_particles_at_snapshot);                                  \
    TARGET_AT(u32, child, 0x680) = count;                                                              \
    TARGET_AT(Controller *, child, 0x684) = target;                                                    \
    last_store(int, child, 0x688) = -0x3C00

int func_8002BADC(Strike *hit, u16 query)
{
    byte unused[8]; /* trial frame gap, original locals not established */
    short angles[4];
    BoundsPoint firstPoint, lastPoint;
    int scratch;
    /* Only the attack in the three-target loop retains the last four
     * vertex addresses across the normal calls. */
    register ContactHull *hull __asm__("$16");
    register int *vert4 __asm__("$18");
    register int *vert5 __asm__("$17");
    register int *vert6 __asm__("$19");
    register int *vert7 __asm__("$20");
    /* Only the class 1 / 0x700 branch carries this pointer in s6. */
    register int *scratch_ptr __asm__("$22");

    short variant;
    u16 damage;
    int i, j, width;
    int body_radius, attack_radius;
    int extent;
    int contact;
    u16 hits;
    Actor *source;
    Controller *target, *child;
    int dx, dy, dz;
    u32 distance;
    LocalPoint blowLo, blowHi, bodyLo, bodyHi;
    /* The hit pointer spills before CURRENT takes over a0 at entry. */
    register Controller *active __asm__("$4") = CURRENT;

    source = active->actor;
    if (((u32)hit >> 28) != 8) goto miss;
    if (!PLAYER) return 8;
    hits = 0;
    if ((active->type != 1) & (active->type != 0x700)) {
        field_802ECD88 = 0;
        if (PLAYER->actor->flags & 0x100) return 0x4000;
        __asm__("" : : "r"(source) : "memory");
        GEOMETRY(PLAYER, 0, field_800EEC30, field_800C1270, REGULAR_FACES);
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
        actor_set_input_map(PLAYER->actor, (int)field_8009F988);
        CURRENT->field6BC |= 2;
        PLAYER->field63C = CURRENT->actor;
        PLAYER->field640 = CURRENT;
        CURRENT->field63C = PLAYER->actor;
        CURRENT->field640 = PLAYER;
        PLAYER->field6C4 = CURRENT->action;
        if ((u16)strike_test_input_block(&variant, hit->flags) == 0x8000) {
            damage = hit->damage & 255;
            field_802ECD88 = 1;
            if ((short)PLAYER->field654 - damage > 0) {
                PLAYER->saved_entry = field_800A1290[hit->reaction & 255];
                install_action(PLAYER, field_800A1290[hit->reaction & 255]);
                func_8002E1FC(PLAYER, &damage);
                return 0x8000;
            }
        }
        damage = hit->damage >> 8;
        func_8002E1FC(PLAYER, &damage);
        field_802909B4 = CURRENT;
        if (PLAYER->action == 0x30D) {
            PLAYER->saved_entry = func_8004E3F0;
            actor_install_reaction((int)func_8004E3F0, PLAYER);
        } else if (PLAYER->action == 0x30F) {
            PLAYER->saved_entry = func_8004E3F0;
            actor_install_reaction((int)func_8004E3F0, PLAYER);
        } else {
            PLAYER->saved_entry = field_800A1190[hit->reaction >> 8];
            actor_install_reaction((int)field_800A1190[hit->reaction >> 8], PLAYER);
        }
        return 0x8000;
    }
    if (field_8009A8D8 && earth_process_pose_strike((short *)hit) == 0x8000) return 0x8000;
    if (field_8009A8DC && encounter_process_pose_strike((short *)hit) == 0x8000) return 0x8000;
    if (field_802C0C80 && overlay_target_802F1B00((short *)hit) == 0x8000) return 0x8000;
    goto targets;
miss:
    /* Retain the shared early exit beside the overlay returns. */
    __asm__("");
    return 0x4000;
targets:
    scratch_ptr = &scratch;
    for (i = 0; i < 3; i++) {
        target = controller_find_masked(i + 2, 0xFFFF);
        if (!target) {
            if (stage_id != 3) continue;
            if (i >= 3) continue; /* Repeated in the stock stage-3 fallback at 8002CBBC. */
            if (hit != field_800AF340[player_actor->field78][19]) continue;
            target = controller_find_masked(i + 0x50, 0xFFFF);
        }
        if (!target || target->action == 0x502 || !target->field654 || target->action == 0x619)
            continue;
        field_802ECD88 = 0;
        if (target->actor->flags & 0x100) continue;
        if (!(player_actor->render & 16) ? target->actor->x < player_actor->x
                                         : player_actor->x < target->actor->x)
            continue;
        __asm__("" : : "r"(source) : "memory");

        GEOMETRY(target, 1, field_802C1078, field_800EECD8, STRIKE_FACES);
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
        if (PLAYER->action == 0x1A && target->actor->field78 == 10 && (target->actor->flags & 0x2000))
            continue;
        if (target->action == 0x610 && PLAYER->action == 0x1E) continue;
        if (target->actor->field78 == 12 && PLAYER->action == 0x1E) {
            COLD_EFFECT(5, TARGET_DELAY_SLOT_AT);
            continue;
        }
        if (target->action == 0x50B && PLAYER->action == 0x215) continue;
        if (query == 1) return 0x8000;
        if (source->tag == 0x700) {
            field_802E83D8 = target->actor->x;
            field_802C1BA0 = target->actor->y;
        }
        actor_set_input_map(CURRENT->field63C, (int)field_8009F988);
        PLAYER->field63C = target->actor;
        PLAYER->field640 = target;
        target->field63C = PLAYER->actor;
        target->field640 = PLAYER;
        target->field6C4 = CURRENT->action;
        if ((u16)strike_test_action_block(target, &variant, hit->flags) == 0x8000) {
            damage = hit->damage & 255;
            field_802ECD88 = 1;
            if (target->type == i + 0x50) {
                if ((int)source->field14 > 0)
                    field_802E83D8 = (u32)firstPoint.p.x << 8;
                else
                    field_802E83D8 = (u32)lastPoint.p.x << 8;
                target->field654--;
            } else {
                if ((target->actor->field78 == 10) | (target->actor->field78 == 8)) {
                    actor_clear_2000();
                    actor_clear_20();
                }
                install_action(target, field_800A1290[hit->reaction & 255]);
                func_8002E1FC(target, &damage);
                award_scaled_experience(target, hit->xp & 255);
            }
            hits++;
        } else {
            damage = hit->damage >> 8;
            if (target->actor->field78 == 29 && source->tag == 0x700 &&
                ((target->action != 0x21) & (target->action != 0x610)) &&
                (((int)source->field14 > 0 && target->actor->render & 16) ||
                 ((int)source->field14 < 0 && !(target->actor->render & 16))))
                goto skip_reaction;
            if (!(target->actor->field78 == 8 && target->action == 0x117) &&
                !(target->actor->field78 == 12 && source->tag == 0x700) &&
                !(target->actor->field78 == 29 && target->actor->tag == 0x40)) {
                actor_install_reaction((int)field_800A1190[hit->reaction >> 8], target);
                func_8002E1FC(target, &damage);
                award_scaled_experience(target, hit->xp >> 8);
            }
skip_reaction:
            if (target->actor->field78 == 12 && source->tag == 0x700) {
                COLD_EFFECT(8, TARGET_AT);
            }
            hits++;
        }
    }
    /* Match the final high-half nonzero test. */
    if ((u32)hits << 16) return 0x8000;
    return 0x4000;
}
