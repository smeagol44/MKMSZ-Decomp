/* Private driver: play a whole run without a window. In every stage each
 * pickup in turn is put before the player, who takes it, by the same button as a person.
 * Then every key is used at its door. Checks what the run holds afterwards, and that a second visit shows none of
 * the pickups again. Never run with media in CI.
 *   randomizer_sweep ROM [FIRST [COUNT]]
 *   randomizer_sweep ROM network [FIRST [COUNT]]   as in a multiworld: with
 *     other players' items, stages and traps in the pickups, items that come
 *     in during play, and shared deaths */
#include "cartridge.h"
#include "extension.h"
#include "run.h"
#include <byward/lift.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ACTOR = 0x2e73dc, TRIGGERS = 0x1114f4, TRIGGER_COUNT = 0x2e8228, AWARDS = 0x2c0d54, ITEMS = 0xa600c,
       INVENTORY = 0x100, DOWN = 0x4000, LEFT = 0x8000, ACTIVE_ACTORS = 0x111c98, ENEMIES_HELD = 0xbf2e4, PLAYER = 0x2c1ac0, OVERLAY = 0x2ece30, STANDING = 0x303, USE = 2, EXTRA_LIFE_ITEM = 10 };

static uint8_t rom[ROM_SIZE + 1];
static unsigned failures;
static bool mortal; /* his health is what the game says */

static bool step(Stage *s, uint16_t pad)
{
    /* Enemies stand still. */
    Machine *m = stage_machine(s);
    put8(m, ENEMIES_HELD, 1);
    if (word_at(m, PLAYER) && !mortal) put16(m, word_at(m, PLAYER) + 0x654, 166);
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

static void hold(Stage *s, Word x, uint16_t pad)
{
    Machine *m = stage_machine(s);
    if (x && word_at(m, ACTOR)) {
        put32(m, word_at(m, ACTOR) + 0x2c, x);
        put32(m, word_at(m, ACTOR) + 0x30, 0u - 0x160000);
    }
    step(s, pad);
}

/* Bring a door to the player, open the inventory and use a key on it. */
static void use_key(Stage *s, const Plan *plan, int key)
{
    static const struct {
        int8_t stage;
        uint8_t number, bits; /* event of the stage, and what it then knows */
    } door[STAGE_KEYS] = {{1, 19, 1}, {1, 28, 4}, {1, 27, 2}, {3, 7, 1}, {3, 8, 2}, {3, 9, 4}, {2, 4, 2}, {2, 10, 1}, {2, 13, 4},
                    {5, 1, 7},  {5, 1, 7},  {5, 1, 7},  {4, 0, 0}, {4, 0, 0}, {4, 0, 0}, {8, 9, 7},  {8, 9, 7}, {8, 9, 7},
                    {9, 0, 8},  {9, 0, 16}, {9, 0, 32}};
    Machine *m = stage_machine(s);
    const int stage = door[key].stage, number = door[key].number;
    char what[96];
    if (stage == 4) return; /* its lifts look for themselves */
    for (int i = 0; i < 200; ++i) step(s, 0);
    const Word hero = word_at(m, ACTOR), list = word_at(m, TRIGGERS), count = word_at(m, TRIGGER_COUNT);
    Word moved = 0, crystal_at = 0;
    for (Word i = 0; i < count && stage != 9; ++i) {
        const Word t = list + 0x3c * i, flags = word_at(m, t + 24);
        const bool match = stage == 3 ? (flags & 0xfff0) && !(flags >> 4 & ((1u << number) - 1)) && flags >> (4 + number) & 1
                                      : (flags & 0xc000) == 0x8000 && (int)(flags >> 4 & 0xff) == number;
        if (!match) continue;
        moved = t;
        break;
    }
    if (stage == 9) {
        static const Word x[] = {0xa8000, 0x3c0000, 0x23f800};
        crystal_at = x[key - 18]; /* and high up, where there may be no floor */
        put32(m, AWARDS, key == 20 ? 0x18 : 0);
    } else if (moved) {
        const Word at[] = {word_at(m, hero + 0x2c), word_at(m, hero + 0x30) + 0x4000, word_at(m, hero + 0x34)};
        for (unsigned i = 0; i < 3; ++i) put32(m, moved + 4 * i, (Word)((Signed)at[i] >> 8));
        put32(m, moved + 12, 0x100);
        put32(m, moved + 16, 0x100);
        put32(m, moved + 20, 1);
    }
    for (int i = 0; i < 6; ++i) hold(s, crystal_at, 0);
    const bool shown = run_state(s)->run.page == KEY_PAGE;
    if (crystal_at) { /* back to the floor, where the inventory opens */
        settle(s, 600);
        for (int i = 0; i < 40; ++i) step(s, i < 2 ? INVENTORY : 0);
        for (int i = 0; i < 20; ++i) step(s, i < 3 ? LEFT : 0);
    } else
        for (int i = 0; i < 40; ++i) step(s, i < 2 ? INVENTORY : 0);
    unsigned row = 0;
    while (row < SLOTS && word_at(m, ITEMS + 4 * row) != (Word)reward_info[FIRST_KEY + key].item) ++row;
    for (unsigned i = 0; i < 16 * row; ++i) hold(s, crystal_at, i % 16 < 3 ? DOWN : 0);
    for (int i = 0; i < 30; ++i) hold(s, crystal_at, i < 3 ? USE : 0);
    const Word awards = word_at(m, AWARDS);
    for (int i = 0; i < 60; ++i) hold(s, crystal_at, i < 2 ? INVENTORY : 0);
    snprintf(what, sizeof what, "%s: trigger %d, page %d, row %u, awards %x, inventory %d", reward_info[FIRST_KEY + key].name, moved != 0,
             shown, row, awards, stage_state(s)->inventory);
    const bool ok = shown && row < SLOTS && awards & door[key].bits;
    if (ok) return;
    fprintf(stderr, "  %s\n", what);
    ++failures;
    (void)plan;
}

static void doors(void)
{
    RunOptions o = {.plan = {.powers = true, .required = REQUIRED_STOCK}, .difficulty = 2, .lives = 5, .continues = 3, .all_keys = true};
    char error[96];
    seed_from_text("doors", o.plan.seed);
    Randomizer *r = randomizer_open(rom, &o, NULL, error, sizeof error);
    static Progress run;
    run_new(&o, &run);
    for (int key = 0; r && key < STAGE_KEYS; ++key) {
        Stage *s = randomizer_play(r, &run, reward_info[FIRST_KEY + key].stage);
        use_key(s, randomizer_plan(r), key);
        if (*stage_error(s)) fprintf(stderr, "  %s\n", stage_error(s));
        stage_close(s);
    }
    randomizer_close(r);
}

static void sweep(unsigned number)
{
    RunOptions o = {.plan = {.powers = number % 4 != 3, .clears = number & 1, .shuffle_powers = number & 2,
                             .enemies = number & 1, .required = REQUIRED_BY_SEED},
                    .difficulty = (int)(number % 4) + 1, .lives = 5, .continues = 3, .keep_health = true};
    char text[32], error[96];
    snprintf(text, sizeof text, "sweep %u", number);
    seed_from_text(text, o.plan.seed);
    Randomizer *r = randomizer_open(rom, &o, NULL, error, sizeof error);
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
        if (!stage->number) {
            /* The map at the elevator goes when the elevator's trigger does. */
            Machine *m = stage_machine(s);
            const Word trigger = word_at(m, TRIGGERS) + 24;
            put32(m, trigger, word_at(m, trigger) & ~0x80u);
            for (int i = 0; i < 20; ++i) step(s, 0);
            expect(run_has(&run_state(s)->run, TEMPLE_CHECK), "not taken", TEMPLE_CHECK);
        }
        const LiftStats stats = lift_stats(stage_machine(s));
        run = run_state(s)->run;
        printf("%s %-9s %2u of %2u, native %u of %u, unproven %llu\n", text, stage->name, taken, stage->count, stats.live,
               stats.functions, stats.leftovers);
        fflush(stdout);
        stage_close(s);
        /* Once more: nothing that was taken is there. */
        s = randomizer_play(r, &run, stage->number);
        const uint32_t told = run_state(s)->news_count;
        if (settle(s, 1500))
            for (unsigned i = stage->first; i < stage->first + stage->count; ++i)
                expect(!run_has(&run, i) || word_at(stage_machine(s), record_of(i) + 0x2c), "there again", i);
        for (int i = 0; i < 60; ++i) step(s, 0);
        expect(run_state(s)->news_count == told, "a second reward", stage->first);
        stage_close(s);
    }
    printf("%s: powers %d, sparks %d, lives %d, owed %d\n", text, run.powers, run.sparks, run.lives, run.owed_count);
    randomizer_close(r);
}

/* ---- A multiworld -------------------------------------------------------- */

static unsigned dice;
static unsigned roll(unsigned sides)
{
    dice = dice * 1664525u + 1013904223u;
    return (dice >> 8) % sides;
}

/* What the server could have placed: everything once that opens something, and
 * the rest at random. */
static void deal(RunOptions *o, unsigned number)
{
    unsigned n = 0;
    dice = number * 2654435761u + 7;
    memset(o, 0, sizeof *o);
    o->plan.network = o->plan.powers = o->plan.clears = true;
    o->plan.single = number & 1;
    o->plan.enemies = number & 2;
    o->plan.required = (int)(number % 10);
    o->difficulty = (int)(number % 5);
    o->lives = 5;
    o->continues = 3;
    o->keep_health = number & 1;
    for (unsigned i = 0; i < POWERS; ++i) o->plan.order[i] = (uint8_t)i;
    for (unsigned i = POWERS - 1; i; --i) {
        const unsigned j = roll(i + 1);
        const uint8_t kept = o->plan.order[i];
        o->plan.order[i] = o->plan.order[j];
        o->plan.order[j] = kept;
    }
    seed_from_text("network", o->plan.seed);
    for (int k = FIRST_KEY; k < REWARDS; ++k) o->plan.at[n++] = (uint8_t)k;
    for (unsigned i = 0; i < POWERS; ++i) o->plan.at[n++] = (uint8_t)(o->plan.single ? POWER_ITEM + i : POWER);
    for (unsigned i = 0; i < WORLD_STAGES; ++i) o->plan.at[n++] = (uint8_t)(STAGE_ITEM + i);
    for (unsigned i = 0; i < 2 * TRAPS; ++i) o->plan.at[n++] = (uint8_t)(TRAP_ITEM + i % TRAPS);
    for (unsigned i = 0; i < 20; ++i) o->plan.at[n++] = (uint8_t)(FOREIGN + i % 2);
    while (n < PLACES_WITH_CLEARS) o->plan.at[n++] = (uint8_t)roll(POWER);
    for (unsigned i = PLACES_WITH_CLEARS - 1; i; --i) {
        const unsigned j = roll(i + 1);
        const uint8_t kept = o->plan.at[i];
        o->plan.at[i] = o->plan.at[j];
        o->plan.at[j] = kept;
    }
}

/* Against the same run without a stage. Boxes are filled in another order
 * where something waited for room, so consumables are counted. */
static void compare(const Progress *now, const Progress *want, unsigned place)
{
    unsigned have[REWARDS] = {0}, should[REWARDS] = {0};
    const Share *a = &now->share, *b = &want->share;
    for (int box = 0; box < BOXES; ++box)
        for (int i = 0; i < SLOTS; ++i) {
            if (now->box[box][i] != NO_ITEM) ++have[reward_of_item(now->box[box][i])];
            if (want->box[box][i] != NO_ITEM) ++should[reward_of_item(want->box[box][i])];
        }
    for (int i = 0; i < FIRST_KEY; ++i) {
        have[i] += a->owed[i];
        should[i] += b->owed[i];
    }
    expect(!memcmp(have, should, sizeof have), "consumables", place);
    expect(now->powers == want->powers && a->have == b->have && !memcmp(a->order, b->order, sizeof a->order), "powers", place);
    expect(a->keys == b->keys && a->stages == b->stages, "what opens something", place);
    expect(now->lives == want->lives && now->sparks == want->sparks, "lives and ice", place);
    expect(!memcmp(a->given, b->given, sizeof a->given) && !memcmp(now->collected, want->collected, sizeof now->collected), "places", place);
}

/* The game itself decides with these words. */
static void check_powers(Stage *s, unsigned place)
{
    const Progress *run = &run_state(s)->run;
    PowerWord words[POWER_WORDS];
    image_power_words(run->share.order, words);
    for (unsigned i = 0; i < POWER_WORDS; ++i) expect(word_at(stage_machine(s), words[i].at - 0xc00) == words[i].now, "a power's place in the code", place);
}

static void receive(Stage *s, const Plan *plan, Progress *shadow, Reward reward, int place)
{
    for (int i = 0; i < 300 && !randomizer_ready(s); ++i) step(s, 0);
    expect(randomizer_ready(s), "never ready", 0);
    const int a = randomizer_receive(s, reward, place), b = run_receive(shadow, plan, reward, place);
    expect((a < 0) == (b < 0), "news", place < 0 ? 0 : (unsigned)place);
    step(s, 0);
}

/* Each trap in turn, and somebody else's death. */
static void misfortune(Stage *s, const Plan *plan, Progress *shadow)
{
    Machine *m = stage_machine(s);
    if (!settle(s, 600)) return;
    mortal = true;
    put16(m, word_at(m, PLAYER) + 0x654, 160);
    receive(s, plan, shadow, (Reward)(TRAP_ITEM + TRAP_VITALITY), -1);
    for (int i = 0; i < 20; ++i) step(s, 0);
    const int health = (int16_t)half_at(m, word_at(m, PLAYER) + 0x654);
    if (health < 60 || health > 80) fprintf(stderr, "  health %d after the drain\n", health), ++failures;
    mortal = false;
    receive(s, plan, shadow, (Reward)(TRAP_ITEM + TRAP_REVERSED), -1);
    for (int i = 0; i < 20; ++i) step(s, 0);
    const Word hero = word_at(m, ACTOR), before = word_at(m, hero + 0x2c);
    for (int i = 0; i < 25; ++i) step(s, LEFT);
    const Signed moved = (Signed)(word_at(m, hero + 0x2c) - before);
    if (!run_state(s)->reversed || moved < 0) fprintf(stderr, "  left goes %d with reversed controls\n", moved), ++failures;
    for (int i = 0; i < 2000; ++i) step(s, 0); /* with those that lay here */
    if (run_state(s)->reversed) fprintf(stderr, "  the controls stay reversed\n"), ++failures;

    if (!settle(s, 600)) return;
    const Progress was = run_state(s)->run;
    mortal = true;
    randomizer_kill(s);
    unsigned steps = 0;
    while (run_state(s)->run.falls == was.falls && steps < 900 && step(s, 0)) ++steps;
    mortal = false;
    const Progress *now = &run_state(s)->run;
    if (now->falls != was.falls + 1 || now->share.mourned != was.share.mourned + 1 || now->share.doomed)
        fprintf(stderr, "  a shared death: falls %u to %u, mourned %u, after %u steps\n", was.falls, now->falls, now->share.mourned, steps), ++failures;
    for (int i = 0; i < 300; ++i) step(s, 0);
    if (!settle(s, 1500)) fprintf(stderr, "  no new life after a shared death\n"), ++failures;
    if (run_state(s)->run.lives != was.lives - 1) fprintf(stderr, "  lives %d to %d\n", was.lives, run_state(s)->run.lives), ++failures;
    shadow->lives = run_state(s)->run.lives;
}

static void network(unsigned number)
{
    RunOptions o;
    char error[96];
    deal(&o, number);
    Randomizer *r = randomizer_open(rom, &o, NULL, error, sizeof error);
    if (!r) {
        fprintf(stderr, "network %u: %s\n", number, error);
        ++failures;
        return;
    }
    const Plan *plan = randomizer_plan(r);
    static Progress run, shadow;
    run_new(&o, &run);
    shadow = run;
    for (unsigned k = 0; k < WORLD_STAGES; ++k) {
        const WorldStage *stage = &world_stages[k];
        Stage *s = randomizer_play(r, &run, stage->number);
        unsigned taken = 0, first = failures;
        if (!settle(s, 1500)) expect(false, *stage_error(s) ? stage_error(s) : "no entry", stage->first);
        if (plan->single) check_powers(s, stage->first);
        /* What others found meanwhile, also where this player goes later. */
        for (int i = 0; i < 4; ++i) {
            const unsigned place = roll(PLACES_WITH_CLEARS);
            if ((int)plan->at[place] < TRAP_ITEM) receive(s, plan, &shadow, plan->at[place], (int)place);
        }
        receive(s, plan, &shadow, (Reward)roll(plan->single ? POWER : POWER + 1), -1);
        compare(&run_state(s)->run, &shadow, stage->first);
        for (unsigned i = stage->first; i < stage->first + stage->count && !*stage_error(s); ++i) {
            if (run_has(&run_state(s)->run, i)) continue;
            if (!take(s, i)) {
                expect(false, "not taken", i);
                /* As if he had. The rest can still be compared. */
                run_find(&shadow, plan, i);
                randomizer_empty(s, shadow.collected);
                continue;
            }
            ++taken;
            run_find(&shadow, plan, i);
            /* The server says the same once more. */
            if ((int)plan->at[i] < FOREIGN) {
                expect(randomizer_receive(s, plan->at[i], (int)i) == -1, "twice", i);
                step(s, 0);
            }
            compare(&run_state(s)->run, &shadow, i);
            if (plan->single) check_powers(s, i);
        }
        if (k == number % 4 && failures == first) misfortune(s, plan, &shadow);
        run = run_state(s)->run;
        printf("network %u %-9s %2u of %2u, %u failures\n", number, stage->name, taken, stage->count, failures - first);
        fflush(stdout);
        stage_close(s);
        /* What had no room comes once there is some. */
        memset(run.box[0], NO_ITEM, sizeof run.box[0]);
        memset(shadow.box[0], NO_ITEM, sizeof shadow.box[0]);
    }
    printf("network %u: powers %u, keys %x, lives %d, traps %u %u %u\n", number, run.powers, run.share.keys, run.lives, run.share.traps[0], run.share.traps[1], run.share.traps[2]);
    randomizer_close(r);
}

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (!f || fread(rom, 1, sizeof rom, f) != ROM_SIZE) return 2;
    fclose(f);
    if (argc > 2 && !strcmp(argv[2], "network")) {
        const unsigned from = argc > 3 ? (unsigned)atoi(argv[3]) : 0, many = argc > 4 ? (unsigned)atoi(argv[4]) : 1;
        for (unsigned i = from; i < from + many; ++i) network(i);
        printf("%u failures\n", failures);
        return failures != 0;
    }
    doors();
    const unsigned first = argc > 2 ? (unsigned)atoi(argv[2]) : 0, count = argc > 3 ? (unsigned)atoi(argv[3]) : 1;
    for (unsigned i = first; i < first + count; ++i) sweep(i);
    printf("%u failures\n", failures);
    return failures != 0;
}
