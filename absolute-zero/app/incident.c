#include "incident.h"
#include "extract.h"
#include <byward/diagnostics.h>
#include <byward/machine.h>
#include <SDL3/SDL.h>
#include <string.h>

enum { TICKS = 20 * STAGE_HZ, ROW = 30, RUNS = 896, PREFIX = 20 };
struct History {
    char start[192], rows[TICKS][ROW], ordered[RUNS * PREFIX + TICKS * ROW];
    uint16_t buttons[TICKS], last;
    unsigned runs, duration;
    bool truncated;
    unsigned count, next;
    int stage;
};

static const char *fighter(int which)
{
    const char *id = which > 0 ? extract_id((unsigned)(which - 1)) : NULL;
    return !which ? "stock" : id ? id : "custom";
}

History *history_open(PlayStart start)
{
    if (!diagnostics_active()) return NULL;
    static const char *const modes[] = {"stock", "story", "randomizer", "archipelago", "practice", "training"};
    History *h = SDL_calloc(1, sizeof *h);
    if (h) {
        SDL_snprintf(h->start, sizeof h->start,
                     "start mode=%s stage=%u retry=%u difficulty=%u resume=%d fighter=%s rival=%s\n",
                     modes[start.mode], start.stage, start.retry, start.difficulty, start.resume,
                     fighter(start.fighter), fighter(start.rival));
    }
    return h;
}

void history_reset(History *h)
{
    if (!h) return;
    h->count = h->next = h->runs = h->duration = 0;
    h->truncated = false;
    h->stage = -1;
    diagnostics_snapshot(h->start, NULL, 0);
    diagnostics_event("load %.*s", (int)strlen(h->start) - 1, h->start);
}

/* This can be called after the guest's trap has unwound. Don't call span,
 * word_at, or anything capable of raising a second machine error. Inspect
 * only known fields in bounded, aligned KSEG0 records. */
static const uint8_t *record(const Machine *m, Word address, size_t size)
{
    Word off = address - 0x80000000u;
    if (!m->ram || (off & 3)) return NULL;
    if (off < RAM_SIZE) return size <= RAM_SIZE - off ? m->ram + off : NULL;
    const Region *r = region_find(&m->regions, address);
    if (!r || size > r->size - (address - r->base)) return NULL;
    return r->bytes + (address - r->base);
}

static Word global(const Machine *m, Word address)
{
    const uint8_t *p = record(m, address, 4);
    return p ? big32(p) : 0;
}

static unsigned half(const uint8_t *p)
{
    return (unsigned)p[0] * 256 + p[1];
}

static const char *weapon(unsigned kind)
{
    switch (kind) {
    case 2: case 5: case 15: case 21: case 22: case 23: case 24: return "armed";
    case 1: case 14: case 20: case 26: return "base";
    default: return "by-kind";
    }
}

static void describe(Stage *stage, char *text, size_t size)
{
    const Machine *m = stage_machine(stage);
    const StageState *v = stage_state(stage);
    const Word current = global(m, 0x802ece20), player = global(m, 0x802c1ac0);
    const uint8_t *rng = record(m, 0x802e8238, 4);
    const int *slots = v->slots;
    SDL_snprintf(text, size,
                 "state step=%u stage=%d selector=%d overlay=%u retraces=%u lock=%d gates=%d finish=%d\n"
                 "machine pc=%08x ra=%08x current=%08x threads=%d lifted=%d rng=%04x,%08x\n"
                 "lives=%d health=%d mana=%d xp=%d tier=%d awards=%08x inventory=%d page=%d power=%d item=%d\n"
                 "slots=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                 v->step, v->stage, v->selector, m->bank, v->retraces, v->lock, v->gates, v->finish,
                 m->pc, m->cpu.r[31], current, m->threads, m->lift.module != NULL,
                 rng ? half(rng + 2) : 0, global(m, 0x800b7574),
                 v->lives, v->player.health, v->mana, v->xp, v->tier, v->awards, v->inventory,
                 v->power_page, v->power_index, v->item_slot, slots[0], slots[1], slots[2], slots[3],
                 slots[4], slots[5], slots[6], slots[7], slots[8], slots[9]);
    unsigned total = 0, parts = 0, shown = 0;
    Word node = global(m, 0x80111eac);
    while (node && total < 256) {
        const uint8_t *c = record(m, node, 0x6e8);
        if (!c) break;
        ++total;
        const unsigned slot = half(c + 0x6d8);
        if (slot == 0x207) ++parts;
        if (shown < 8 && (node == player || (slot >= 2 && slot <= 5) || slot == 0x207)) {
            Word actor = big32(c + 0x6e0);
            const uint8_t *a = record(m, actor, 0x9c);
            if (a) {
                const unsigned kind = half(a + 0x78);
                const Word bank = big32(a + 0x98);
                const uint8_t *motion = record(m, bank, 31 * 4);
                size_t used = strlen(text);
                SDL_snprintf(text + used, size - used,
                             "%s slot=%x process=%08x actor=%08x kind=%u equipment=%s x=%d y=%d hp=%d "
                             "action=%x airborne=%x control=%x flags=%x file=%08x launch30=%08x "
                             "frame=%08x cursor=%08x entry=%08x owner=%08x wait=%d hits=%u combo=%u\n",
                             node == player ? "player" : slot == 0x207 ? "debris" : "enemy",
                             slot, node, actor, kind, weapon(kind), (int32_t)big32(a + 0x2c) >> 8,
                             (int32_t)big32(a + 0x30) >> 8, (int16_t)half(c + 0x654), half(c + 0x6aa),
                             half(c + 0x6b2), half(c + 0x6be), half(a + 0x8c), bank,
                             motion ? big32(motion + 120) : 0, big32(a + 0x74), big32(c + 0x6e4),
                             big32(c + 8), big32(a + 4), (int16_t)half(c + 0x6da),
                             half(c + 0x6ca), half(c + 0x6cc));
                ++shown;
            }
        }
        node = big32(c);
    }
    size_t used = strlen(text);
    SDL_snprintf(text + used, size - used, "processes=%u debris=%u incomplete=%d\n", total, parts, node != 0);
}

static void snapshot(History *h, Stage *stage, const char *phase)
{
    char facts[4096];
    SDL_snprintf(facts, sizeof facts, "%sphase=%s hz=%d rows=%u runs=%u truncated=%d\n",
                 h->start, phase, STAGE_HZ, h->count, h->runs, h->truncated);
    const size_t used = strlen(facts);
    if (stage) describe(stage, facts + used, sizeof facts - used);
    const unsigned oldest = h->count == TICKS ? h->next : 0;
    const unsigned first = SDL_min(TICKS - oldest, h->count);
    char *rows = h->ordered + h->runs * PREFIX;
    memcpy(rows, (const char *)h->rows + oldest * ROW, first * ROW);
    memcpy(rows + first * ROW, h->rows, (h->count - first) * ROW);
    diagnostics_snapshot(facts, h->ordered, h->runs * PREFIX + h->count * ROW);
}

/* Preserve earlier input in bounded runs alongside the exact tick window.
 * If that prefix no longer fits, never present the suffix as a full run. */
static void extend(History *h, uint16_t pad)
{
    if (h->truncated) return;
    if (!h->runs || pad != h->last) {
        if (h->runs == RUNS) {
            h->truncated = true;
            h->runs = 0;
            return;
        }
        ++h->runs;
        h->last = pad;
        h->duration = 0;
    }
    char run[PREFIX + 1];
    SDL_snprintf(run, sizeof run, "run %010u %04x\n", ++h->duration, (unsigned)pad);
    memcpy(h->ordered + (h->runs - 1) * PREFIX, run, PREFIX);
}

void history_input(History *h, Stage *stage, uint16_t pad, uint32_t digest)
{
    if (!h) return;
    const StageState *v = stage_state(stage);
    if (v->stage != h->stage) {
        h->stage = v->stage;
        diagnostics_event("stage=%d tick=%u selector=%d", h->stage, v->step, v->selector);
    }
    if (v->step % (30 * STAGE_HZ) == 0)
        diagnostics_event("tick=%u stage=%d action=%x hp=%d enemies=%d digest=%08x", v->step,
                          v->stage, (unsigned)v->player.action, v->player.health, v->enemy_count, digest);
    char row[ROW + 1];
    SDL_snprintf(row, sizeof row, "tick %010u %04x %08x\n", v->step + 1, (unsigned)pad, digest);
    if (h->count == TICKS) extend(h, h->buttons[h->next]);
    h->buttons[h->next] = pad;
    memcpy(h->rows[h->next], row, ROW);
    h->next = (h->next + 1) % TICKS;
    if (h->count < TICKS) ++h->count;
    snapshot(h, stage, "attempt");
}

void history_error(History *h, Stage *stage, const char *phase)
{
    if (!h) return;
    snapshot(h, stage, phase);
    /* Machine errors are formatted solely by machine_fail from internal
     * labels and guest words. Never substitute SDL errors or lobby text. */
    if (stage && *stage_error(stage)) diagnostics_event("guest %s", stage_error(stage));
    diagnostics_failure(phase);
}

void history_close(History *h)
{
    if (!h) return;
    diagnostics_snapshot("menu\n", NULL, 0);
    diagnostics_event("play closed");
    SDL_free(h);
}
