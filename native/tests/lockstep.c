/* Private paired machines. The first runs the original instructions only, the
 * second everything recovered C and host stacks can take. After every step
 * their whole memory must agree, except stacks and saved thread contexts,
 * whose contents belong to a compiler and not to the game. Unlike a compared
 * call this covers code that waits, creates or ends threads. Requires the
 * owner's image; prints addresses and counts. */
#ifndef _WIN32
#define _XOPEN_SOURCE 700
#endif
#include "context.h"
#include "lift_runtime.h"
#include <stdio.h>
#include <stdlib.h>

enum {
    THREAD_RECORDS = 0xeed80,
    THREAD_COUNT = 65,
    THREAD_SIZE = 0x720,
    THREAD_STACK = 8, /* saved context, then the stack that grows down to it */
    THREAD_STACK_END = 0x628,
    SCHEDULER_CONTEXT = 0x2e71f8,
    HOST_STACKS = 0x7a0000, /* the frame loop, host calls and sound constructors */
    REPORT = 24
};

static void discard(void *context, const Sound *event)
{
    (void)context;
    (void)event;
}

static void set(const char *text)
{
    static char pair[4][64];
    static unsigned used;
    char *p = pair[used++ % 4];
    snprintf(p, sizeof(pair[0]), "%s", text);
#ifdef _WIN32
    _putenv(p);
#else
    putenv(p);
#endif
}

static bool stack(unsigned at)
{
    if (at >= HOST_STACKS || at - SCHEDULER_CONTEXT < 48) return true;
    unsigned in = at - THREAD_RECORDS;
    return at >= THREAD_RECORDS && in < THREAD_COUNT * THREAD_SIZE && in % THREAD_SIZE >= THREAD_STACK &&
           in % THREAD_SIZE < THREAD_STACK_END;
}

/* A record can point at a local of a suspended thread. The two compilers
 * place that local differently in the same thread's stack. */
static bool same_stack(Word x, Word y)
{
    if (x < 0x80000000u || y < 0x80000000u || !stack(x - 0x80000000u) || !stack(y - 0x80000000u)) return false;
    unsigned i = x - 0x80000000u - THREAD_RECORDS, j = y - 0x80000000u - THREAD_RECORDS;
    return i / THREAD_SIZE == j / THREAD_SIZE || (x >= 0x80000000u + HOST_STACKS && y >= 0x80000000u + HOST_STACKS);
}

/* Differing words outside stacks. */
static unsigned compare(const Stage *a, Stage *b, bool print, bool copy)
{
    unsigned count = 0;
    for (unsigned page = 0; page < RAM_SIZE; page += 4096) {
        if (!memcmp(a->ram + page, b->ram + page, 4096)) continue;
        for (unsigned at = page; at < page + 4096; at += 4) {
            Word x = big32(a->ram + at), y = big32(b->ram + at);
            if (x == y || stack(at) || same_stack(x, y)) continue;
            if (print && count < REPORT) {
                printf("  %08x original %08x native %08x", 0x80000000u + at, x, y);
                unsigned in = at - THREAD_RECORDS;
                if (at >= THREAD_RECORDS && in < THREAD_COUNT * THREAD_SIZE)
                    printf(" thread %u +%x", in / THREAD_SIZE, in % THREAD_SIZE);
                puts("");
            }
            ++count;
            if (copy) memcpy(b->ram + at, a->ram + at, 4);
        }
    }
    return count;
}

/* Some originals read registers or stack words that nothing had set for them.
 * Those words are inputs, like the contents of uninitialized memory. This
 * passes the first machine's words to the second and counts where the second
 * would have used others. With --own-leftovers it keeps its own. */
enum { READS = 4096, KINDS = 64 };
typedef struct {
    unsigned index;
    Word words[8];
} Read;
static struct {
    Read queue[READS];
    unsigned head, tail;
    unsigned long long reads[KINDS], differ[KINDS];
    bool list, own[KINDS];
    unsigned step;
} left;

static void observe(void *context, Stage *s, Word pc)
{
    (void)context;
    for (unsigned k = 0; k < lift_leftover_total; k++) {
        const LiftLeftover *e = &lift_leftovers[k];
        if (e->start != pc || (e->overlay && e->overlay != s->overlay)) continue;
        Read *r = &left.queue[left.tail++ % READS];
        r->index = k;
        if (e->place > 0)
            r->words[0] = s->cpu.r[e->place];
        else
            for (unsigned i = 0; i < e->size / 4; i++)
                r->words[i] = word_at(s, s->cpu.r[29] + (Word)e->place + 4 * i);
    }
}

static void incoming(void *context, unsigned k, Word *words, unsigned n)
{
    (void)context;
    ++left.reads[k];
    /* Within one function the order can differ. Take the first of its kind. */
    unsigned i = left.head;
    while (i < left.tail && left.queue[i % READS].index != k)
        ++i;
    if (i == left.tail) {
        printf("  %s has no original read\n", lift_leftovers[k].name);
        return;
    }
    Read *r = &left.queue[i % READS];
    if (memcmp(r->words, words, 4 * n)) {
        if (++left.differ[k] <= REPORT && left.list) {
            printf("  step %u %s", left.step, lift_leftovers[k].name);
            for (unsigned w = 0; w < n; w++)
                printf(" %x/%x", r->words[w], words[w]);
            puts("");
        }
        if (!left.own[k]) memcpy(words, r->words, 4 * n);
    }
    r->index = ~0u;
    while (left.head < left.tail && left.queue[left.head % READS].index == ~0u)
        ++left.head;
}

/* Generated play for stages and situations outside the tape: mostly moving
 * towards the exit, with attacks, jumps, blocks, turns, items and pauses. */
static uint16_t generated(unsigned *state, unsigned *left_steps, uint16_t *pad)
{
    if (*left_steps) {
        --*left_steps;
        return *pad;
    }
    *state = *state * 1664525u + 1013904223u;
    unsigned x = *state >> 8;
    *left_steps = 2 + (x & 15) * (1 + (x >> 4 & 3));
    *pad = x & 0x300 ? 0x2004 : x & 0x400 ? 0 : 0x8000; /* right and run, rest, left */
    if (x & 0x800) *pad |= 1u << (x >> 12 & 15);
    if (x & 0x10000) *pad |= 1u << (x >> 17 & 15);
    return *pad;
}

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 2;
    fclose(f);
    unsigned seed = 0, held = 0, steps = CAMPAIGN_LENGTH, number = 0, retry = 0, limit = 1;
    StageMode mode = CAMPAIGN_REFERENCE;
    /* Copy the original's words after each report to find later causes. */
    bool resync = false;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--temple"))
            mode = TEMPLE_REGRESSION, steps = TAPE_LENGTH;
        else if (!strcmp(argv[i], "--resync"))
            resync = true, limit = 40;
        else if (!strncmp(argv[i], "--own-leftovers", 15)) /* all, or =part of a name */
            for (unsigned k = 0; k < lift_leftover_total && k < KINDS; k++)
                left.own[k] |= !argv[i][15] || strstr(lift_leftovers[k].name, argv[i] + 16) != NULL;
        else if (!strcmp(argv[i], "--list-leftovers")) /* original/native */
            left.list = true;
        else if (!strcmp(argv[i], "--shared"))
            mode = CAMPAIGN_LIVE, steps = 1300;
        else if (sscanf(argv[i], "--steps=%u", &steps) + sscanf(argv[i], "--stage=%u", &number) +
                     sscanf(argv[i], "--retry=%u", &retry) + sscanf(argv[i], "--limit=%u", &limit) +
                     sscanf(argv[i], "--seed=%u", &seed) <
                 1)
            return 2;
    }
    set("AURORA_LIFT=off");
    set("AURORA_THREADS=off");
    Stage *a = campaign_start(rom, ROM_SIZE, number, retry, 2, mode);
    set("AURORA_LIFT=on");
    set("AURORA_THREADS=on");
    Stage *b = campaign_start(rom, ROM_SIZE, number, retry, 2, mode);
    if (!a || !b || *stage_error(a) || *stage_error(b)) {
        fprintf(stderr, "%s %s\n", stage_error(a), stage_error(b));
        return 1;
    }
    if (lift_leftover_total > KINDS) return 2;
    a->lift.observe = observe;
    b->lift.incoming = incoming;
    /* A host service at the entry replaces the call and its reads. */
    for (unsigned k = 0; k < lift_leftover_total; k++) {
        uint8_t *hook = &a->hooks[(lift_leftovers[k].start - 0x80000000u) / 4];
        if (!*hook) *hook = OBSERVE_HOOK;
    }
    stage_listen(a, discard, NULL);
    stage_listen(b, discard, NULL);
    unsigned failures = 0, i = 0;
    uint16_t play = 0;
    bool drawn = seed != 0;
    for (; i < steps && failures < limit; i++) {
        uint16_t pad = drawn ? generated(&seed, &held, &play) : campaign_pad(i);
        left.step = i + 1;
        bool x = stage_step(a, pad), y = stage_step(b, pad);
        left.head = left.tail = 0;
        if (!x || !y) {
            printf("step %u: %s | %s\n", i + 1, stage_error(a), stage_error(b));
            return 1;
        }
        StageState p = *stage_state(a), q = *stage_state(b);
        p.projected = q.projected = p.entries = q.entries = 0;
        bool state = memcmp(&p, &q, sizeof(p)) || a->overlay != b->overlay ||
                     memcmp(a->file_address, b->file_address, sizeof(a->file_address)) ||
                     memcmp(a->sound_seed, b->sound_seed, sizeof(a->sound_seed));
        unsigned words = compare(a, b, false, false);
        if (state || words) {
            printf("step %u: %u words%s\n", i + 1, words, state ? ", stage state" : "");
            compare(a, b, true, resync);
            ++failures;
        }
    }
    ContextStats c = context_stats(b);
    printf("stage %d ended %d lives %d ", stage_state(b)->stage, stage_state(b)->ended, stage_state(b)->lives);
    printf("steps %u differing %u native calls %llu, %u stacks, %llu switches, %llu starts, %llu restarts\n", i,
           failures, stage_lift(b).calls, c.stacks, c.switches, c.started, c.restarted);
    StageLift lifted = stage_lift(b);
    if (lifted.leftovers) printf("%llu unassigned reads\n", lifted.leftovers);
    for (unsigned k = 0; lifted.leftovers && k < 8 && *lifted.leftover[k]; k++)
        printf("  %s\n", lifted.leftover[k]);
    for (unsigned k = 0; k < lift_leftover_total; k++)
        if (left.reads[k])
            printf("  leftover %s: %llu reads, %llu differ\n", lift_leftovers[k].name, left.reads[k], left.differ[k]);
    stage_close(a);
    stage_close(b);
    free(rom);
    return failures != 0;
}
