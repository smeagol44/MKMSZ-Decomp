/* Private paired machines. The first runs the original instructions only, the
 * second recovered C on host stacks. Each keeps its own state: nothing passes
 * from the first to the second. After every step they must agree on
 *   - all of memory outside the stacks (see stack()), except for a pair of
 *     words that both point into the same thread's stack (see same_stack()),
 *   - the stage's own state,
 *   - what a reused thread can find: the callee-saved
 *     registers in every thread's record and the stack words of
 *     leftovers.tsv in every thread's stack.
 * Every read of a register or stack word that nobody set is observed in both
 * machines and paired. One that has no partner fails, and so does one whose
 * value differs and is used.
 *
 *   --stacks    also require equal frames of suspended threads. Words that
 *               layouts.tsv gives up (`loose`) can differ there.
 *   --oracle    pass the first machine's words to such reads instead. This
 *               finds causes and proves nothing about play. =TEXT limits it.
 *
 * Unlike a compared call this covers code that waits, creates or ends
 * threads. Requires the owner's image; prints addresses and counts. */
#ifndef _WIN32
#define _XOPEN_SOURCE 700
#endif
#include "cartridge.h"
#include "generated_play.h"
#include "guest.h"
#include <byward/context.h>
#include <stdio.h>
#include <stdlib.h>

enum {
    THREAD_RECORDS = 0xeed80,
    THREAD_COUNT = 65,
    THREAD_SIZE = 0x720,
    THREAD_STACK = 8, /* saved context, then the stack that grows down to it */
    THREAD_STACK_END = 0x628,
    STACK_SIZE = 0x620,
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

/* Not compared: the host's stacks from 7a0000, the scheduler's saved context,
 * and in each of the 65 thread records the saved context and stack. */
static bool stack(unsigned at)
{
    if (at >= HOST_STACKS || at - SCHEDULER_CONTEXT < 48 || machine_aside(&mkmsz_host.map, at)) return true;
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
static unsigned compare(const Machine *a, Machine *b, bool print, bool copy)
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

/* The frames of suspended threads, from the stack pointer to the stack's end. */
static struct {
    unsigned long long words, differ;
    bool print; /* a difference fails */
} frames;
static unsigned suspended(Machine *a, Machine *b, bool print)
{
    unsigned count = 0;
    for (unsigned n = 0; n < THREAD_COUNT; n++) {
        const Word record = 0x80000000u + THREAD_RECORDS + n * THREAD_SIZE + THREAD_STACK, end = record + STACK_SIZE;
        const Word sp = word_at(a, record + 4);
        if (sp != word_at(b, record + 4) || sp < record + 48 || sp >= end || sp & 3) continue;
        for (Word at = sp; at < end; at += 4) {
            const Word x = word_at(a, at), y = word_at(b, at);
            if (!print) frames.words++;
            if (x == y) continue;
            if (print && count < REPORT)
                printf("  thread %u waits at %08x with sp %08x, sp+%u original %08x native %08x\n", n, word_at(a, record),
                       sp, at - sp, x, y);
            ++count;
        }
        if (!print || !count) continue;
        printf("  return addresses there:");
        for (Word at = sp; at < end; at += 4) {
            const Word to = word_at(a, at), in = to - 0x80000400u;
            if (in < 0x310000 && !(to & 3) && word_at(a, to - 8) >> 26 == 3) printf(" sp+%u %08x", at - sp, to);
        }
        puts("");
        return count;
    }
    return count;
}

/* What a thread leaves in its record for the next one there. */
static unsigned remains(Machine *a, Machine *b, bool print)
{
    unsigned count = 0;
    for (unsigned n = 0; n < THREAD_COUNT; n++) {
        Word record = 0x80000000u + THREAD_RECORDS + n * THREAD_SIZE + THREAD_STACK, end = record + STACK_SIZE;
        /* ra, sp, fp, gp, s0-s7. The first two tell where a thread waits. */
        for (unsigned at = 8; at < 48; at += 4) {
            Word x = word_at(a, record + at), y = word_at(b, record + at);
            if (at == 12 || x == y) continue;
            if (print && count < REPORT) printf("  thread %u saved word %u original %08x native %08x\n", n, at / 4, x, y);
            ++count;
        }
        for (unsigned k = 0; k < lift_module.leftovers; k++) {
            const LiftLeftover *e = &lift_module.leftover[k];
            if (!e->shared || e->place > 0) continue;
            for (unsigned i = 0; i < e->size; i += 4) {
                Word at = end + (Word)e->place + i, x = word_at(a, at), y = word_at(b, at);
                if (x == y) continue;
                if (print && count < REPORT) printf("  thread %u %s original %08x native %08x\n", n, e->name, x, y);
                ++count;
            }
        }
    }
    return count;
}

/* Reads of registers or stack words that nothing had set. Those words are
 * inputs, like the contents of uninitialized memory. */
enum { READS = 4096, KINDS = 64 };
typedef struct {
    unsigned index;
    Word words[8];
} Read;
static struct {
    Read queue[READS];
    unsigned head, tail;
    unsigned long long reads[KINDS], differ[KINDS], kept[KINDS], unpaired, wrong;
    bool list, oracle[KINDS];
    unsigned step;
} left;

static void words_of(Machine *s, const LiftLeftover *e, Word *words)
{
    if (e->place > 0)
        words[0] = s->cpu.r[e->place];
    else
        for (unsigned i = 0; i < e->size / 4; i++)
            words[i] = word_at(s, s->cpu.r[29] + (Word)e->place + 4 * i);
}

static bool starts(const LiftLeftover *e, const Machine *s, Word pc)
{
    return e->start == pc && (!e->bank || e->bank == s->bank);
}

static void observe(void *context, Machine *s, Word pc)
{
    (void)context;
    for (unsigned k = 0; k < lift_module.leftovers; k++) {
        if (!starts(&lift_module.leftover[k], s, pc)) continue;
        if (left.tail - left.head == READS) {
            ++left.unpaired;
            return;
        }
        Read *r = &left.queue[left.tail++ % READS];
        r->index = k;
        words_of(s, &lift_module.leftover[k], r->words);
    }
}

/* Pairs a read of the second machine. True if the words are the same. */
static bool pair(unsigned k, Word *words, unsigned n)
{
    ++left.reads[k];
    /* Within one function the order can differ. Take the first of its kind. */
    unsigned i = left.head;
    while (i < left.tail && left.queue[i % READS].index != k)
        ++i;
    if (i == left.tail) {
        if (!left.unpaired++) printf("step %u: %s has no original read\n", left.step, lift_module.leftover[k].name);
        return false;
    }
    Read *r = &left.queue[i % READS];
    bool same = !memcmp(r->words, words, 4 * n);
    if (!same) {
        if (++left.differ[k] <= REPORT && left.list) {
            printf("  step %u %s", left.step, lift_module.leftover[k].name);
            for (unsigned w = 0; w < n; w++)
                printf(" %x/%x", r->words[w], words[w]);
            puts("");
        }
        if (left.oracle[k]) memcpy(words, r->words, 4 * n);
    }
    r->index = ~0u;
    while (left.head < left.tail && left.queue[left.head % READS].index == ~0u)
        ++left.head;
    return same;
}

static void incoming(void *context, unsigned k, Word *words, unsigned n)
{
    (void)context;
    pair(k, words, n);
}

/* The second machine runs the original instructions of a reader. */
static void interpreted(void *context, Machine *s, Word pc)
{
    (void)context;
    for (unsigned k = 0; k < lift_module.leftovers; k++) {
        Word words[8];
        if (!starts(&lift_module.leftover[k], s, pc)) continue;
        ++left.kept[k];
        words_of(s, &lift_module.leftover[k], words);
        if (pair(k, words, lift_module.leftover[k].size / 4)) continue;
        /* v0, v1 and the like come from the caller's own code, which may be
         * native here. The readers of those use them only for arguments that
         * no call passes. */
        int place = lift_module.leftover[k].place;
        if (place > 0 && place < 16) continue;
        if (!left.wrong++) printf("step %u: %s differs\n", left.step, lift_module.leftover[k].name);
    }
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
    bool resync = false, entered = false, turn = false;
    for (int i = 2; i < argc; i++) {
        if (!strcmp(argv[i], "--temple"))
            mode = TEMPLE_REGRESSION, steps = TAPE_LENGTH;
        else if (!strcmp(argv[i], "--stacks"))
            frames.print = true;
        else if (!strcmp(argv[i], "--resync"))
            resync = true, limit = 40;
        else if (!strncmp(argv[i], "--oracle", 8)) /* all, or =part of a name */
            for (unsigned k = 0; k < lift_module.leftovers && k < KINDS; k++)
                left.oracle[k] |= !argv[i][8] || strstr(lift_module.leftover[k].name, argv[i] + 9) != NULL;
        else if (!strcmp(argv[i], "--list-leftovers")) /* original/native */
            left.list = true;
        else if (!strcmp(argv[i], "--shared"))
            mode = CAMPAIGN_LIVE, steps = 1300;
        else if (!strcmp(argv[i], "--entered")) /* from the stage before: save menu and story first */
            entered = true, mode = CAMPAIGN_LIVE;
        else if (!strcmp(argv[i], "--turn")) /* pages at once */
            turn = true;
        else if (sscanf(argv[i], "--steps=%u", &steps) + sscanf(argv[i], "--stage=%u", &number) +
                     sscanf(argv[i], "--retry=%u", &retry) + sscanf(argv[i], "--limit=%u", &limit) +
                     sscanf(argv[i], "--seed=%u", &seed) <
                 1)
            return 2;
    }
    set("BYWARD_LIFT=off");
    set("BYWARD_THREADS=off");
    Stage *first = campaign_start(rom, ROM_SIZE, number, retry, 2, mode);
    set("BYWARD_LIFT=on");
    set("BYWARD_THREADS=on");
    Stage *second = campaign_start(rom, ROM_SIZE, number, retry, 2, mode);
    if (!first || !second || *stage_error(first) || *stage_error(second)) {
        fprintf(stderr, "%s %s\n", stage_error(first), stage_error(second));
        return 1;
    }
    if (lift_module.leftovers > KINDS) return 2;
    Machine *a = stage_machine(first), *b = stage_machine(second);
    if (entered) a->ram[0x291c0c] = b->ram[0x291c0c] = 0;
    a->lift.observe = observe;
    b->lift.incoming = incoming;
    b->lift.observe = interpreted;
    /* A host service at the entry replaces the call and its reads. */
    for (unsigned k = 0; k < lift_module.leftovers; k++) {
        unsigned at = (lift_module.leftover[k].start - 0x80000000u) / 4;
        if (!a->hooks[at]) a->hooks[at] = OBSERVE_HOOK;
        if (!b->hooks[at]) b->hooks[at] = OBSERVE_HOOK;
    }
    stage_listen(first, discard, NULL);
    stage_listen(second, discard, NULL);
    unsigned failures = 0, i = 0;
    uint16_t play = 0;
    bool drawn = seed != 0;
    for (; i < steps && failures < limit; i++) {
        uint16_t pad = drawn ? generated_pad(&seed, &held, &play) : campaign_pad(i);
        if (turn && stage_reading(second)) pad = i % 4 < 2 ? 2 : 0;
        left.step = i + 1;
        bool x = stage_step(first, pad), y = stage_step(second, pad);
        for (; left.head < left.tail; left.head++) {
            unsigned k = left.queue[left.head % READS].index;
            if (k != ~0u && !left.unpaired++) printf("step %u: %s has no second read\n", i + 1, lift_module.leftover[k].name);
        }
        if (!x || !y) {
            printf("step %u: %s | %s\n", i + 1, stage_error(first), stage_error(second));
            return 1;
        }
        StageState p = *stage_state(first), q = *stage_state(second);
        p.projected = q.projected = p.entries = q.entries = 0;
        bool state = memcmp(&p, &q, sizeof(p)) || a->bank != b->bank ||
                     memcmp(first->host.file_address, second->host.file_address, sizeof(first->host.file_address)) ||
                     memcmp(first->host.sound_seed, second->host.sound_seed, sizeof(first->host.sound_seed));
        unsigned words = compare(a, b, false, false);
        unsigned found = remains(a, b, false), live = suspended(a, b, false);
        frames.differ += live;
        if (live && frames.print) {
            printf("step %u: %u words in frames\n", i + 1, live);
            suspended(a, b, true);
            ++failures;
        }
        if (state || words || found) {
            printf("step %u: %u words, %u of a thread's remains%s\n", i + 1, words, found, state ? ", stage state" : "");
            compare(a, b, true, resync);
            if (found) remains(a, b, true);
            ++failures;
        }
    }
    ContextStats c = context_stats(b);
    printf("stage %d ended %d lives %d ", stage_state(second)->stage, stage_state(second)->ended, stage_state(second)->lives);
    printf("steps %u differing %u native calls %llu, %u stacks, %llu switches, %llu starts, %llu restarts\n", i,
           failures, lift_stats(b).calls, c.stacks, c.switches, c.started, c.restarted);
    LiftStats lifted = lift_stats(b);
    unsigned long long unassigned = lifted.leftovers;
    for (unsigned k = 0; unassigned && k < 8 && *lifted.leftover[k]; k++)
        printf("  unassigned %s\n", lifted.leftover[k]);
    for (unsigned k = 0; k < lift_module.leftovers; k++) {
        unsigned long long used = b->lift.used[k];
        if (!left.reads[k]) continue;
        bool wrong = left.differ[k] && used && !left.oracle[k];
        left.wrong += wrong;
        printf("  %s: %llu reads, %llu in the interpreter, %llu differ", lift_module.leftover[k].name, left.reads[k],
               left.kept[k], left.differ[k]);
        if (lift_module.leftover[k].place > 0) printf(", %llu used", used);
        puts(wrong ? ", WRONG" : "");
    }
    for (unsigned k = 0; k < lift_module.entries; k++)
        if (b->lift.declined[k]) printf("  interpreted %s: %llu\n", lift_module.entry[k].name, b->lift.declined[k]);
    printf("%llu words in frames of suspended threads, %llu differ\n", frames.words, frames.differ);
    printf("unpaired reads %llu, unassigned reads %llu, wrong reads %llu\n", left.unpaired, unassigned, left.wrong);
    stage_close(first);
    stage_close(second);
    free(rom);
    return failures || left.unpaired || unassigned || left.wrong;
}
