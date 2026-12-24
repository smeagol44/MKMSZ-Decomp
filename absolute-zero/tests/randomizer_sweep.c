/* Private driver: play a whole run without a window. In every stage each
 * pickup in turn is put before the player, who takes it, by the same button as a person.
 * Checks what the run holds afterwards, and that a second visit shows none of
 * the pickups again. Never run with media in CI.
 *   randomizer_sweep ROM [FIRST [COUNT]] */
#include "cartridge.h"
#include "extension.h"
#include "run.h"
#include <byward/lift.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ACTOR = 0x2e73dc, ACTIVE_ACTORS = 0x111c98, ENEMIES_HELD = 0xbf2e4, PLAYER = 0x2c1ac0, OVERLAY = 0x2ece30, STANDING = 0x303, USE = 2, EXTRA_LIFE_ITEM = 10 };

static uint8_t rom[ROM_SIZE + 1];
static unsigned failures;

static bool step(Stage *s, uint16_t pad)
{
    /* Enemies stand still. */
    Machine *m = stage_machine(s);
    put8(m, ENEMIES_HELD, 1);
    if (word_at(m, PLAYER)) put16(m, word_at(m, PLAYER) + 0x654, 166);
    if (stage_step(s, pad) && !stage_state(s)->ended) return true;
    fprintf(stderr, "step %u: %s\n", stage_state(s)->step, *stage_error(s) ? stage_error(s) : "ended");
    ++failures;
    return false;
}

static bool settle(Stage *s, unsigned limit)
{
    for (unsigned i = 0; i < limit; ++i) {
        if (!step(s, 0)) return false;
        if (i > 8 && !stage_state(s)->lock && stage_state(s)->player.action == STANDING) return true;
    }
    return false;
}

static Word record_of(unsigned place)
{
    return OVERLAY + places[place].record - world_stage(places[place].stage)->overlay_rom;
}

/* Bring the pickup to the player and take it. Bringing the player to the
 * pickup fails at ropes, traps and ledges. */
static bool take(Stage *s, unsigned place)
{
    Machine *m = stage_machine(s);
    const Word record = record_of(place);
    Word item = 0;
    /* Hidden ones wait for an event of their stage. */
    put32(m, record + 0x14, word_at(m, record + 0x14) & ~0x8000u);
    if (!step(s, 0) || !step(s, 0)) return false;
    for (Word a = word_at(m, ACTIVE_ACTORS); a; a = word_at(m, a))
        if (word_at(m, a + 0x2c) == word_at(m, record) && word_at(m, a + 0x34) == word_at(m, record + 8) &&
            word_at(m, a + 0x5c) >> 16 == word_at(m, record + 12) &&
            word_at(m, a + 0x30) - word_at(m, record + 4) + 0x4000 < 0x8000)
            item = a;
    for (unsigned attempt = 0; item && attempt < 12; ++attempt) {
        if (!settle(s, 300)) return false;
        const Word hero = word_at(m, ACTOR);
        const Word away = 0x1800 + 0x600 * (attempt / 2);
        put32(m, item + 0x2c, word_at(m, hero + 0x2c) + (attempt & 1 ? 0u - away : away));
        put32(m, item + 0x30, word_at(m, hero + 0x30) + 0x3000);
        for (int i = 0; i < 90; ++i) {
            if (!step(s, i < 6 ? USE : 0)) return false;
            if (run_has(&run_state(s)->run, place)) return true;
        }
    }
    const FighterState hero = stage_state(s)->player;
    fprintf(stderr, "  %s: action %x, at %d %d, health %d\n", item ? "out of reach" : "not in the stage", (unsigned)hero.action, hero.x,
            hero.y, hero.health);
    return false;
}

static void expect(bool ok, const char *what, unsigned place)
{
    if (ok) return;
    char name[40];
    place_name(place, name, sizeof name);
    fprintf(stderr, "  %s: %s\n", name, what);
    ++failures;
}

static unsigned items(const Progress *run, int item)
{
    unsigned n = 0;
    for (int b = 0; b < BOXES; ++b)
        for (int i = 0; i < SLOTS; ++i) n += run->box[b][i] == item;
    return n;
}

static void sweep(unsigned number)
{
    RunOptions o = {.plan = {.powers = number % 4 != 3, .clears = number & 1, .shuffle_powers = number & 2,
                             .enemies = number & 1, .required = REQUIRED_BY_SEED},
                    .difficulty = (int)(number % 4) + 1, .lives = 5, .continues = 3, .keep_health = true};
    char text[32], error[96];
    snprintf(text, sizeof text, "sweep %u", number);
    seed_from_text(text, o.plan.seed);
    Randomizer *r = randomizer_open(rom, &o, error, sizeof error);
    if (!r) {
        fprintf(stderr, "%s: %s\n", text, error);
        ++failures;
        return;
    }
    const Plan *plan = randomizer_plan(r);
    static Progress run;
    run_new(&o, &run);
    for (unsigned k = 0; k < WORLD_STAGES; ++k) {
        const WorldStage *stage = &world_stages[k];
        Stage *s = randomizer_play(r, &run, stage->number);
        unsigned taken = 0;
        if (!settle(s, 1500)) expect(false, *stage_error(s) ? stage_error(s) : "no entry", stage->first);
        for (unsigned i = stage->first; i < stage->first + stage->count && !*stage_error(s); ++i) {
            const Progress before = run_state(s)->run;
            const Reward reward = plan->at[i];
            const int item = reward_info[reward].item;
            unsigned room = 0;
            for (int b = 0; b < BOXES; ++b)
                for (int k = 0; k < SLOTS; ++k) room += before.box[b][k] == NO_ITEM;
            if (!room && reward < FIRST_KEY && item > 0 && item != EXTRA_LIFE_ITEM) {
                /* Stays where it is until something is used. */
                expect(!take(s, i), "taken without room", i);
                continue;
            }
            if (!take(s, i)) {
                expect(false, "not taken", i);
                continue;
            }
            ++taken;
            const Progress *now = &run_state(s)->run;
            expect(now->powers == before.powers + (reward == POWER), "power", i);
            expect(now->sparks == before.sparks + (reward == MANA && before.sparks < SPARKS), "spark", i);
            if (reward < FIRST_KEY && item > 0) expect(items(now, item) == items(&before, item) + 1 || now->owed_count > before.owed_count, "item", i);
            if (reward >= FIRST_KEY) expect(run_keys(now, plan) & KEY(reward), "key", i);
        }
        const LiftStats stats = lift_stats(stage_machine(s));
        run = run_state(s)->run;
        printf("%s %-9s %2u of %2u, native %u of %u, unproven %llu\n", text, stage->name, taken, stage->count, stats.live,
               stats.functions, stats.leftovers);
        fflush(stdout);
        stage_close(s);
        /* Once more: nothing that was taken is there. */
        s = randomizer_play(r, &run, stage->number);
        if (settle(s, 1500))
            for (unsigned i = stage->first; i < stage->first + stage->count; ++i)
                expect(!run_has(&run, i) || word_at(stage_machine(s), record_of(i) + 0x2c), "there again", i);
        stage_close(s);
    }
    printf("%s: powers %d, sparks %d, lives %d, owed %d\n", text, run.powers, run.sparks, run.lives, run.owed_count);
    randomizer_close(r);
}

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (!f || fread(rom, 1, sizeof rom, f) != ROM_SIZE) return 2;
    fclose(f);
    const unsigned first = argc > 2 ? (unsigned)atoi(argv[2]) : 0, count = argc > 3 ? (unsigned)atoi(argv[3]) : 1;
    for (unsigned i = first; i < first + count; ++i) sweep(i);
    printf("%u failures\n", failures);
    return failures != 0;
}
