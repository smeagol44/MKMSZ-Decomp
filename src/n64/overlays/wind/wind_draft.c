#include "action_calls.h"
#include "scene_trigger.h"
#include "triples.h"
#include "target_access.h"

/* The sound process in wind_wp_802ee2f0.c opens row 29, then row 30. */
#define PULL scene_trigger[29]
#define TEAR scene_trigger[30]
#define SELF g_current_controller

extern Trigger *scene_trigger;
extern u16 field_802F6624[3]; /* controller types 1, 2 and 3 */
extern ParticleEmitter field_802F62A4;
extern int field_802F62E8, field_802F62F0; /* the same emitter's threshold and x */
extern short field_802F6888;
extern int view_offset, field_802C0FF0;
extern int trigger_contains_actor(Actor *, int *);
extern int actor_top_fixed(Actor *), actor_bottom_fixed(Actor *);
extern signed char sfx_pan_at_fixed_x(int);
extern void sfx_play_panned(int, int, int);
extern void controller_remove_with_actor(Controller *);
extern void wind_player_torn_apart(void);

void wind_pull_and_tear_actors(void)
{
    Controller *c;
    int i, distance, pull;

    for (;;) {
        if (!PULL.active || !TEAR.active) {
            controller_wait(30);
            continue;
        }
        PULL.field38 += 0x800;
        if (PULL.field38 > 0xA0000)
            PULL.field38 = 0xA0000;
        for (i = 0; i < 3; i++) {
            c = controller_find_masked(field_802F6624[i], 0xFFFF);
            if (c && trigger_contains_actor(c->actor, (int *)&PULL)) {
                field_802F62A4.threshold = 7;
                field_802F62A4.y = PULL.y - 200;
                field_802F62A4.z = 0;
                pull = PULL.width;
                pull <<= 8;
                /* The containment test includes the right edge, where this
                 * is zero. Stock then executes break 7. */
                distance = PULL.x + (PULL.width >> 1) - (c->actor->x >> 8);
                pull = pull / distance * PULL.field38;
                pull >>= 8;
                c->actor->x += (pull >> 7) + (pull >> 8);
            }
        }
        if (!field_802F6888) {
            field_802F62E8 = 0;
        } else {
            field_802F62E8 = 7;
            field_802F62F0 = -view_offset - 320;
        }
        for (i = 0; i < 3; i++) {
            c = controller_find_masked(field_802F6624[i], 0xFFFF);
            if (c && trigger_contains_actor(c->actor, (int *)&TEAR)) {
                c->actor->layer = field_802C0FF0 + 1;
                SELF->args[2] = c->actor->z;
                SELF->args[3] = 32;
                SELF->arg0 = actor_left_fixed(c->actor);
                SELF->records = (struct Pickup *)actor_right_fixed(c->actor);
                SELF->args[0] = actor_top_fixed(c->actor);
                SELF->args[1] = actor_bottom_fixed(c->actor);
                TARGET_AT(Actor *, controller_clone_alloc(0x15, spawn_contact_burst), 0x6E0) = c->actor;
                sfx_play_panned(20, 0, sfx_pan_at_fixed_x(c->actor->x));
                sfx_play_panned(35, 0, sfx_pan_at_fixed_x(c->actor->x));
                if (c->type != 1) {
                    controller_remove_with_actor(c);
                } else {
                    install_action(c, wind_player_torn_apart);
                    TEAR.active = 0;
                }
            }
        }
        controller_wait(2);
    }
}
