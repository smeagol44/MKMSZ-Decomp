#include "action_calls.h"

extern short separation_pause;
extern short field_802ECCC8;
extern void actor_apply_pair_velocity(Actor *a, Actor *b);
extern void actor_apply_second_velocity(Actor *a);
extern void actor_store_vertical_extents(Actor *a);
extern void actor_store_pixel_gaps(Actor *a, Actor *b);

/* +0x58 supplies the saved motion word. A nonzero +0x6AE suppresses
 * this actor's share of the close-range push. LO uses the signed low half. */
#define MOTION(a) ((int)(a)->saved_velocity_x)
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
    actor_apply_pair_velocity(player_actor, actor);
}

void actor_separation_process(void)
{
    int class_index, handled;
    int separation_delay;
    short bottom;
    Controller *other;
    Actor *actor;
    int speed;

    for (;;) {
        controller_wait(1);
        if (!g_player_controller || (player_actor->flags & 0x100))
            continue;
        handled = 0;
        if (separation_pause)
            separation_pause--;
        separation_delay = separation_pause;
        for (class_index = 0; class_index < 2; class_index++) {
            /* Save vertical extents before the helper reuses args[4:5]. */
            actor_store_vertical_extents(player_actor);
            ARG(2) = LO(4);
            ARG(3) = (short)(ARG(5) - 43);
            other = controller_find_masked(class_index + 2, 0xFFFF);
            if (!other)
                continue;
            actor = other->actor;
            if (!actor || (actor->flags & 0x100))
                continue;

            if (separation_delay) {
                ARG(4) = MOTION(g_player_controller->actor);
                ARG(5) = MOTION(actor);
                actor_apply_pair_velocity(player_actor, actor);
                continue;
            }
            actor_store_vertical_extents(actor);
            bottom = ARG(5) - 43;
            ARG(5) = bottom;
            if (LO(3) < LO(4) || bottom < LO(2)) {
                actor_store_pixel_gaps(player_actor, actor);
                ARG(4) = MOTION(g_player_controller->actor);
                ARG(5) = MOTION(actor);
                handled++;
                actor_apply_pair_velocity(player_actor, actor);
            } else {
                actor_store_pixel_gaps(player_actor, actor);
                /* The helper has replaced args[3] with the horizontal gap. */
                if (LO(3) < 72) {
                    if (actor->x >= player_actor->x) {
                        if (other->side_contact)
                            ARG(5) = 0;
                        else
                            ARG(5) = 0x10000;
                        if (g_player_controller->side_contact)
                            ARG(4) = 0;
                        else
                            ARG(4) = -0x10000;
                        actor_apply_pair_velocity(player_actor, actor);
                    } else {
                        if (other->side_contact)
                            ARG(5) = 0;
                        else
                            ARG(5) = -0x10000;
                        if (g_player_controller->side_contact)
                            ARG(4) = 0;
                        else
                            ARG(4) = 0x10000;
                        actor_apply_pair_velocity(player_actor, actor);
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
                                actor->velocity_x = 0;
                                player_actor->velocity_x = 0;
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
                                actor->velocity_x = 0;
                                player_actor->velocity_x = 0;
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
                actor_apply_pair_velocity(player_actor, actor);
            else
                actor_apply_second_velocity(actor);
        }
    }
}

/* Subtract pixel positions after shifting each coordinate. */
#define PIXEL_DELTA(x, y) (((x) >> 8) - ((y) >> 8))
#define PIXEL_GAP(x, y) \
    ((short)(PIXEL_DELTA(x, y) < 0 ? PIXEL_DELTA(y, x) : PIXEL_DELTA(x, y)))

void actor_store_pixel_gaps(Actor *a, Actor *b)
{
    ARG(2) = PIXEL_GAP(a->y, b->y);
    ARG(3) = PIXEL_GAP(a->x, b->x);
}
