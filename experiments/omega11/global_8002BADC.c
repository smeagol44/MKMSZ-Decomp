/* Excluded comparison draft. This is a model of the two branches of
 * 8002BADC. Field meanings, geometry and ABI remain under review.
 * In particular neither COLD_EFFECT allocation is proved non-null. */
#include "action_calls.h"
#include "matrix_ops.h"

typedef struct {
    short x, y, width, height;
    u16 reaction, damage, flags, xp;
} Strike;
typedef struct {
    int y, x;
} Point;
typedef struct {
    short normal[6][4];
    int point[6][4];
} Hull;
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
extern int func_8002E1FC(Controller *, u16 *), func_80034888(short *, int),
    func_80034964(Controller *, short *);
extern void emit_particles_at_snapshot(void), func_8004E3F0(void);
extern int func_80066A84(short *), func_8006C370(short *), func_802F1B00(short *);
extern void normal_from_three_points(int *, int *, int *, short *);
extern int sqrt_unsigned_via_float(unsigned int);
extern int stage_id;
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern void actor_clear_20(void), actor_clear_2000(void);
extern void func_8002E2C0(Point *, Point *, short, u16);
extern int func_80034F80(int *, Hull *);
extern Transform field_800B8CC0;
extern int field_802E71E8[3], field_802C1758[3];
extern Corner field_802E7278[2], field_80111DD0[2];
extern Corner field_800C2408[8], field_8010BCA8[8];
extern Vertex field_800EEC30[9], field_800C1270[9], field_802C1078[9], field_800EECD8[9];
extern Hull field_80111F08, field_802C16C8;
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
#define ROTATE(c, v, i) transform_current_point((c)[i], (v)[i], &scratch)
#define VOLUME(actor, c, v, h, span, r)                                                                \
    MATRIX.x = (actor)->x >> 8;                                                                        \
    MATRIX.y = ((actor)->y >> 8) - 216;                                                                \
    MATRIX.z = (actor)->z >> 8;                                                                        \
    angles[0] = angles[2] = 0;                                                                         \
    angles[1] = -(actor)->fieldAE;                                                                     \
    transform_rotation_xyz(angles, &MATRIX);                                                           \
    transform_install_rotation(&MATRIX);                                                               \
    transform_install_translation(&MATRIX);                                                            \
    r = span##Left - span##Right;                                                                      \
    if (r < 0) r = span##Right - span##Left;                                                           \
    r >>= 1;                                                                                           \
    (c)[0][0] = span##Left * 2;                                                                        \
    (c)[3][0] = span##Left * 2;                                                                        \
    (c)[4][0] = span##Left * 2;                                                                        \
    (c)[7][0] = span##Left * 2;                                                                        \
    (c)[1][0] = span##Right * 2;                                                                       \
    (c)[2][0] = span##Right * 2;                                                                       \
    (c)[5][0] = span##Right * 2;                                                                       \
    (c)[6][0] = span##Right * 2;                                                                       \
    (c)[0][1] = span##Top * 2;                                                                         \
    (c)[1][1] = span##Top * 2;                                                                         \
    (c)[4][1] = span##Top * 2;                                                                         \
    (c)[5][1] = span##Top * 2;                                                                         \
    (c)[2][1] = span##Bottom * 2;                                                                      \
    (c)[3][1] = span##Bottom * 2;                                                                      \
    (c)[6][1] = span##Bottom * 2;                                                                      \
    (c)[7][1] = span##Bottom * 2;                                                                      \
    (c)[0][2] = -r;                                                                                    \
    (c)[1][2] = -r;                                                                                    \
    (c)[2][2] = -r;                                                                                    \
    (c)[3][2] = -r;                                                                                    \
    (c)[4][2] = r;                                                                                     \
    (c)[5][2] = r;                                                                                     \
    (c)[6][2] = r;                                                                                     \
    (c)[7][2] = r;                                                                                     \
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
#define BOUNDS(target, adjust)                                                                         \
    first.y = actor_top_pixels((target)->actor);                                                       \
    if (adjust) first.y += 108 - (target)->actor->fieldD8;                                             \
    last.y = actor_bottom_pixels((target)->actor);                                                     \
    if (adjust) last.y += 108 - (target)->actor->fieldD8;                                              \
    first.x = actor_left_pixels((target)->actor);                                                      \
    last.x = actor_right_pixels((target)->actor);                                                      \
    width = last.x - first.x;                                                                          \
    if (width < 0) width = first.x - last.x;                                                           \
    if (adjust && (target)->actor->field78 == 0) width *= 2;                                           \
    func_8002E2C0(&first, &last, width, hit->flags);                                                   \
    BODY_CENTER[0] = (target)->actor->x >> 8;                                                          \
    BODY_CENTER[1] = (target)->actor->y >> 8;                                                          \
    BODY_CENTER[2] = (target)->actor->z >> 8;                                                          \
    BODY[0][0] = first.x - BODY_CENTER[0];                                                             \
    BODY[0][1] = first.y - BODY_CENTER[1];                                                             \
    BODY[0][2] = 0;                                                                                    \
    BODY[1][0] = last.x - BODY_CENTER[0];                                                              \
    BODY[1][1] = last.y - BODY_CENTER[1];                                                              \
    BODY[1][2] = 0;                                                                                    \
    bodyLeft = BODY[0][0];                                                                             \
    bodyRight = BODY[1][0];                                                                            \
    bodyTop = BODY[0][1];                                                                              \
    bodyBottom = BODY[1][1];                                                                           \
    BLOW_CENTER[0] = source->x >> 8;                                                                   \
    BLOW_CENTER[1] = source->y >> 8;                                                                   \
    BLOW_CENTER[2] = source->z >> 8;                                                                   \
    if (source->render & 16)                                                                           \
        BLOW[0][0] = -hit->x * 90 / 100;                                                               \
    else                                                                                               \
        BLOW[0][0] = (hit->x - hit->width) * 90 / 100;                                                 \
    BLOW[0][1] = hit->y * 94 / 100;                                                                    \
    BLOW[0][2] = 0;                                                                                    \
    BLOW[1][0] = BLOW[0][0] + hit->width * 90 / 100;                                                   \
    BLOW[1][1] = BLOW[0][1] + hit->height * 94 / 100;                                                  \
    BLOW[1][2] = 0;                                                                                    \
    blowLeft = BLOW[0][0];                                                                             \
    blowRight = BLOW[1][0];                                                                            \
    blowTop = BLOW[0][1];                                                                              \
    blowBottom = BLOW[1][1]
#define GEOMETRY(target, adjust, attack, defense)                                                      \
    BOUNDS(target, adjust);                                                                            \
    VOLUME(source, field_800C2408, attack, BH, blow, attack_radius);                                   \
    VOLUME((target)->actor, field_8010BCA8, defense, TH, body, body_radius);                           \
    CENTER(attack, 0);                                                                                 \
    CENTER(attack, 1);                                                                                 \
    CENTER(attack, 2);                                                                                 \
    CENTER(defense, 0);                                                                                \
    CENTER(defense, 1);                                                                                \
    CENTER(defense, 2)
#define COLD_EFFECT(count)                                                                             \
    field_8010BCE8 = 0x145;                                                                            \
    child = controller_clone_alloc(0x28, emit_particles_at_snapshot);                                  \
    child->field680 = count;                                                                           \
    child->field684 = target;                                                                          \
    *(int *)child->pad688 = -0x3C00

int func_8002BADC(Strike *hit, u16 query)
{
    byte unused[8]; /* trial frame gap, original locals not established */
    short angles[4];
    Point first, last;
    int scratch;
    int bodyLeft, bodyRight, bodyTop, bodyBottom;
    int blowLeft, blowRight, blowTop, blowBottom;
    short variant;
    u16 damage;
    int i, j, width;
    int attack_radius, body_radius;
    int contact;
    u16 hits;
    Actor *source;
    Controller *target, *child;
    int dx, dy, dz;
    u32 distance;
    source = CURRENT->actor;
    if (((u32)hit >> 28) != 8) return 0x4000;
    if (!PLAYER) return 8;
    hits = 0;
    if ((CURRENT->type != 1) & (CURRENT->type != 0x700)) {
        field_802ECD88 = 0;
        if (PLAYER->actor->flags & 0x100) return 0x4000;
        GEOMETRY(PLAYER, 0, field_800EEC30, field_800C1270);
        contact = 0;
        for (i = 0; i < 9; i++)
            if (func_80034F80(field_800EEC30[i], &TH)) {
                contact = 1;
                break;
            }
        for (i = 0; i < 9; i++)
            if (func_80034F80(field_800C1270[i], &BH)) {
                contact = 1;
                break;
            }
        if (!contact) return 0x4000;
        if (hit->reaction == 6 && PLAYER->action == 0x302) return 0x4000;
        if (actor_pair_spans_block(PLAYER->actor, CURRENT->actor)) return 0x4000;
        if (query == 1) return 0x8000;
        actor_set_input_map(PLAYER->actor, (int)field_8009F988);
        CURRENT->field6BC |= 2;
        PLAYER->field63C = CURRENT->actor;
        PLAYER->field640 = CURRENT;
        CURRENT->field640 = PLAYER;
        CURRENT->field63C = PLAYER->actor;
        PLAYER->field6C4 = CURRENT->action;
        if ((u16)func_80034888(&variant, hit->flags) == 0x8000) {
            field_802ECD88 = 1;
            damage = hit->damage & 255;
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
    if (field_8009A8D8 && func_80066A84((short *)hit) == 0x8000) return 0x8000;
    if (field_8009A8DC && func_8006C370((short *)hit) == 0x8000) return 0x8000;
    if (field_802C0C80 && func_802F1B00((short *)hit) == 0x8000) return 0x8000;
    for (i = 0; i < 3; i++) {
        target = controller_find_masked(i + 2, 0xFFFF);
        if (!target && stage_id == 3 && i < 3 && hit == field_800AF340[player_actor->field78][19])
            target = controller_find_masked(i + 0x50, 0xFFFF);
        if (!target || target->action == 0x502 || !target->field654 || target->action == 0x619)
            continue;
        field_802ECD88 = 0;
        if (target->actor->flags & 0x100) continue;
        if (player_actor->render & 16 ? player_actor->x < target->actor->x
                                      : target->actor->x < player_actor->x)
            continue;
        GEOMETRY(target, 1, field_802C1078, field_800EECD8);
        contact = 0;
        dx = field_802C1078[8][0] - field_800EECD8[8][0];
        dy = field_802C1078[8][1] - field_800EECD8[8][1];
        dz = field_802C1078[8][2] - field_800EECD8[8][2];
        distance = (u32)dx * dx + (u32)dy * dy + (u32)dz * dz;
        if (distance < 0x300000 && sqrt_unsigned_via_float(distance) < attack_radius + body_radius)
            contact = 1;
        for (j = 0; (j < 9) & !contact; j++)
            if (func_80034F80(field_802C1078[j], &TH)) {
                contact = 1;
                break;
            }
        for (j = 0; (j < 9) & !contact; j++)
            if (func_80034F80(field_800EECD8[j], &BH)) {
                contact = 1;
                break;
            }
        if (!contact) continue;
        if (actor_pair_spans_block(target->actor, CURRENT->actor)) return 0x4000;
        if (PLAYER->action == 0x1A && target->actor->field78 == 10 && (target->actor->flags & 0x2000))
            continue;
        if (target->action == 0x610 && PLAYER->action == 0x1E) continue;
        if (target->actor->field78 == 12 && PLAYER->action == 0x1E) {
            COLD_EFFECT(5);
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
        target->field640 = PLAYER;
        target->field63C = PLAYER->actor;
        target->field6C4 = CURRENT->action;
        if ((u16)func_80034964(target, &variant) == 0x8000) {
            field_802ECD88 = 1;
            damage = hit->damage & 255;
            if (target->type == i + 0x50) {
                field_802E83D8 = (u32)((int)source->field14 > 0 ? first.x : last.x) << 8;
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
            if (!(target->actor->field78 == 29 && source->tag == 0x700 &&
                  ((target->action != 0x21) & (target->action != 0x610)) &&
                  (((int)source->field14 > 0 && target->actor->render & 16) ||
                   ((int)source->field14 < 0 && !(target->actor->render & 16)))) &&
                !(target->actor->field78 == 8 && target->action == 0x117) &&
                !(target->actor->field78 == 12 && source->tag == 0x700) &&
                !(target->actor->field78 == 29 && target->actor->tag == 0x40)) {
                actor_install_reaction((int)field_800A1190[hit->reaction >> 8], target);
                func_8002E1FC(target, &damage);
                award_scaled_experience(target, hit->xp >> 8);
            }
            if (target->actor->field78 == 12 && source->tag == 0x700) {
                COLD_EFFECT(8);
            }
            hits++;
        }
    }
    return hits ? 0x8000 : 0x4000;
}
