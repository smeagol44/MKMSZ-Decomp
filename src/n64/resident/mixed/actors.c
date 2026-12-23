#include "animation_frames.h"
extern Actor *free_actors, *second_fighter_actor;
extern void *fill_bytes_signed_count(void *, int, int);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase_reverse(Actor *, u16);

/* Empty means failure. Clear a reused record before installing the
 * packed 8.8 unity scale on both axes. */
Actor *actor_alloc(void)
{
    Actor *a = free_actors;
    if (a) {
        free_actors = a->next;
        fill_bytes_signed_count(a, 0, sizeof(Actor));
        a->field90 = 0xffff;
        a->scale = 0x01000100;
    }
    return a;
}

/* Copies the link and embedded pointers verbatim, even &src->local. */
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

/* All incoming arguments go unused. Publish the result even on exhaustion. */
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
        a->draw_priority = 0;
        return a;
    }
    return 0;
}

Actor *actor_from_selector(u32 *entry, int arg, byte *base, int flags)
{
    Actor *a = actor_prepare((byte *)(*entry + (u32)base), arg, flags & 1);
    g_current_controller->actor = a;
    if (!a) return 0;
    a->flags = ACTOR_SCRIPTED_ANIMATION;
    a->base = base;
    if (flags & 2) {
        a->render |= 0x40;
        if (flags & 4) second_fighter_actor = a;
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

void actor_setup_0(u16 delay, short index)
{
    if (index >= 0) animation_select_stream(ANIMATION_PRIMARY, index);
    animation_play_phase_reverse(g_current_controller->actor, delay);
}

void actor_setup_1(u16 delay, short index)
{
    if (index >= 0) animation_select_stream(ANIMATION_SECONDARY, index);
    animation_play_phase_reverse(g_current_controller->actor, delay);
}

/* Restart uses +620. A newly cloned process instead starts at +628. */
void install_action(Controller *p, Process entry)
{
    p->wait_ticks = 1;
    p->saved = p->sp = (byte *)p + 0x620;
    p->entry = entry;
    p->field6DE = 0;
}

void *fill_bytes_signed_count(void *dest, int value, int count)
{
    byte *p = dest;
    while (count-- > 0) *p++ = value;
    return dest;
}

byte *animation_select_stream(u16 bank, short index)
{
    Actor *a = g_current_controller->actor;
    byte *table = a->base;
    /* Any nonzero bank selects the second table. Primary index 65 aliases
     * secondary index 0. Both offsets are relative to the actor base. */
    if (bank) table += ANIMATION_SECOND_TABLE;
    return g_current_controller->stream = a->base + ((u32 *)table)[index];
}
