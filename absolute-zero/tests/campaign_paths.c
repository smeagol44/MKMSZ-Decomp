/* Private live-RNG probes. Like Sigma VI's trace_campaign_reference.py,
 * explicitly distinguish a placed reload/transition from playing to an exit. */
#include "cartridge.h"
#include "queue.h"
#include "stage.h"
#include <byward/machine.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    unsigned number, bank, last, next;
} Route;
static const Route route[] = {{0, 0xa0, 5, 1}, {1, 0xa2, 9, 3},  {3, 0x9c, 8, 2},  {2, 0xa1, 6, 5},
                              {5, 0x9d, 5, 4}, {4, 0x9f, 10, 8}, {8, 0x9b, 10, 9}, {9, 0x9e, 9, ENDING}};

static bool launch(Stage *stage, Word entry, Word slot)
{
    Machine *s = stage_machine(stage);
    if (setjmp(s->trap)) return false;
    put32(s, 0x802ece20, 0x80111eac);
    put32(s, 0x80111eac + 0x6f4, 1);
    Registers saved = s->cpu;
    s->budget = 60000000;
    s->cpu.r[29] = 0x807d0000;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    s->cpu.r[4] = slot;
    s->cpu.r[5] = entry;
    if (execute(s, 0x8002830c) != RETURN_PC) return false;
    s->cpu = saved;
    return true;
}

static bool advance(Stage *s, Queue *q, uint16_t pad)
{
    if (!stage_step(s, pad)) return false;
    if (setjmp(stage_machine(s)->trap)) return false;
    queue_sample(q, s);
    return true;
}

/* Turns the pages of a story that shows. Returns whether that was so. */
static bool leaf(Stage *s, Queue *q, bool *ok)
{
    if (!stage_reading(s)) return false;
    *ok = advance(s, q, stage_state(s)->step % 4 < 2 ? 2 : 0);
    return true;
}

static bool ready(const StageState *v)
{
    return v->player.action == 0x303 && !v->lock;
}

static bool play(Stage *s, Queue *q, const Route *r, unsigned retry)
{
    const StageState *v = stage_state(s);
    unsigned visible = 0, misses = 0;
    bool reloading = retry != 0;
    /* This placement starts attached in the shaft. The Sigma entry table
     * has no standing step. Check movement from the rope instead. */
    bool shaft = r->number == 2 && retry == 4;
    bool ok = true;
    for (unsigned i = 0; i < 400; i++) {
        while (ok && leaf(s, q, &ok)) {}
        if (!ok || !advance(s, q, 0)) return false;
        const QueueView *view = queue_present(q, 0.5);
        misses += view->missing;
        if (view->count > 0 && v->player.health > 0) ++visible;
        if (shaft && !v->lock && visible && v->player.health == 166) break;
        if (!v->player.action) reloading = false;
        if (!reloading && ready(v)) break;
    }
    printf("entry %u %u %d %u %d %d %d %u %u\n", r->number, retry, v->selector, v->step, v->player.x,
           v->player.y, v->player.action, visible, misses);
    if (misses || !visible || stage_machine(s)->bank != r->bank || v->stage != (int)r->number) return false;
    if (shaft) {
        int x = v->player.x;
        for (unsigned i = 0; i < 24; ++i)
            if (!advance(s, q, i < 13 ? 0 : 0x8000)) return false;
        return v->player.action && v->player.x != x;
    }
    if (!ready(v)) return false;
    if (retry) {
        for (unsigned i = 0; i < 120; i++)
            if (!advance(s, q, i < 50 ? 0x2004 : i < 70 ? 0x1010 : 0)) return false;
        return true;
    }
    put32(stage_machine(s), 0x8011200c, 1234);
    put16(stage_machine(s), 0x802c18f8, 2);
    if (!launch(s, 0x80035578, 0)) return false;
    bool lost = false;
    for (unsigned i = 0; i < 500; i++) {
        if (!advance(s, q, 0)) return false;
        if (!v->player.action) lost = true;
        if (lost && ready(v)) break;
    }
    if (!lost || !ready(v) || v->lives != 1 || v->xp != 1234 || v->overlay != r->bank ||
        v->player.health != 166)
        return false;
    put8(stage_machine(s), 0x80291c0c, 0);
    put32(stage_machine(s), 0x8010bcfc, 3);
    put32(stage_machine(s), 0x802c0d54, 7);
    const int items[] = {4, 1, 14, 17, 20, 23, 26, 29, 32, -1};
    for (Word i = 0; i < 10; i++)
        put32(stage_machine(s), 0x800a600c + 4 * i, (Word)items[i]);
    if (!launch(s, 0x80035fc0, 0x15)) return false;
    for (unsigned i = 0; i < 200 && v->stage == (int)r->number; i++)
        if (!advance(s, q, 0)) return false;
    if (r->next == ENDING) {
        for (unsigned i = 0; i < 100 && !stage_reading(s); ++i)
            if (!advance(s, q, 0)) return false;
        return v->stage == ENDING && stage_reading(s);
    }
    for (unsigned i = 0; i < 900; i++) {
        while (ok && leaf(s, q, &ok)) {}
        /* Down, Use, Use at the in-game questions. Repeat if the live fade
         * is longer than the one used for the lab's reference. */
        unsigned k = i % 128;
        uint16_t pad = k == 40 || k == 41 ? 0x4000 : k == 72 || k == 73 || k == 104 || k == 105 ? 2 : 0;
        if (!ok || !advance(s, q, pad)) return false;
        if (ready(v) && v->stage == (int)r->next) break;
    }
    printf("handoff %u %d %02x %d %d %d %d %d\n", r->number, v->stage, v->overlay, v->lives, v->xp,
           v->slots[0], v->slots[1], v->slots[2]);
    return ready(v) && v->stage == (int)r->next && v->overlay != r->bank && v->xp == 1234 && v->lives == 3 &&
           v->slots[0] == 4 && v->slots[1] == 1 && v->slots[2] == -1;
}

/* Steps of the ending's book and the credits up to the title. Tapping Use
 * turns the pages sooner. The credits take about 6,800 steps either way. */
static unsigned ending(const uint8_t *rom, Queue *q, bool tap)
{
    Stage *s = campaign_start(rom, ROM_SIZE, ENDING, 0, 2, CAMPAIGN_LIVE);
    const StageState *v = stage_state(s);
    unsigned steps = 0;
    while (!v->ended && v->step < 20000 && advance(s, q, tap && v->step % 20 < 2 ? 2 : 0)) steps += stage_reading(s);
    printf("ending: %u steps, ended %d %s\n", steps, v->ended, stage_error(s));
    const bool ok = v->ended && !*stage_error(s);
    stage_close(s);
    return ok ? steps : 0;
}

static bool store(void *context, const uint8_t *bytes)
{
    (void)bytes;
    ++*(unsigned *)context;
    return true;
}

/* Drive Yes through the original inter-stage save panel, then cold-load
 * the resulting record through a new machine. Exercise a second record
 * so that a hard-coded restore of slot zero cannot pass. */
static bool saves(const uint8_t *rom, Queue *q)
{
    unsigned writes = 0;
    CampaignSave save = {0};
    save.commit = store;
    save.context = &writes;
    bool ok = true;
    for (unsigned i = 0; i < 2 && ok; ++i) {
        Stage *s = campaign_play(rom, ROM_SIZE, route[i].number, 0, 3, &save, false);
        if (!s) return false;
        const StageState *v = stage_state(s);
        for (int j = 0; j < 400 && !ready(v); ++j) {
            while (ok && leaf(s, q, &ok)) {}
            if (!ok || !advance(s, q, 0)) break;
        }
        if (!ready(v)) {
            stage_close(s);
            return false;
        }
        put8(stage_machine(s), 0x80291c0c, 0);
        put32(stage_machine(s), 0x8011200c, 177 + i);
        put32(stage_machine(s), 0x8010bcfc, 3);
        put32(stage_machine(s), 0x800a600c, 1);
        ok = launch(s, 0x80035fc0, 0x15);
        for (int j = 0; j < 800 && ok && writes == i; ++j) {
            while (ok && leaf(s, q, &ok)) {}
            ok = ok && advance(s, q, j % 27 < 2 ? 2 : 0);
        }
        ok = ok && writes == i + 1 && save.present;
        stage_close(s);
        if (!ok) break;
        s = campaign_play(rom, ROM_SIZE, 0, 0, 2, &save, true);
        if (!s) return false;
        v = stage_state(s);
        for (int j = 0; j < 400 && !ready(v); ++j) {
            while (ok && leaf(s, q, &ok)) {}
            if (!ok || !advance(s, q, 0)) break;
        }
        ok = ready(v) && v->stage == (int)route[i].next && v->xp == 177 + (int)i && v->lives == 3 &&
             v->slots[0] == 1 && half_at(stage_machine(s), 0x802e7dc8) == 3;
        stage_close(s);
    }
    save.bytes[0x70] ^= 1;
    Stage *bad = campaign_play(rom, ROM_SIZE, 0, 0, 2, &save, true);
    ok = ok && bad && *stage_error(bad) && writes == 2;
    stage_close(bad);
    return ok;
}

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 2;
    fclose(f);
    Queue *q = queue_open();
    if (!q) return 2;
    unsigned failures = 0, tested = 0;
    for (unsigned i = 0; i < sizeof(route) / sizeof(*route); ++i) {
        const Route *r = &route[i];
        for (unsigned retry = 0; retry <= r->last; retry++) {
            Stage *s = campaign_start(rom, ROM_SIZE, r->number, retry, 2, CAMPAIGN_LIVE);
            if (*stage_error(s) || !play(s, q, r, retry)) {
                const StageState *v = s ? stage_state(s) : NULL;
                fprintf(stderr, "stage %u retry %u step %u bank %02x id %d action %d %s\n", r->number, retry,
                        v ? v->step : 0, v ? v->overlay : 0, v ? v->stage : -1, v ? v->player.action : 0,
                        stage_error(s));
                ++failures;
            }
            ++tested;
            stage_close(s);
            fflush(stdout);
        }
    }
    if (!saves(rom, q)) {
        fprintf(stderr, "Save round trip failed\n");
        ++failures;
    } else
        puts("Two campaign saves restored, corrupt record rejected");
    const unsigned read = ending(rom, q, false), turned = ending(rom, q, true);
    if (turned < 6500 || read < turned + 6500) {
        fprintf(stderr, "The ending failed\n");
        ++failures;
    }
    queue_close(q);
    free(rom);
    printf("%u cases, %u failures\n", tested, failures);
    return failures != 0;
}
