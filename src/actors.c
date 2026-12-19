#include "actors.h"
extern Actor *free_actors, *actor_802E83DC;
extern void *func_80070710(void *, int, int);
extern void actor_render_descriptor_bind(Actor *, u32 *);
extern byte *func_8002FE54(u16, short);
extern void func_800315FC(Actor *, u16);

Actor *actor_alloc(void)
{
    Actor *a = free_actors;
    if (a) {
        free_actors = a->next;
        func_80070710(a, 0, sizeof(Actor));
        a->field90 = 0xffff;
        a->scale = 0x01000100;
    }
    return a;
}

void actor_copy(Actor *dest, Actor *src)
{
    *dest = *src;
}

void actor_list_insert(Actor *a, Actor **head)
{
    Actor *other;
    for (;;) {
        other = *head;
        if (other) {
            /* Keep both signed layer comparisons inside the loop. */
            __asm__ __volatile__("" ::: "memory");
            if (a->layer > other->layer) break;
            if (a->layer == other->layer && a->y > other->y) break;
        }
        if (!other) break;
        head = &other->next;
    }
    a->next = other;
    *head = a;
}

void actor_list_remove(Actor *a, Actor **head)
{
    Actor *p;
    while (*head) {
        p = *head;
        if (a == p) {
            Actor *next = p->next;
            Actor *old = free_actors;
            free_actors = p;
            *head = next;
            p->next = old;
            break;
        }
        head = &p->next;
    }
}

void actor_remove_tagged(u16 tag, u16 mask, Actor **head)
{
    Actor **parent;
    tag &= mask;
    while (*head) {
        parent = head;
        head = &(*head)->next;
        if (tag == (((Actor *)head)->tag & mask)) {
            Actor *p = (Actor *)head;
            Actor *next = p->next;
            Actor *old = free_actors;
            free_actors = p;
            *parent = next;
            p->next = old;
            head = parent;
        }
    }
}

Actor *actor_prepare(byte *descriptor, int arg, int flag)
{
    Actor *a = actor_alloc();
    g_current_controller->actor = a;
    if (a) {
        a->layer = 2;
        a->channels[0][0] = a->channels[1][0] = a->channels[2][0] = -128;
        a->channels[0][1] = a->channels[1][1] = a->channels[2][1] = -128;
        a->channels[0][2] = a->channels[1][2] = a->channels[2][2] = -128;
        a->channels[0][3] = a->channels[1][3] = a->channels[2][3] = -128;
        a->fieldEC = 0;
        return a;
    }
    return 0;
}

Actor *actor_from_selector(u32 *entry, int arg, byte *base, int flags)
{
    Actor *a = actor_prepare((byte *)(*entry + (u32)base), arg, flags & 1);
    g_current_controller->actor = a;
    if (!a) return 0;
    a->flags = 2;
    a->base = base;
    if (flags & 2) {
        a->render |= 0x40;
        if (flags & 4) actor_802E83DC = a;
        else player_actor = a;
    } else a->render &= ~0x40;
    a->bounds = &a->local;
    actor_render_descriptor_bind(a, entry);
    return a;
}

/* Each fixed variant doubles the descriptor offset before applying fixed8. */
int actor_top_pixels(Actor *a)
{
    return (a->y >> 8) - a->bounds->dy;
}

int actor_top_fixed(Actor *a)
{
    return a->y - a->bounds->dy * 512;
}

int actor_bottom_pixels(Actor *a)
{
    return (a->y >> 8) - a->bounds->dy + a->bounds->size.pair.height;
}

int actor_bottom_fixed(Actor *a)
{
    return a->y - a->bounds->dy * 512 + a->bounds->size.pair.height * 512;
}

int actor_left_pixels(Actor *a)
{
    return (a->x >> 8) - a->bounds->dx;
}

int actor_left_fixed(Actor *a)
{
    return a->x - a->bounds->dx * 512;
}

int actor_right_pixels(Actor *a)
{
    return (a->x >> 8) - a->bounds->dx + a->bounds->size.pair.width;
}

int actor_right_fixed(Actor *a)
{
    return a->x - a->bounds->dx * 512 + a->bounds->size.pair.width * 512;
}

void actor_setup_0(u16 id, short mode)
{
    if (mode >= 0) func_8002FE54(0, mode);
    func_800315FC(g_current_controller->actor, id);
}

void actor_setup_1(u16 id, short mode)
{
    if (mode >= 0) func_8002FE54(1, mode);
    func_800315FC(g_current_controller->actor, id);
}

void install_action(Controller *p, Process entry)
{
    p->wait_ticks = 1;
    p->saved = p->sp = (byte *)p + 0x620;
    p->entry = entry;
    p->field6DE = 0;
}

void *func_80070710(void *dest, int value, int count)
{
    byte *p = dest;
    while (count-- > 0) *p++ = value;
    return dest;
}

byte *func_8002FE54(u16 bank, short index)
{
    Actor *a = g_current_controller->actor;
    byte *table = a->base;
    if (bank) table += 0x104;
    return g_current_controller->stream = a->base + ((u32 *)table)[index];
}
