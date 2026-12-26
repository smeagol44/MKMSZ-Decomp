/* Private. Run the real pool initialization, allocation, removal and
 * scheduler on a disposable game. Deliberately exhaust both lists. */
#include "build.h"
#include "cartridge.h"
#include "run.h"
#include <byward/context.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d: %s\n", __LINE__, #x); return false; } } while (0)
#define VA(x) (0x80000000u + (x))
enum {
    ACTORS = 0x111c98, FREE_ACTORS = 0x2d0e34, NEW_ACTOR = 0x245a4, INSERT = 0x24650, REMOVE = 0x24b00,
    CONTROLLERS = 0x111eac, FREE_CONTROLLERS = 0x111dc8, COUNT = 0x2c1a86, CURRENT = 0x2ece20,
    CLONE = 0x2830c, DISPATCH = 0x28610, WAIT = 0x28794, EXIT_JOB = 0x28564
};

static Word call(Machine *s, Word entry, Word a, Word b)
{
    return stage_call_idle(s, VA(entry), a, b);
}

static bool actors(Machine *s, bool legacy)
{
    Word extra = 0;
    for (unsigned pass = 0; pass < 3; ++pass) {
        call(s, ACTOR_RESET, 0, 0);
        Word list[160], count = legacy ? 80 : 160;
        for (Word i = 0; i < count; ++i) {
            Word before = word_at(s, FREE_ACTORS);
            CHECK((before == 0) == (i == 80));
            act_request(s, ACTOR_POOL);
            Word a = call(s, NEW_ACTOR, 0, 0);
            if (before) CHECK(before == a);
            if (i < 80) CHECK(a == VA(0x10bd20) + i * 0x118);
            if (i == 80 && !pass) extra = a;
            if (i >= 80) CHECK(extra >= VA(RAM_SIZE) && a == extra + (i - 80) * 0x118);
            CHECK(half_at(s, a + 0x90) == 0xffff);
            list[i] = a;
            call(s, INSERT, a, VA(ACTORS));
        }
        CHECK(!word_at(s, FREE_ACTORS) && !call(s, NEW_ACTOR, 0, 0));
        Word a = word_at(s, ACTORS);
        for (Word i = 0; i < count; ++i) {
            CHECK(a == list[i]); /* stable ties */
            a = word_at(s, a);
        }
        CHECK(!a);
        for (Word i = 0; i < count; ++i) call(s, REMOVE, list[i], VA(ACTORS));
        CHECK(!word_at(s, ACTORS));
        for (Word i = count; i-- > 0;) CHECK(call(s, NEW_ACTOR, 0, 0) == list[i]);
        CHECK(!call(s, NEW_ACTOR, 0, 0));
        if (legacy) {
            act_request(s, ACTOR_POOL);
            CHECK(!call(s, NEW_ACTOR, 0, 0));
        }
    }
    return true;
}

static bool processes(Machine *s, bool legacy)
{
    /* A test job in unused core memory. Every job waits, then exits by
     * the original routine. Both the scheduler and wait are recovered. */
    const Word worker = VA(ACT_DISPATCH + ACT_SIZE);
    const Word program[] = {0x0c000000 | (WAIT >> 2), 0x24040001, 0x08000000 | (EXIT_JOB >> 2), 0};
    for (unsigned i = 0; i < 4; ++i) put32(s, worker + 4 * i, program[i]);
    Word count = legacy ? 65 : 130;
    Word records[130];
    call(s, CONTROLLER_RESET, 0, 0);
    for (Word i = 0; i < count; ++i) {
        Word before = word_at(s, FREE_CONTROLLERS);
        CHECK((before == 0) == (i == 65));
        act_request(s, CONTROLLER_POOL);
        Word c = call(s, CLONE, 0x400, worker);
        CHECK(c && (!before || before == c));
        if (i < 65) CHECK(c == VA(0xeed80) + i * 0x720);
        else CHECK(c >= VA(RAM_SIZE));
        CHECK(word_at(s, CONTROLLERS) == c && word_at(s, c + 12) == c + 0x628);
        CHECK(word_at(s, c) == (i ? records[i - 1] : 0));
        records[i] = c;
    }
    CHECK(!word_at(s, FREE_CONTROLLERS) && !call(s, CLONE, 0x400, worker));
    if (legacy) {
        act_request(s, CONTROLLER_POOL);
        CHECK(!word_at(s, FREE_CONTROLLERS));
    }
    CHECK(half_at(s, COUNT) == count);
    call(s, DISPATCH, 0, 0);
    CHECK(half_at(s, COUNT) == count);
    for (Word i = 0; i < count; ++i) CHECK(word_at(s, records[i] + 8) != worker);
    printf("%u suspended processes, %u host stacks\n", count, context_stats(s).stacks);
    call(s, DISPATCH, 0, 0);
    CHECK(!word_at(s, CONTROLLERS) && !half_at(s, COUNT));
    Word c = word_at(s, FREE_CONTROLLERS);
    for (Word i = 0; i < count; ++i) {
        CHECK(c == records[i]);
        c = word_at(s, c);
    }
    CHECK(!c);
    put32(s, CURRENT, VA(CONTROLLERS));
    CHECK(call(s, CLONE, 0x400, worker) == records[0]);
    return true;
}

static bool exhausted(Machine *s)
{
    if (setjmp(s->trap)) return strstr(s->error, "native pool exhausted") != NULL;
    act_request(s, ACTOR_POOL);
    return false;
}

static bool pressure(Stage *stage, volatile bool legacy)
{
    Machine *s = stage_machine(stage);
    if (setjmp(s->trap)) {
        fprintf(stderr, "%s\n", s->error);
        return false;
    }
    s->budget = 60000000;
    CHECK(actors(s, legacy) && processes(s, legacy));
    CHECK(!s->lift.mismatches);
    return legacy || exhausted(s);
}

static uint8_t image[ROM_SIZE + 1];
int main(int argc, char **argv)
{
    FILE *f = argc == 3 ? fopen(argv[1], "rb") : NULL;
    if (!f || fread(image, 1, sizeof image, f) != ROM_SIZE) return 2;
    fclose(f);
    /* A valid data address cannot become an instruction hook. */
    const ExtensionHook hook = {VA(RAM_SIZE), 0};
    const Extension invalid = {.hooks = &hook, .hook_count = 1};
    Stage *bad = campaign_extend(image, ROM_SIZE, 0, 0, 2, NULL, false, &invalid);
    if (!bad || !strstr(stage_error(bad), "extension hook")) return 1;
    stage_close(bad);
    char error[SOUL_REASON];
    Character *c = character_open(argv[2], error);
    if (!c) return fprintf(stderr, "%s\n", error), 1;
    for (int legacy = 1; legacy >= 0; --legacy) {
        Extras x = {.character = c, .rival = c, .voice = -1, .original_pools = legacy != 0};
        Randomizer *r = randomizer_open(image, NULL, &x, error, sizeof error);
        if (!r) return fprintf(stderr, "%s\n", error), 1;
        for (int session = 0; session < 2; ++session) {
            Stage *stage = randomizer_tell(r, 2, NULL, false);
            if (!stage || *stage_error(stage)) return fprintf(stderr, "stage: %s\n", stage_error(stage)), 1;
            if (!pressure(stage, legacy != 0)) return 1;
            stage_close(stage);
        }
        randomizer_close(r);
    }
    character_close(c);
    puts("Stock and expanded exhaustion, ordering, reuse, reset, suspension and exit passed");
    return 0;
}
