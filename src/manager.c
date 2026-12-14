#include "actors.h"
#include "pickup.h"

enum { LIMIT = 24, HIDDEN = 0x8000, SCRIPT = 4, INTERACT = 0x30C };
typedef struct {
    Actor *actors[LIMIT];
    short textures[LIMIT];
    int timers[LIMIT];
    byte *streams[LIMIT];
    short palettes[LIMIT];
} Batch;

extern byte *pickup_resources;
extern short pickup_full_sounds[], g_stage_selector;
extern int stage_id, field_8009FBE4;
extern u32 script_bits;
extern int pickup_y_min, pickup_y_max;
extern u16 pickup_state;
extern byte texture_error[];
extern int func_80003138(byte *);
extern int texture_acquire(short, short), palette_acquire(byte *, short, short);
extern void texture_release(int), palette_release(short);
extern void animation_rate_init(u16), animation_rate_advance(void);
extern int animation_advance(byte *);
extern void pickup_action(void), controller_wait(int), func_8007EF30(int);
extern int func_80035260(Actor *), inventory_item_count(void);

static __inline__ void restore(Batch *batch, int i)
{
    Controller *c = g_current_controller;
    c->actor = batch->actors[i];
    c->stream = batch->streams[i];
    c->timer = batch->timers[i];
}

static __inline__ void tick(Batch *batch, int i, Pickup *r, int scanning)
{
    Controller *c;
    restore(batch, i);
    if ((!scanning || !func_80035260(g_current_controller->actor)) && r->kind != SCRIPT)
        animation_rate_advance();
    c = g_current_controller;
    batch->timers[i] = c->timer;
    batch->streams[i] = c->stream;
    c->actor->phase += c->actor->step;
    if (((int)c->actor->phase >= 0 ? c->actor->phase : -c->actor->phase) == 0xC800)
        g_current_controller->actor->step = -g_current_controller->actor->step;
}

static __inline__ int in_reach(Actor *a, Actor *p)
{
    int dy = (int)((u32)a->y - p->y);
    int dx, behind;
    if (!(pickup_y_min < dy && dy < pickup_y_max)) return 0;
    dx = (int)((u32)a->x - p->x);
    if (dx < 0) dx = (int)((u32)p->x - a->x);
    behind = (p->render & 0x10) ? p->x < a->x : a->x < p->x;
    return (!behind & (dx <= 0x7E00)) || dx <= 0x2C00;
}

static __inline__ int near_axis(int x, int y)
{
    x >>= 8;
    y >>= 8;
    return (x >= y ? x - y : y - x) < 128;
}

void pickup_manager(void)
{
    Batch storage;
    Batch *batch;
    int pending = 0, chosen, i, count, full_sound;
    Pickup *records, *r;
    int position;
    Actor *p;
    u32 *entry;
    short used;

    script_bits = 0;
    if (stage_id == 9 && g_stage_selector >= 8)
        full_sound = pickup_full_sounds[10];
    else
        full_sound = pickup_full_sounds[stage_id];
    count = g_current_controller->arg0;
    records = g_current_controller->records;
    animation_rate_init(4);
    /* Let the initialization and scan share a base after the rate setup.
     * Later selection and cleanup directly index the same stack storage. */
    batch = &storage;
    for (i = 0; i < count; i++) {
        r = &records[i];
        if (r->collected) continue;
        batch->textures[i] = texture_acquire((short)r->width, (short)r->height);
        if (batch->textures[i] < 0) {
            func_80003138(texture_error);
            return;
        }
        batch->palettes[i] = palette_acquire(r->presentation + 4, 256, 0);
        entry = (u32 *)pickup_resources + r->selector;
        actor_from_selector(entry, 0, pickup_resources, 1);
        g_current_controller->actor->texture_copy = batch->textures[i];
        g_current_controller->actor->texture = batch->textures[i];
        g_current_controller->actor->x = r->x;
        g_current_controller->actor->y = r->y;
        g_current_controller->actor->z = r->z;
        g_current_controller->actor->layer = r->layer;
        g_current_controller->actor->fieldD8 = 0x6C;
        g_current_controller->actor->render = 0x40;
        if (r->kind != 3 && (stage_id != 9 || r->kind != 0))
            g_current_controller->actor->render |= 0x1000;
        g_current_controller->actor->flags = (r->parameter & HIDDEN) ? 0x2022 : 0x2002;
        if (r->kind != 3) g_current_controller->actor->flags &= ~0x2000;
        g_current_controller->actor->palette = batch->palettes[i] - 0x80;
        entry = (u32 *)*entry;
        g_current_controller->stream = pickup_resources + (u32)entry;
        actor_list_insert(g_current_controller->actor, &active_actors);
        batch->actors[i] = g_current_controller->actor;
        batch->streams[i] = g_current_controller->stream;
        g_current_controller->actor->phase = 0;
        g_current_controller->actor->step = 0x1400;
        batch->timers[i] = g_current_controller->timer;
        if (r->kind == SCRIPT) animation_advance((byte *)g_current_controller->actor);
    }

    field_8009FBE4 = 0;
    for (;;) {
        chosen = 0;
        for (i = 0; i < count; i++) {
            r = &records[i];
            if (r->collected) continue;
            if ((batch->actors[i]->flags & 0x20) && !(r->parameter & HIDDEN)) {
                batch->actors[i]->flags &= ~0x20;
                batch->actors[i]->x = r->x;
                batch->actors[i]->y = r->y;
            }
            tick(batch, i, r, 1);
            if ((!(batch->actors[i]->flags & 0x20) & !pending) && g_player_controller->action == 0x303 &&
                (*g_player_controller->input & 2) &&
                in_reach(g_current_controller->actor, player_actor)) {
                pending = i + 1;
                pickup_state = INTERACT;
                g_player_controller->request = 0x16;
                install_action(g_player_controller, pickup_action);
            }
            position = i + 1;
            if (pending == position && pickup_state != INTERACT) pending = 0;
            if (near_axis(g_current_controller->actor->x, g_player_controller->actor->x) &&
                near_axis(g_current_controller->actor->y, g_player_controller->actor->y) &&
                pending == position && g_player_controller->action == INTERACT) {
                pending = 0;
                chosen = position;
            }
        }
        if (!chosen) {
            controller_wait(2);
            continue;
        }

        for (;;) {
            for (i = 0; i < count; i++)
                if (!records[i].collected) tick(&storage, i, records + i, 0);
            p = player_actor;
            if (!(p->render & 0x10)) {
                if (actor_right_fixed(p) > storage.actors[chosen - 1]->x) break;
            } else if (actor_left_fixed(p) < storage.actors[chosen - 1]->x) break;
            controller_wait(2);
            if (chosen && g_player_controller->action != INTERACT) break;
        }

        i = chosen - 1;
        r = &records[i];
        used = inventory_item_count();
        if ((r->kind != SCRIPT && used < 10) || r->kind == 2 || r->kind == 3) {
            actor_list_remove(storage.actors[i], &active_actors);
            texture_release(storage.textures[i]);
            palette_release(storage.palettes[i]);
        }
        if (used >= 10 && r->kind != 3 && r->kind != SCRIPT && r->kind != 2)
            func_8007EF30(full_sound);
        restore(&storage, i);
        pickup_state = 0;
        pending = 0;
        if (used < 10 || r->kind == 3 || r->kind == SCRIPT || r->kind == 2)
            r->award(r->kind, r->parameter & ~HIDDEN);
        /* Reload kind after the indirect call. Type 4 may be reused. */
        if ((r->kind != SCRIPT && used < 10) || r->kind == 2 || r->kind == 3)
            r->collected = 1;
        while (g_player_controller->action == INTERACT) {
            for (i = 0; i < count; i++)
                if (!records[i].collected) tick(&storage, i, records + i, 0);
            controller_wait(2);
        }
    }
}
