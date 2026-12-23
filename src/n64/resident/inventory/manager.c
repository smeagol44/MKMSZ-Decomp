#include "actors.h"
#include "pickup.h"
#include "inventory.h"

enum { LIMIT = 24, HIDDEN = 0x8000, SCRIPT = 4, INTERACT = 0x30C };
typedef struct {
    Actor *actors[LIMIT];
    short textures[LIMIT];
    int timers[LIMIT];
    byte *streams[LIMIT];
    short palettes[LIMIT];
} Batch;
typedef char check_batch[sizeof(Batch) == 0x180 ? 1 : -1];

extern byte *pickup_resources;
extern short pickup_full_sounds[], g_stage_selector;
extern int stage_id, field_8009FBE4;
extern u32 script_bits;
extern int pickup_y_min, pickup_y_max;
extern u16 pickup_state;
extern byte texture_error[];
extern int debug_print_stub(byte *);
extern int texture_acquire(short, short), palette_acquire(byte *, short, short);
extern void texture_release(int), palette_release(short);
extern void animation_rate_init(u16), animation_rate_advance(void);
extern int animation_advance(byte *);
extern void pickup_action(void), controller_wait(int), wess_play_event(int);
extern int actor_outside_padded_view(Actor *);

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
    if ((!scanning || !actor_outside_padded_view(g_current_controller->actor)) && r->kind != SCRIPT)
        animation_rate_advance();
    c = g_current_controller;
    batch->timers[i] = c->timer;
    batch->streams[i] = c->stream;
    c->actor->velocity_y += c->actor->acceleration_y;
    if (((int)c->actor->velocity_y >= 0 ? c->actor->velocity_y : -c->actor->velocity_y) == 0xC800)
        g_current_controller->actor->acceleration_y = -g_current_controller->actor->acceleration_y;
}

/* Compare each axis after truncation to whole world units. The two
 * direction tests compile separately. Arguments must be free of side effects. */
#define NEAR_AXIS(a, b) ((a) - (b) >= 0 ? (a) - (b) < 128 : (b) - (a) < 128)
#define NEAR_PLAYER(axis) NEAR_AXIS(g_current_controller->actor->axis >> 8, \
                                    g_player_controller->actor->axis >> 8)

void pickup_manager(void)
{
    Batch storage;
    int pending = 0, chosen, i, count, full_sound;
    Pickup *records;
    Actor *p;
    u32 *entry;
    short occupied_slots;

    script_bits = 0;
    if (stage_id == 9 && g_stage_selector >= 8)
        full_sound = pickup_full_sounds[10];
    else
        full_sound = pickup_full_sounds[stage_id];
    count = g_current_controller->arg0;
    records = g_current_controller->arg1;
    animation_rate_init(4);
    /* Separate the setup and scan lifetimes of the same 384-byte batch.
     * The stock code spills these bases at sp+19C and sp+1A4. */
    for (i = 0; i < count; i++) {
        Batch *batch = &storage;
        if (records[i].collected) continue;
        batch->textures[i] = texture_acquire((short)records[i].width, (short)records[i].height);
        if (batch->textures[i] < 0) {
            debug_print_stub(texture_error);
            return;
        }
        batch->palettes[i] = palette_acquire(records[i].presentation + 4, 256, 0);
        entry = (u32 *)pickup_resources + records[i].selector;
        actor_from_selector(entry, 0, pickup_resources, 1);
        g_current_controller->actor->texture_copy = batch->textures[i];
        g_current_controller->actor->texture = batch->textures[i];
        g_current_controller->actor->x = records[i].x;
        g_current_controller->actor->y = records[i].y;
        g_current_controller->actor->z = records[i].z;
        g_current_controller->actor->layer = records[i].layer;
        g_current_controller->actor->body_height = 0x6C;
        g_current_controller->actor->render = 0x40;
        if (records[i].kind != 3 && (stage_id != 9 || records[i].kind != 0))
            g_current_controller->actor->render |= 0x1000;
        g_current_controller->actor->flags = (records[i].parameter & HIDDEN) ? 0x2022 : 0x2002;
        if (records[i].kind != 3) g_current_controller->actor->flags &= ~0x2000;
        g_current_controller->actor->palette = batch->palettes[i] - 0x80;
        entry = (u32 *)*entry;
        g_current_controller->stream = pickup_resources + (u32)entry;
        actor_list_insert(g_current_controller->actor, &active_actors);
        batch->actors[i] = g_current_controller->actor;
        batch->streams[i] = g_current_controller->stream;
        g_current_controller->actor->velocity_y = 0;
        g_current_controller->actor->acceleration_y = 0x1400;
        batch->timers[i] = g_current_controller->timer;
        if (records[i].kind == SCRIPT) animation_advance((byte *)g_current_controller->actor);
    }

    field_8009FBE4 = 0;
    /* Zero means idle. Both pending and chosen are one-based. */
    for (;;) {
        Batch *batch = &storage;
        chosen = 0;
        for (i = 0; i < count; i++) {
            if (records[i].collected) continue;
            if ((batch->actors[i]->flags & 0x20) && !(records[i].parameter & HIDDEN)) {
                batch->actors[i]->flags &= ~0x20;
                batch->actors[i]->x = records[i].x;
                batch->actors[i]->y = records[i].y;
            }
            tick(batch, i, records + i, 1);
            if ((!(batch->actors[i]->flags & 0x20) & !pending) && g_player_controller->action == 0x303 &&
                (*g_player_controller->input & 2)) {
                Actor *a = g_current_controller->actor;
                Actor *hero = player_actor;
                int dy = (int)((u32)a->y - hero->y);
                int dx, behind;
                if (pickup_y_min < dy && dy < pickup_y_max) {
                    dx = (int)((u32)a->x - hero->x);
                    if (dx < 0) dx = (int)((u32)hero->x - a->x);
                    behind = (hero->render & 0x10) ? hero->x < a->x : a->x < hero->x;
                    if (((behind ^ 1) && (dx <= 0x7E00)) || dx <= 0x2C00) {
                        pending = i + 1;
                        pickup_state = INTERACT;
                        g_player_controller->request = 0x16;
                        install_action(g_player_controller, pickup_action);
                    }
                }
            }
            if (pending == (i + 1) && pickup_state != INTERACT) pending = 0;
            if (NEAR_PLAYER(x) && NEAR_PLAYER(y) &&
                pending == (i + 1) && g_player_controller->action == INTERACT) {
                pending = 0;
                chosen = (i + 1);
            }
        }
        if (!chosen) {
            controller_wait(2);
            continue;
        }

        for (;;) {
            for (i = 0; i < count; i++)
                if (!records[i].collected) tick(batch, i, records + i, 0);
            p = player_actor;
            if (!(p->render & 0x10)) {
                if (actor_right_fixed(p) > storage.actors[chosen - 1]->x) break;
            } else if (actor_left_fixed(p) < storage.actors[chosen - 1]->x) break;
            controller_wait(2);
            if (chosen && g_player_controller->action != INTERACT) break;
        }

        /* Keep the one-based selection across release. Kinds 2 and 3
         * bypass capacity. Scripts retain their actor and resources. */
        occupied_slots = inventory_item_count();
        if ((records[chosen - 1].kind != 3 &&
             records[chosen - 1].kind != SCRIPT && occupied_slots < INVENTORY_SLOTS) ||
            records[chosen - 1].kind == 2 || records[chosen - 1].kind == 3) {
            actor_list_remove(storage.actors[chosen - 1], &active_actors);
            texture_release(storage.textures[chosen - 1]);
            palette_release(storage.palettes[chosen - 1]);
        }
        if (occupied_slots >= INVENTORY_SLOTS && records[chosen - 1].kind != 3 &&
            records[chosen - 1].kind != SCRIPT && records[chosen - 1].kind != 2)
            wess_play_event(full_sound);
        i = chosen - 1;
        restore(&storage, i);
        pickup_state = 0;
        pending = 0;
        if ((records[i].kind != SCRIPT && occupied_slots < INVENTORY_SLOTS) ||
            records[i].kind == 3 || records[i].kind == SCRIPT || records[i].kind == 2)
            records[i].award(records[i].kind, records[i].parameter & ~HIDDEN);
        /* Reload kind after the indirect call. Type 4 may be reused. */
        if ((records[i].kind != SCRIPT && occupied_slots < INVENTORY_SLOTS) ||
            records[i].kind == 2 || records[i].kind == 3)
            records[i].collected = 1;
        while (g_player_controller->action == INTERACT) {
            for (i = 0; i < count; i++)
                if (!records[i].collected) tick(batch, i, records + i, 0);
            controller_wait(2);
        }
    }
}
