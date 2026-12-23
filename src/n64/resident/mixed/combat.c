#include "contact_bounds.h"

extern void func_80032CD4(Controller *, int, int);
extern u16 field_800EED78, field_8009FA90[], field_802E6E58, field_802909A4;
extern short field_800EEC20, field_8009FACC[];
extern void player_create_controller(void), actor_apply_normal_palette(void);
extern u16 field_800C0938;
extern int random_spread(int);

void actor_install_reaction(int value, Controller *c)
{
    u16 id = c->actor->kind;
    if ((id == 10) | (id == 8)) {
        c->actor->flags &= ~0x2000;
        c->actor->flags &= ~0x20;
    }
    func_80032CD4(c, value, value);
    c->control_flags |= 4;
}

void contact_inset_horizontal(ContactPointYX *left, ContactPointYX *right, short width, u32 flags)
{
    if (flags & STRIKE_INSET_X) {
        /* Keep each signed shift. A single multiply by 3/16 rounds differently. */
        int step = ((width >> 2) + (width >> 3)) >> 1;
        left->x += step;
        right->x -= step;
    }
}

void stage_create_player(void)
{
    field_802E6E58 = field_8009FA90[field_800EED78];
    player_create_controller();
    actor_apply_normal_palette();
}

void fighter_set_start_x(Actor *actor)
{
    u16 x = field_802909A4;
    int offset = 86;
    if (player_actor != actor) {
        x += 319;
        offset = -86;
    }
    /* Store only the high half of x in the target big-endian layout. */
    *(u16 *)&actor->x = x + offset;
}

void fighter_place_on_floor(void)
{
    Actor *a = g_current_controller->actor;
    a->y = (field_800EEC20 - field_8009FACC[a->kind]) * 256;
}

int animation_token_spawn_actor(byte *base)
{
    actor_from_selector((u32 *)(*(u32 *)g_current_controller->stream + (u32)base), 0, base, 1);
    return 0;
}

int strike_test_action_block(Controller *target, short *variant, u16 flags)
{
    /* 8002DD38 passes the same strike flags as the input block test.
     * This direction considers the target action regardless of those flags. */
    (void)flags;
    *variant = 0;
    if (!field_800C0938 && target != g_player_controller) {
        if (target->action == 0x700) return 0x8000;
        if (target->action == 0x701) {
            *variant = 1;
            return 0x8000;
        }
    }
    return 0x4000;
}

#include "triples.h"

void particle_set_acceleration(ParticleNode *out, ParticleEmitter *spec)
{
    if (spec->mode[0] < 0) out->acceleration[0] = random_spread(spec->values[0]);
    else out->acceleration[0] = spec->values[0];
    if (spec->mode[1] < 0) out->acceleration[1] = random_spread(spec->values[1]);
    else out->acceleration[1] = spec->values[1];
    if (spec->mode[2] < 0) out->acceleration[2] = random_spread(spec->values[2]);
    else out->acceleration[2] = spec->values[2];
}
