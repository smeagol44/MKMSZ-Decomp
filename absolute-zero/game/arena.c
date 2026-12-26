#include "arena.h"
#include <stdlib.h>
#include <string.h>

const Arena arenas[VS_ARENAS] = {
    {"The Monastery", "Open Temple floor with crushing pillars at both ends.",
     550, 128, 1, 2, {{-600, 600, 0}}, {-418, 418}},
    {"The Floating Gardens", "Jump the gaps to reach the high garden. Watch the edges.",
     566, 247, 3, 0, {{-490,-165,0}, {-114,114,-62}, {165,490,0}}, {0}},
    {"The Foundry", "Watch the warning lights. Three overhead hammers alternate.",
     522, 294, 1, 3, {{-552,552,0}}, {-152, 0, 152}}
};
const Arena stages[VS_ARENAS] = {
    {"The Monastery", "Approach a column to trigger it. Get clear before it drops.",
     650, 155, 1, 2, {{-704,704,0}}, {-468,468}},
    {"The Floating Gardens", "Face a ledge to catch it as you fall. Press Up to climb or Down to drop.",
     882, 380, 3, 0, {{-737,-314,0}, {-221,210,-82}, {309,737,0}}, {0}},
    {"The Foundry", "Three Prison hammers strike in turn. The gaps between them are safe.",
     728, 268, 1, 3, {{-768,768,0}}, {-512,0,512}}
};

const Arena *duel_layout(const Duel *d)
{
    return (d->env.active ? stages : arenas) + d->rules.value[V_ARENA];
}

const char *const pickup_name[VS_PICKUPS + 1] = {"Empty", "Herbs", "Energy", "Armor", "Fury"};
static const uint8_t counts[V_COUNT] = {VS_ARENAS,3,5,5,5,4,3,3,4,2,4,3,4,3,2};

Ruleset rules_default(void)
{
    return (Ruleset){{VS_MONASTERY, VS_SETS, 1, 2, 2, 1, 1, 1, 2, 0, 0, 0, 0, 1}};
}

unsigned rule_limit(Rule k) { return counts[k]; }

bool rule_valid(const Ruleset *r)
{
    for (unsigned i = 0; i < V_COUNT; i++) if (r->value[i] >= counts[i]) return false;
    return r->value[V_MODE] != VS_TIMED || r->value[V_TIMER];
}

bool rule_visible(const Ruleset *r, Rule key)
{
    const uint8_t *v = r->value;
    switch (key) {
    case V_LIVES: return v[V_MODE] == VS_STOCKS;
    case V_TARGET: return v[V_MODE] == VS_SETS;
    case V_FALL: return v[V_ARENA] == VS_GARDENS;
    case V_IMPACT: return v[V_TRAPS] && v[V_ARENA] != VS_GARDENS;
    case V_TRAPS: return v[V_ARENA] != VS_GARDENS;
    case V_POOL: return v[V_DROPS] != 0;
    default: return true;
    }
}

void rule_change(Ruleset *r, Rule key, int delta)
{
    uint8_t *v = r->value;
    unsigned n = counts[key];
    do v[key] = (uint8_t)((v[key] + (delta < 0 ? n - 1 : 1)) % n);
    while (key == V_TIMER && v[V_MODE] == VS_TIMED && !v[key]);
    if (v[V_MODE] == VS_TIMED && !v[V_TIMER]) v[V_TIMER] = 2;
}

static unsigned interval(const Duel *d)
{
    return (unsigned[]){0, 12, 7, 4}[d->rules.value[V_DROPS]] * VS_SECOND;
}

void duel_next(Duel *d)
{
    const uint8_t *v = d->rules.value;
    if (d->env.active) {
        d->env = (Environment){.active = true};
        for (unsigned j = 0; j < VS_TRAPS; j++) {
            Mechanism *m = &d->env.device[j];
            m->y = COLUMN_UP;
            m->wait = v[V_ARENA] == VS_MONASTERY ? 30 : 18 + ((j+2)%3) * 23;
        }
    }
    d->round++;
    d->phase = VS_READY;
    d->wait = d->round == 1 ? 60 : 36;
    d->elapsed = d->pickup = d->sequence = d->winner = d->moving = d->fall = 0;
    d->next = interval(d);
    memset(d->trap, 0, sizeof d->trap);
    if (d->round == 1 || v[V_MODE] == VS_SETS)
        d->remaining = (unsigned[]){0, 30, 60, 90, 180}[v[V_TIMER]] * VS_SECOND;
    for (unsigned i = 0; i < 2; i++) {
        if (d->round == 1 || v[V_MODE] == VS_SETS || (d->ko & (1u << i))) {
            d->hp[i] = d->full[i] = (unsigned[]){83,166,250,332}[v[V_HEALTH]];
            d->mana[i] = 166;
            d->bag[i] = (Belt){0};
            if (v[V_KIT]) {
                Belt *b = &d->bag[i];
                b->item[b->count++] = v[V_KIT] == 2 ? VS_ARMOR : VS_RESTORE;
                if (v[V_KIT] == 3) b->item[b->count++] = VS_FURY;
            }
        }
        d->bag[i].grace = d->round > 1 && v[V_MODE] != VS_SETS ? 15 : 0;
        d->bag[i].armor = d->bag[i].fury = d->bag[i].flash = d->near[i] = 0;
        d->ignore[i] = d->buttons[i] = 0;
    }
    d->ko = 0;
}

void duel_begin(Duel *d, Ruleset rules, bool modern)
{
    *d = (Duel){.rules = rules, .env = {.active = modern}};
    if (rules.value[V_MODE] == VS_STOCKS) d->score[0] = d->score[1] = rules.value[V_LIVES] + 1;
    duel_next(d);
}

static unsigned lead(unsigned left, unsigned right) { return left > right ? 1 : left < right ? 2 : 0; }

/* Simultaneous defeats are one event. A tied round replays. A tied final
 * stock or tied timed match ends in a draw. Only active ticks cost time. */
void duel_score(Duel *d, unsigned ko)
{
    const unsigned mode = d->rules.value[V_MODE];
    if (!d->hp[0]) ko |= 1;
    if (!d->hp[1]) ko |= 2;
    const bool time = d->remaining && !--d->remaining;
    if (!ko && !time) return;
    d->ko = ko;
    d->winner = ko ? (ko == 3 ? 0 : 3 - ko) : lead(d->hp[0], d->hp[1]);
    bool last = false;
    if (mode == VS_STOCKS) {
        for (unsigned i = 0; i < 2; i++) if (ko & (1u << i)) d->score[i]--;
        last = !d->score[0] || !d->score[1] || time;
    } else {
        if (d->winner && (mode == VS_SETS || ko)) d->score[d->winner - 1]++;
        last = mode == VS_TIMED ? time : d->score[0] > d->rules.value[V_TARGET] || d->score[1] > d->rules.value[V_TARGET];
    }
    d->result = last ? lead(d->score[0], d->score[1]) : 0;
    if (last && !d->result && mode == VS_STOCKS && time && !ko) d->result = d->winner;
    d->phase = VS_BREAK_TIME;
    d->wait = last ? 57 : 39;
    if (last) d->result |= 4; /* bit 2 also distinguishes a final draw */
}

unsigned duel_damage(const Duel *d, unsigned side, unsigned n)
{
    if (d->bag[side].grace || !n) return 0;
    n = (n * (3u + d->rules.value[V_DAMAGE]) + 2) / 4;
    if (d->bag[1 - side].fury) n += (n + 1) / 2;
    if (d->bag[side].armor) n = (n + 1) / 2;
    return n;
}

static void use(Duel *d, unsigned i)
{
    Belt *b = &d->bag[i];
    if (!b->count) return;
    switch (b->item[b->slot]) {
    case VS_RESTORE:
        if (d->hp[i] >= d->full[i]) return;
        d->hp[i] += d->full[i] / 3;
        if (d->hp[i] > d->full[i]) d->hp[i] = d->full[i];
        break;
    case VS_REFILL:
        if (d->mana[i] >= 166) return;
        d->mana[i] = 166;
        break;
    case VS_ARMOR: b->armor = 6 * VS_SECOND; break;
    case VS_FURY: b->fury = 6 * VS_SECOND; break;
    }
    b->count--;
    for (unsigned j = b->slot; j < b->count; j++) b->item[j] = b->item[j + 1];
    b->item[b->count] = 0;
    if (b->slot >= b->count) b->slot = 0;
    b->flash = 15;
}

/* One contested drop. Both distances are sampled before either belt
 * changes. An exact tie leaves it on the floor for the next attempt. */
void duel_items(Duel *d, const int x[2], const int y[2], const uint16_t pad[2])
{
    const uint8_t *v = d->rules.value;
    if (d->next && d->elapsed >= d->next) {
        const Arena *a = duel_layout(d);
        unsigned k = d->sequence++;
        const Platform *p = a->floor + (a->decks == 1 ? 0 : (k + 1) % 3);
        d->drop_x = a->decks > 1 ? (p->left + p->right) / 2 : (int[]){0, -253, 253, 0}[k % 4];
        d->drop_y = p->y;
        unsigned first = v[V_POOL] == 2 ? VS_ARMOR : VS_RESTORE, count = v[V_POOL] ? 2 : VS_PICKUPS;
        d->pickup = first + k % count;
        if (d->pickup == VS_REFILL && !v[V_ENERGY]) d->pickup = VS_RESTORE;
        d->next += interval(d);
    }
    unsigned distance[2] = {999,999};
    for (unsigned i = 0; i < 2; i++) {
        Belt *b = &d->bag[i];
        if (b->armor) b->armor--;
        if (b->fury) b->fury--;
        if (b->flash) b->flash--;
        if (b->grace) b->grace--;
        unsigned press = pad[i] & ~d->buttons[i];
        d->buttons[i] = pad[i];
        if ((press & 0x100) && b->count) b->slot = (b->slot + 1) % b->count;
        int delta = abs(d->drop_x - x[i]) + abs(d->drop_y - y[i]);
        d->near[i] = d->pickup && delta < 65;
        if (!(press & 2) || !d->hp[i]) continue;
        if (!d->near[i]) use(d, i);
        else if (b->count < VS_BELT) distance[i] = (unsigned)delta;
    }
    if (distance[0] == distance[1]) return;
    Belt *b = &d->bag[distance[1] < distance[0]];
    b->slot = b->count;
    b->item[b->count++] = d->pickup;
    b->flash = 15;
    d->pickup = d->near[0] = d->near[1] = 0;
}

/* Simulations 6 and 8. Time along a stroke. 1..30 warns, 31..39 drops, 40 hits, then
 * hold to 48 and retract through 68. The same phase drives the picture. */
void duel_environment(Duel *d, const int x[2], const int y[2], const uint16_t pad[2])
{
    const Arena *a = arenas + d->rules.value[V_ARENA];
    unsigned period = (unsigned[]){0,240,156,84}[d->rules.value[V_TRAPS]];
    d->elapsed++;
    duel_items(d, x, y, pad);
    d->moving = d->fall = 0;
    for (int t = 0; period && t < a->traps; ++t) {
        unsigned offset = (unsigned)t * period / (unsigned)a->traps;
        if (offset && d->elapsed <= period - offset) continue;
        unsigned phase = (d->elapsed + offset) % period;
        d->trap[t] = phase <= 68 ? phase : 0;
        if (phase != 40 || d->elapsed < 40) continue;
        for (unsigned i = 0; i < 2; i++) {
            if (abs(x[i] - a->hammer[t]) > 56 || y[i] > 30 || !d->hp[i] || d->bag[i].grace) continue;
            d->moving |= 1u << i;
            unsigned hit = d->bag[i].armor ? 12 : 24;
            d->hp[i] = d->hp[i] > hit ? d->hp[i] - hit : 0;
        }
    }
    if (a->decks > 1) for (unsigned i = 0; i < 2; ++i) {
        if (y[i] < 172) continue;
        d->fall |= 1u << i;
        d->hp[i] = d->rules.value[V_FALL] && d->hp[i] > 40 ? d->hp[i] - 40 : 0;
    }
}

uint32_t duel_digest(uint32_t h, const Duel *d)
{
    if (!d->round && !d->sequence) return h;
#define MIX(x) h = (h ^ (uint32_t)(x)) * 16777619u
    for (unsigned i = 0; i < (d->env.active ? V_COUNT : V_IMPACT); i++) MIX(d->rules.value[i]);
    if (d->env.active) {
        MIX(d->env.plunging); MIX(d->env.shake);
        for (unsigned i = 0; i < 2; i++) {
            MIX(d->env.landed[i]); MIX(d->env.falling[i]); MIX(d->env.crushed[i]);
        }
        for (unsigned i = 0; i < VS_TRAPS; i++) {
            const Mechanism *m = &d->env.device[i];
            MIX(m->phase); MIX(m->wait); MIX(m->hit); MIX(m->killed); MIX(m->y); MIX(m->speed); MIX(d->env.tremor[i]);
        }
    }
    MIX(d->round); MIX(d->remaining); MIX(d->phase); MIX(d->wait); MIX(d->winner);
    MIX(d->result); MIX(d->ko); MIX(d->elapsed); MIX(d->moving); MIX(d->fall);
    MIX(d->pickup); MIX(d->sequence); MIX(d->next); MIX(d->drop_x); MIX(d->drop_y);
    for (unsigned i = 0; i < VS_TRAPS; i++) MIX(d->trap[i]);
    for (unsigned i = 0; i < 2; i++) {
        const Belt *b = d->bag + i;
        MIX(d->hp[i]); MIX(d->mana[i]); MIX(d->full[i]); MIX(d->score[i]);
        MIX(d->buttons[i]); MIX(d->ignore[i]); MIX(b->count); MIX(b->slot);
        MIX(b->armor); MIX(b->fury); MIX(b->grace); MIX(b->flash);
        for (unsigned j = 0; j < VS_BELT; j++) MIX(b->item[j]);
    }
#undef MIX
    return h;
}

void duel_terrain(Duel *d, const Body body[2], Contacts *out)
{
    const Arena *a = duel_layout(d);
    const uint8_t *v = d->rules.value;
    Environment *env = &d->env;
    unsigned rate = v[V_TRAPS];
    if (env->shake) env->shake--;
    if (v[V_ARENA] == VS_GARDENS) {
        abyss_tick(env, body, out);
        for (int j = 0; j < a->decks; ++j)
            if (env->tremor[j]) env->tremor[j]--;
        for (int i = 0; i < 2; ++i) {
            const Body *b = &body[i];
            unsigned floor = 0;
            for (unsigned j = 0; j < VS_DECKS; j++) {
                const Platform *p = &a->floor[j];
                if (b->y == p->y && b->x >= p->left && b->x <= p->right) floor = j+1;
            }
            if (floor && !env->landed[i] && d->elapsed > 1 && !env->tremor[floor-1]) {
                env->tremor[floor-1] = 30;
                out->landing |= 1u << (floor-1);
            }
            env->landed[i] = floor;
        }
    } else if (rate) {
        for (int j = 0; j < a->traps; j++) {
            Mechanism *m = &env->device[j];
            if (v[V_ARENA] == VS_MONASTERY)
                column_tick(m, body, a->hammer[j], (unsigned[]){0,60,30,15}[rate], 1u << j, out);
            else
                hammer_tick(m, body, a->hammer[j], (unsigned[]){0,100,46,13}[rate], 1u << j, out);
        }
    }
    if (out->strike) env->shake = 6;
    d->moving = out->crush | out->graze;
    if (v[V_IMPACT]) d->moving &= ~out->repeat;
    d->fall = out->lost;
    for (unsigned i = 0; i < 2; i++) {
        unsigned bit = 1u << i;
        unsigned n = 0;
        if (out->lost & bit) n = v[V_FALL] ? 40 : d->hp[i];
        else if ((out->crush & bit) && !v[V_IMPACT]) n = d->hp[i];
        else if (d->moving & bit) n = d->bag[i].armor ? 8 : 16;
        d->hp[i] = d->hp[i] > n ? d->hp[i] - n : 0;
    }
}
