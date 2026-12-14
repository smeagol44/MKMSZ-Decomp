#include "actors.h"

/* Working N64 ABI views. Callers always supply two words to award via jalr.
 * Several callees ignore both arguments. The low halves at 1E and 22 are signed. */
typedef struct Pickup {
    int x, y, z, layer;
    int kind, parameter;
    void (*award)(int, int);
    int width, height;
    u32 selector;
    byte *presentation;
    int collected;
} Pickup;
typedef char check_record[sizeof(Pickup) == 0x30 ? 1 : -1];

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
extern void animation_advance(byte *);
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
    Actor *a;
    restore(batch, i);
    if ((!scanning || !func_80035260(g_current_controller->actor)) && r->kind != SCRIPT)
        animation_rate_advance();
    c = g_current_controller;
    batch->timers[i] = c->timer;
    batch->streams[i] = c->stream;
    a = c->actor;
    a->phase += a->step;
    if (a->phase == 0xC800 || a->phase == -0xC800u)
        a->step = -a->step;
}

static __inline__ int in_reach(Actor *a, Actor *p)
{
    int dy = (int)((u32)a->y - p->y);
    int dx = (int)((u32)a->x - p->x);
    int behind = (p->render & 0x10) ? p->x < a->x : a->x < p->x;
    if (dx < 0) dx = (int)(0u - dx);
    return pickup_y_min < dy && dy < pickup_y_max &&
           ((!behind && dx <= 0x7E00) || dx <= 0x2C00);
}

static __inline__ int near_axis(int x, int y)
{
    int d = (x >> 8) - (y >> 8);
    return d > -128 && d < 128;
}

void pickup_manager(void)
{
    Batch batch;
    int pending = 0, chosen, i, count, full_sound;
    Pickup *records, *r;
    Actor *a, *p;
    u32 *entry;
    short used;

    script_bits = 0;
    full_sound = pickup_full_sounds[stage_id == 9 && g_stage_selector >= 8 ? 10 : stage_id];
    count = g_current_controller->arg0;
    records = g_current_controller->records;
    animation_rate_init(4);
    for (i = 0; i < count; i++) {
        r = &records[i];
        if (r->collected) continue;
        batch.textures[i] = texture_acquire((short)r->width, (short)r->height);
        if (batch.textures[i] < 0) {
            func_80003138(texture_error);
            return;
        }
        batch.palettes[i] = palette_acquire(r->presentation + 4, 256, 0);
        entry = (u32 *)pickup_resources + r->selector;
        actor_from_selector(entry, 0, pickup_resources, 1);
        a = g_current_controller->actor;
        a->texture_copy = a->texture = batch.textures[i];
        a->x = r->x;
        a->y = r->y;
        a->z = r->z;
        a->layer = r->layer;
        a->fieldD8 = 0x6C;
        a->render = 0x40;
        if (r->kind != 3 && (stage_id != 9 || r->kind != 0))
            a->render |= 0x1000;
        a->flags = (r->parameter & HIDDEN) ? 0x2022 : 0x2002;
        if (r->kind != 3) a->flags &= ~0x2000;
        a->palette = batch.palettes[i] - 0x80;
        g_current_controller->stream = pickup_resources + *entry;
        actor_list_insert(a, &active_actors);
        batch.actors[i] = a;
        batch.streams[i] = g_current_controller->stream;
        a->phase = 0;
        a->step = 0x1400;
        batch.timers[i] = g_current_controller->timer;
        if (r->kind == SCRIPT) animation_advance((byte *)a);
    }

    field_8009FBE4 = 0;
    for (;;) {
        chosen = 0;
        for (i = 0; i < count; i++) {
            r = &records[i];
            if (r->collected) continue;
            a = batch.actors[i];
            if ((a->flags & 0x20) && !(r->parameter & HIDDEN)) {
                a->flags &= ~0x20;
                a->x = r->x;
                a->y = r->y;
            }
            tick(&batch, i, r, 1);
            if (!(a->flags & 0x20) && !pending && g_player_controller->action == 0x303 &&
                (*g_player_controller->input & 2) &&
                in_reach(g_current_controller->actor, player_actor)) {
                pending = i + 1;
                pickup_state = INTERACT;
                g_player_controller->request = 0x16;
                install_action(g_player_controller, pickup_action);
            }
            if (pending == i + 1 && pickup_state != INTERACT) pending = 0;
            a = g_current_controller->actor;
            p = g_player_controller->actor;
            if (near_axis(a->x, p->x) && near_axis(a->y, p->y) &&
                pending == i + 1 && g_player_controller->action == INTERACT) {
                pending = 0;
                chosen = i + 1;
            }
        }
        if (!chosen) {
            controller_wait(2);
            continue;
        }

        for (;;) {
            for (i = 0; i < count; i++)
                if (!records[i].collected) tick(&batch, i, records + i, 0);
            a = batch.actors[chosen - 1];
            p = player_actor;
            if (p->render & 0x10) {
                if (actor_left_fixed(p) < a->x) break;
            } else if (actor_right_fixed(p) > a->x) break;
            controller_wait(2);
            if (g_player_controller->action != INTERACT) break;
        }

        i = chosen - 1;
        r = records + i;
        used = inventory_item_count();
        if ((r->kind != SCRIPT && used < 10) || r->kind == 2 || r->kind == 3) {
            actor_list_remove(batch.actors[i], &active_actors);
            texture_release(batch.textures[i]);
            palette_release(batch.palettes[i]);
        }
        if (used >= 10 && r->kind != 3 && r->kind != SCRIPT && r->kind != 2)
            func_8007EF30(full_sound);
        restore(&batch, i);
        pickup_state = 0;
        pending = 0;
        if (used < 10 || r->kind == 3 || r->kind == SCRIPT || r->kind == 2)
            r->award(r->kind, r->parameter & ~HIDDEN);
        /* Reload kind after the indirect call. Type 4 may be reused. */
        if ((r->kind != SCRIPT && used < 10) || r->kind == 2 || r->kind == 3)
            r->collected = 1;
        while (g_player_controller->action == INTERACT) {
            for (i = 0; i < count; i++)
                if (!records[i].collected) tick(&batch, i, records + i, 0);
            controller_wait(2);
        }
    }
}
