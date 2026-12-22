#include "actors.h"
extern int field_802C0FF0;
extern void actor_align_animation_helper(Actor *, Actor *);
Actor *projectile_stage_actor(Actor *a, int arg1, int arg2, Controller *owner)
{
    Controller *g = g_current_controller;
    Actor *prev = g->actor;
    Actor *old;
    g->args[6] = (u32)prev;
    g->actor->field4 = owner;
    g->actor = a;
    old = prev;
    old->field78 = a->field78;
    g->field648 = old;
    old->layer = field_802C0FF0 + 1;
    if (a->tag == 1) old->tag = 0x700; else old->tag = 0x800;
    actor_align_animation_helper(a, old);
    g_current_controller->args[6] = (u32)old;
    return old;
}
