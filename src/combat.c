#include "actors.h"

extern void func_80032CD4(Controller *, int, int);
extern u16 field_800EED78, field_8009FA90[], field_802E6E58, field_802909A4;
extern short field_800EEC20, field_8009FACC[];
extern void player_create_controller(void), func_80034658(void);
extern u16 field_800C0938;
extern int func_80015FD8(int);

void actor_install_reaction(int value, Controller *c)
{
    u16 id = c->actor->field78;
    if ((id == 10) | (id == 8)) {
        c->actor->flags &= ~0x2000;
        c->actor->flags &= ~0x20;
    }
    func_80032CD4(c, value, value);
    c->field6BE |= 4;
}

typedef struct { u32 field0, field4; } PairView;

void func_8002E2C0(PairView *a, PairView *b, short delta, u32 flags)
{
    if (flags & 1) {
        int step = ((delta >> 2) + (delta >> 3)) >> 1;
        a->field4 += step;
        b->field4 -= step;
    }
}

void func_8002EC78(void)
{
    field_802E6E58 = field_8009FA90[field_800EED78];
    player_create_controller();
    func_80034658();
}

void func_8002FE20(Actor *actor)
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

void func_8002FF18(void)
{
    Actor *a = g_current_controller->actor;
    a->y = (field_800EEC20 - field_8009FACC[a->field78]) * 256;
}

int func_80034510(byte *base)
{
    actor_from_selector((u32 *)(*(u32 *)g_current_controller->stream + (u32)base), 0, base, 1);
    return 0;
}

int func_80034964(Controller *c, short *variant)
{
    *variant = 0;
    if (!field_800C0938 && c != g_player_controller) {
        if (c->action == 0x700) return 0x8000;
        if (c->action == 0x701) {
            *variant = 1;
            return 0x8000;
        }
    }
    return 0x4000;
}

#include "triples.h"

void particle_set_acceleration(ParticleNode *out, ParticleEmitter *spec)
{
    if (spec->mode[0] < 0) out->acceleration[0] = func_80015FD8(spec->values[0]);
    else out->acceleration[0] = spec->values[0];
    if (spec->mode[1] < 0) out->acceleration[1] = func_80015FD8(spec->values[1]);
    else out->acceleration[1] = spec->values[1];
    if (spec->mode[2] < 0) out->acceleration[2] = func_80015FD8(spec->values[2]);
    else out->acceleration[2] = spec->values[2];
}
