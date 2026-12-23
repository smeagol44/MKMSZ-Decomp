#include "actors.h"
extern int front_layer;
extern void actor_align_animation_helper(Actor *, Actor *);
Actor *projectile_stage_actor(Actor *a, int arg1, int arg2, Controller *owner)
{
    Controller *g = g_current_controller;
    Actor *prev = g->actor;
    Actor *old;
    g->args[6] = (u32)prev;
    g->actor->owner = owner;
    g->actor = a;
    old = prev;
    old->kind = a->kind;
    g->attachment = old;
    old->layer = front_layer + 1;
    if (a->tag == 1) old->tag = 0x700; else old->tag = 0x800;
    actor_align_animation_helper(a, old);
    g_current_controller->args[6] = (u32)old;
    return old;
}
