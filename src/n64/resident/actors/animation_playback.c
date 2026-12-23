/* Playing, stepping and seeking animation streams on the current actor. */
#include "action_calls.h"
#include "paired_animation.h"
#include "experience.h"
#include "triples.h"
#include "scene_trigger.h"
#include "animation_frames.h"
#include "actors.h"

extern void animation_run_variant_effect(void);
extern void actor_apply_local_displacement(byte *, int, int);
extern void animation_seek_before_terminator(void);
/* Both argument registers are zero-extended at this site. */
extern void animation_step_primary_at_word(u16, u16);
extern int animation_advance(byte *);
extern void controller_wait(int);
extern byte *animation_select_stream(u16, short);
extern void animation_rate_init(u16 period);
extern byte field_8009F84C[];
#define SAVED(c) (*(byte **)&(c)->args[3])
#define SCAN(c) (*(u32 **)&(c)->args[5])
extern void gameplay_sfx_wrapper(int, int, int);
extern void actor_flip_facing(byte *actor);
extern int random_uniform(unsigned int n);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);
extern int palette_acquire(byte *source, short count, short mode);
extern void actor_list_insert(Actor *a, Actor **head);
extern void controller_exit_current(void);
extern void animation_play_phase(u16 ticks);
extern byte *field_800C25B4;
void animation_skip_phase(void);

void animation_spawn_variant_effect(void)
{
    controller_clone_alloc(0x100, animation_run_variant_effect);
}

void animation_run_variant_effect(void)
{
    int pal;
    int sel;
    int tex;
    register int off __asm__("$4");

    g_current_controller->arg0 = g_current_controller->actor->x;
    *(int *)&g_current_controller->arg1 = g_current_controller->actor->y;
    g_current_controller->args[0] = g_current_controller->actor->z;
    off = 0x57A34;
    pal = palette_acquire(field_800C25B4 + off, 0x100, 0);
    sel = (-((u32)random_uniform(1000) >= 500) & 9) | 8;
    actor_from_selector((u32 *)(field_800C25B4 + (sel * 4 + 0x104)), 0, field_800C25B4, 1);
    tex = texture_acquire(0x2C, 0x5A);
    if (tex < 0)
        controller_exit_current();
    g_current_controller->actor->texture_copy = tex;
    g_current_controller->actor->x = g_current_controller->arg0;
    g_current_controller->actor->y = *(int *)&g_current_controller->arg1;
    g_current_controller->actor->z = g_current_controller->args[0] + 1;
    g_current_controller->floor_y = 0;
    g_current_controller->actor->path_id = 0;
    g_current_controller->actor->velocity_x = 0;
    g_current_controller->actor->velocity_y = 0;
    g_current_controller->actor->render = 0x40;
    g_current_controller->actor->flags = 2;
    g_current_controller->actor->body_height = -10;
    g_current_controller->actor->palette = pal - 0x80;
    g_current_controller->actor->acceleration_y = 0;
    g_current_controller->actor->flags |= 0x2000;
    actor_list_insert(g_current_controller->actor, &active_actors);
    animation_select_stream(1, sel);
    animation_play_phase(3);
    animation_play_phase(8);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release(tex);
    controller_exit_current();
}

void animation_play_sound_word(void)
{
    Controller *c = g_current_controller;
    byte *stream = c->stream;
    c->stream += 4;
    gameplay_sfx_wrapper(*(int *)stream, 0, (c->actor->render & 0x10) ? 0 : 0x7F);
}

int animation_find_cursor_word(Controller *c, u16 bank, short index, short count)
{
    Actor *a = c->actor;
    int *table = (int *)a->base;
    int *list;
    short i;

    if (bank)
        table = (int *)(a->base + ANIMATION_SECOND_TABLE);
    list = (int *)(a->base + table[index]);
    for (i = 0; i < count; i++) {
        if (c->stream == (byte *)&list[i])
            return i;
    }
    return -1;
}

void fighter_loop_idle(void)
{
    Controller *c;
    u32 *p;
    g_current_controller->action = 0x303;
    SAVED(g_current_controller) = g_current_controller->stream;
    animation_select_stream(0, 0);
    SCAN(g_current_controller) = (u32 *)g_current_controller->stream;
    animation_rate_init(field_8009F84C[g_current_controller->actor->kind] >> 1);
    c = g_current_controller;
    while (*SCAN(c) == 8) {
        p = *(u32 * volatile *)&c->args[5];
        SCAN(c) = p + 2;
        SCAN(c) = (u32 *)p[2];
    }
    c = g_current_controller;
    SCAN(c) += 6;
    while (*SCAN(c) != 1)
        SCAN(c)++;
    {
        Controller *k = g_current_controller;
        byte *saved = SAVED(k);
        if ((byte *)SCAN(k) >= saved && saved >= k->stream)
            k->stream = saved;
    }
}

void fighter_loop_primary_13(void)
{
    Controller *c;
    u32 *p;
    g_current_controller->action = 0x303;
    SAVED(g_current_controller) = g_current_controller->stream;
    animation_select_stream(0, 13);
    SCAN(g_current_controller) = (u32 *)g_current_controller->stream;
    animation_rate_init(field_8009F84C[g_current_controller->actor->kind] >> 1);
    c = g_current_controller;
    while (*SCAN(c) == 8) {
        p = *(u32 * volatile *)&c->args[5];
        SCAN(c) = p + 2;
        SCAN(c) = (u32 *)p[2];
    }
    c = g_current_controller;
    SCAN(c) += 6;
    while (*SCAN(c) != 1)
        SCAN(c)++;
    {
        Controller *k = g_current_controller;
        byte *saved = SAVED(k);
        if ((byte *)SCAN(k) >= saved && saved >= k->stream)
            k->stream = saved;
    }
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void animation_offset_staged_actor(void)
{
    actor_apply_local_displacement((byte *) g_current_controller->args[6], -0x1A, -0x25);
}

void animation_seek_secondary_terminator(short index)
{
    Controller *c;
    byte *p;
    animation_select_stream(1, index);
    c = g_current_controller;
    while (p = c->stream, c->stream = p + 4, *(u32 *)p)
        ;
}

void animation_skip_phases(unsigned short count)
{
    while (--count)
        animation_skip_phase();
}

void animation_seek_before_terminator(void)
{
    Controller *controller = g_current_controller;
    byte *cursor;
    do {
        cursor = controller->stream;
        controller->stream = cursor + 4;
    } while (*(u32 *)cursor);
    /* Back up past the terminator to the preceding word. */
    g_current_controller->stream -= 8;
}

void animation_step_linked_primary(int arg0, int arg1)
{
    Controller *controller;

    controller = g_current_controller;
    g_current_controller = controller->opponent;
    animation_step_primary_at_word(arg0 & 0xFFFF, arg1 & 0xFFFF);
    g_current_controller = controller;
}

void animation_step_linked_stream(short index)
{
    Controller *controller;

    controller = g_current_controller;
    g_current_controller = controller->opponent;
    if (index >= 0) {
        animation_select_stream(0U, index);
    }
    animation_advance((byte *) g_current_controller->actor);
    g_current_controller = controller;
}

void animation_play_paired_phase(int delay)
{
    while ((animation_step_pair() & 3) != 2)
        controller_wait((u16)delay);
}

void animation_play_borrowed_phase(int delay)
{
    Actor *saved_actor;
    byte *saved_stream;
    byte *next_cursor;

    saved_actor = g_current_controller->actor;
    saved_stream = g_current_controller->stream;
    g_current_controller->stream = PAIR_CURSOR(g_current_controller);
    g_current_controller->actor = g_current_controller->opponent_actor;
    animation_play_phase(delay & 0xFFFF);
    next_cursor = g_current_controller->stream;
    g_current_controller->actor = saved_actor;
    g_current_controller->stream = saved_stream;
    g_current_controller->args[7] = (u32) next_cursor;
}

void actor_align_animation_helper(Actor *src, Actor *dst)
{
    Bounds *b;
    dst->x = src->x;
    dst->y = src->y;
    if (dst->flags & 2) {
        if ((src->render & 0x10) != (dst->render & 0x10)) actor_flip_facing((byte *)dst);
    } else {
        if ((src->render & 0x10) != (dst->render & 0x10)) dst->render ^= 0x10;
        b = dst->bounds;
        if (dst->render & 0x10) {
            u16 flip = b->flip;
            *(u16 *)&dst->x -= b->size.pair.width + flip;
        } else {
            *(u16 *)&dst->x -= b->flip;
        }
        if (dst->render & 0x20)
            *(u16 *)&dst->y -= b->fieldA;
        else
            *(u16 *)&dst->y += b->fieldA;
    }
}

/* Full halfword comparison. The script terminator returns 0x4002,
 * so it still costs one wait and does not end this count. */
void animation_advance_counted(u16 delay, u16 count)
{
    do {
        if ((animation_advance((byte *)g_current_controller->actor) & 0xFFFF) == 2) break;
        controller_wait(delay);
    } while (--count);
}

/* Frame offsets start at 16. Command 13 consumes one extra word. After a
 * frame the next command is inspected without an unconditional advance. */
int animation_step_bounds_stream(Actor *actor)
{
    Controller *c = g_current_controller;
    byte *cursor = c->stream;
    u16 render = actor->render;
    u32 word;
    c->stream = cursor + 4;
    word = *(u32 *)cursor;
    if (word == 13) {
        c->stream = cursor + 8;
        word = *(u32 *)(cursor + 4);
    }
    if (word >= 16) {
        animation_bind_bounds_frame(1, (Bounds *)(actor->base + word), render);
        word = *(u32 *)g_current_controller->stream;
        if (word >= 16)
            return 0x4000;
    }
    if (word == 0)
        return 0x8000;
    if (word == 1)
        g_current_controller->stream = actor->base + *(u32 *)(g_current_controller->stream + 4);
    return 0x4000;
}

/* Only the second result drives the paired loop. Use the context live
 * after the second step for the cursor exchange, as the original does. */
u16 animation_step_pair(void)
{
    Controller *owner, *partner, *current;
    byte *saved_stream, *cursor;
    u16 result;

    animation_advance((byte *)g_current_controller->actor);
    owner = g_current_controller;
    partner = owner->opponent;
    cursor = PAIR_CURSOR(owner);
    saved_stream = partner->stream;
    partner->stream = cursor;
    g_current_controller = partner;
    result = animation_advance((byte *)PAIR_ACTOR(owner));
    current = g_current_controller;
    cursor = current->stream;
    g_current_controller = owner;
    current->stream = saved_stream;
    owner->args[7] = (u32)cursor;
    return result;
}

/* Alternate frames mirror around the last pixel. Shift unsigned so a
 * negative signed anchor retains the original high-half bit pattern. */
void animation_store_frame_anchor(FrameView *f, u16 render)
{
    switch ((render & ACTOR_FLIP_MASK) >> 4) {
    case 0:
        g_current_controller->args[4] = (u32)f->anchor_x << 16;
        g_current_controller->args[5] = (u32)f->anchor_y << 16;
        break;
    case 1:
        g_current_controller->args[4] = (u32)(f->width - f->anchor_x - 1) << 16;
        g_current_controller->args[5] = (u32)f->anchor_y << 16;
        break;
    case 2:
        g_current_controller->args[4] = (u32)f->anchor_x << 16;
        g_current_controller->args[5] = (u32)(f->height - f->anchor_y - 1) << 16;
        break;
    case 3:
        g_current_controller->args[4] = (u32)(f->width - f->anchor_x - 1) << 16;
        g_current_controller->args[5] = (u32)(f->height - f->anchor_y - 1) << 16;
        break;
    }
}

void animation_flip_bounds_facing(Actor *actor)
{
    u16 render = actor->render ^ ACTOR_FLIP_X;
    actor->render = render;
    animation_bind_bounds_frame(0, actor->bounds, render);
}

void animation_play_bounds_stream(int ticks)
{
    Actor *actor;

    actor = g_current_controller->actor;
retry:
    if ((animation_step_bounds_stream(actor) & 0xFFFF) != 0x8000) {
        controller_wait(ticks & 0xFFFF);
        goto retry;
    }
    g_current_controller->stream += 4;
    controller_wait(ticks & 0xFFFF);
}

/* Keep the anchor in place while changing frames. The helper returns x/y
 * through controller argument words, which must survive this operation. */
void animation_bind_bounds_frame(u16 mode, Bounds *bounds, u16 render)
{
    Actor *actor;
    u32 saved4, saved5;
    u32 old_x, old_y;
    Bounds *old;
    u16 old_render;

    actor = g_current_controller->actor;
    saved5 = g_current_controller->args[5];
    old = actor->bounds;
    saved4 = g_current_controller->args[4];
    old_render = actor->render;
    if (((mode == 1) & (old == bounds)) && render == old_render) {
        return;
    }
    animation_store_frame_anchor((FrameView *)old, old_render);
    old_x = g_current_controller->args[4];
    old_y = g_current_controller->args[5];
    actor->dimensions = bounds->size.packed;
    actor->frame_pixels = bounds->pixels;
    animation_store_frame_anchor((FrameView *)bounds, render);
    actor->render = render;
    actor->bounds = bounds;
    actor->x += old_x - g_current_controller->args[4];
    actor->y += old_y - g_current_controller->args[5];
    g_current_controller->args[5] = saved5;
    g_current_controller->args[4] = saved4;
}

void animation_play_primary_backward(int arg0, short arg1)
{
    byte *temp_v0;

    animation_select_stream(0U, arg1);
    g_current_controller->args[6] = (u32) (g_current_controller->stream - 4);
    animation_seek_before_terminator();
    g_current_controller->stream -= 4;
    do {
        animation_advance((byte *) g_current_controller->actor);
        controller_wait(arg0 & 0xFFFF);
        temp_v0 = g_current_controller->stream - 8;
        g_current_controller->stream = temp_v0;
    } while (temp_v0 != g_current_controller->args[6]);
}

void action_play_counted_sequence(void)
{
    g_current_controller->action = 0x620;
    animation_select_stream(0U, 0x25);
    animation_advance_counted(5, 0x10);
    action_exit(g_current_controller->actor);
}
