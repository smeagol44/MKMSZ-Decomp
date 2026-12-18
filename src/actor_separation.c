#include "action_calls.h"

extern short field_802E83E0;
extern short field_802ECCC8;
extern void func_8004DBC0(Actor *a, Actor *b);
extern void func_8004DBDC(Actor *a);
extern void func_8004DFF0(Actor *a);
extern void func_8004E058(Actor *a, Actor *b);

/* +0x58 supplies the saved motion word. A nonzero +0x6AE suppresses
 * this actor's share of the close-range push. LO uses the signed low half. */
#define MOTION(a) (*(int *)(a)->pad58)
#define LOCKED(c) (*(short *)(c)->pad6AE)
#define ARG(i) (g_current_controller->args[i])
#define LO(i) ((short)ARG(i))

static __inline__ void share_motion(Controller *other, Actor *actor, int speed)
{
    if (other->action == 0x610) {
        ARG(4) = speed;
        ARG(5) = speed;
    } else {
        ARG(4) = speed >> 1;
        ARG(5) = speed >> 1;
    }
    field_802ECCC8++;
    func_8004DBC0(player_actor, actor);
}

void func_8004DBF0(void)
{
    int i, handled;
    int timer;
    short bottom;
    Controller *other;
    Actor *actor;
    int speed;

    for (;;) {
        controller_wait(1);
        if (!g_player_controller || (player_actor->flags & 0x100))
            continue;
        handled = 0;
        if (field_802E83E0)
            field_802E83E0--;
        timer = field_802E83E0;
        for (i = 0; i < 2; i++) {
            /* Save vertical extents before the helper reuses args[4:5]. */
            func_8004DFF0(player_actor);
            ARG(2) = LO(4);
            ARG(3) = (short)(ARG(5) - 43);
            other = controller_find_masked(i + 2, 0xFFFF);
            if (!other)
                continue;
            actor = other->actor;
            if (!actor || (actor->flags & 0x100))
                continue;

            if (timer) {
                ARG(4) = MOTION(g_player_controller->actor);
                ARG(5) = MOTION(actor);
                func_8004DBC0(player_actor, actor);
                continue;
            }
            func_8004DFF0(actor);
            bottom = ARG(5) - 43;
            ARG(5) = bottom;
            if (LO(3) < LO(4) || bottom < LO(2)) {
                func_8004E058(player_actor, actor);
                ARG(4) = MOTION(g_player_controller->actor);
                ARG(5) = MOTION(actor);
                handled++;
                func_8004DBC0(player_actor, actor);
            } else {
                func_8004E058(player_actor, actor);
                /* The helper has replaced args[3] with the horizontal gap. */
                if (LO(3) < 72) {
                    if (actor->x >= player_actor->x) {
                        if (LOCKED(other))
                            ARG(5) = 0;
                        else
                            ARG(5) = 0x10000;
                        if (LOCKED(g_player_controller))
                            ARG(4) = 0;
                        else
                            ARG(4) = -0x10000;
                        func_8004DBC0(player_actor, actor);
                    } else {
                        if (LOCKED(other))
                            ARG(5) = 0;
                        else
                            ARG(5) = -0x10000;
                        if (LOCKED(g_player_controller))
                            ARG(4) = 0;
                        else
                            ARG(4) = 0x10000;
                        func_8004DBC0(player_actor, actor);
                    }
                    handled++;
                    continue;
                }
                speed = MOTION(g_player_controller->actor);
                ARG(4) = speed;
                if (speed && LO(3) < 75) {
                    if (speed >= 0) {
                        if (player_actor->x < actor->x) {
                            if (MOTION(actor) < 0) {
                                actor->field14 = 0;
                                player_actor->field14 = 0;
                                handled++;
                                continue;
                            }
                            share_motion(other, actor, speed);
                            handled++;
                            continue;
                        }
                    } else {
                        if (actor->x < player_actor->x) {
                            if (MOTION(actor) > 0) {
                                actor->field14 = 0;
                                player_actor->field14 = 0;
                                handled++;
                                continue;
                            }
                            share_motion(other, actor, speed);
                            handled++;
                            continue;
                        }
                    }
                }
            }
            /* Intentional fallthrough on disjoint vertical extents. The
             * second write applies only to the other actor. */
            ARG(5) = MOTION(actor);
            if (!handled)
                func_8004DBC0(player_actor, actor);
            else
                func_8004DBDC(actor);
        }
    }
}

/* Subtract pixel positions after shifting each coordinate. */
#define PIXEL_DELTA(x, y) (((x) >> 8) - ((y) >> 8))
#define PIXEL_GAP(x, y) \
    ((short)(PIXEL_DELTA(x, y) < 0 ? PIXEL_DELTA(y, x) : PIXEL_DELTA(x, y)))

void func_8004E058(Actor *a, Actor *b)
{
    ARG(2) = PIXEL_GAP(a->y, b->y);
    ARG(3) = PIXEL_GAP(a->x, b->x);
}
