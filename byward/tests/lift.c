/* The lifter (byward/lift/lift.py) and its runtime on synthetic recovered C
 * (tests/lift_fixture): O32 layout, bit fields, conversions, shifts, guest
 * frames, inlined helpers, structure copies, traps, indices beyond 32,
 * overlay gating and the comparison mode, including negative controls
 * against hand-written original instructions run by the real interpreter.
 * Also threads on host stacks, calls that pause for the host, evaluation
 * order, jumps through label tables, reads of words nobody set, held
 * functions and what the default mode leaves to the interpreter. */
#include "lifted.c"
#include <byward/context.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

enum { PLAY = 0x80000400u };

/* The host's side, reduced to one effect at PLAY that reports a0 and a1 after
 * some work on the private stack. */
enum { SAVE = 0x7ca64, RESUME = 0x7ca9c, CHANGE = 0x7caf8, RESTART = 0x7cb84 };
static unsigned events;
static bool service(Machine *s, Word pc)
{
    if (pc != PLAY) return false;
    const uint32_t effect[] = {s->cpu.r[4], s->cpu.r[5]};
    const Registers saved = s->cpu;
    const Word stack = s->host->map.side_stack;
    s->side = true;
    s->cpu.r[29] = stack - 16;
    put32(s, stack - 8, effect[1]);
    s->side = false;
    s->cpu = saved;
    if (machine_effect(s, effect, 2)) events += effect[0] == 6;
    return true;
}

static const MachineHost host = {
    .map = {.save = SAVE,
            .resume = RESUME,
            .change = CHANGE,
            .restart = RESTART,
            .threads = 0xeed80,
            .threads_end = 0x10bc20,
            .stack_size = 0x620,
            .host_stacks = 0x7a0000,
            .threads_aside = 0x500000,
            .host_aside = 0xe0000,
            .side_stack = 0x807b0000u},
    .service = service,
    .lifted = &lift_module,
};
static const unsigned total = sizeof(lift_table) / sizeof(*lift_table);

static void code(Machine *s, Word at, const Word *words, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        put32(s, at + 4 * i, words[i]);
}

/* One compared call from the interpreter; returns its mismatch count. */
static unsigned long long compared(Machine *s, Word pc)
{
    s->lift.mismatches = 0;
    s->lift.first_mismatch[0] = 0;
    if (setjmp(s->trap)) return ~0ull;
    s->cpu.r[29] = 0x807c0000u;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (!lift_service(s, pc)) return ~0ull;
    return s->lift.mismatches;
}

static bool traps(Machine *s, void (*entry)(Machine *))
{
    if (setjmp(s->trap)) return true;
    entry(s);
    return false;
}

static Word call(Machine *s, Word pc)
{
    if (setjmp(s->trap)) return 0xdeadbeefu;
    return lift_service(s, pc) ? s->cpu.r[2] : 0xbadu;
}

static unsigned long long used(const Machine *s, const char *name)
{
    unsigned k = 0;
    while (strcmp(lift_leftovers[k].name, name))
        ++k;
    return s->lift.used[k];
}

/* The words that one compared machine would feed the other. */
static unsigned reads;
static void feed(void *context, unsigned k, Word *words, unsigned n)
{
    (void)context;
    (void)k;
    ++reads;
    for (unsigned i = 0; i < n; i++)
        words[i] += 1000;
}

enum { DRIVER = 0x80001200u, WORKER = 0x80001300u, COUNTER = 0x80000f00u };

static void worker(Machine *s, Word entry)
{
    put32(s, WORKER, entry);
    put32(s, WORKER + 4, 0x80110000u);
    put32(s, COUNTER, 0);
}

/* What may run natively in a guest thread. The words come from old_word's row:
 * four bytes, 32 below the end of a thread's stack. */
static int leftovers(Machine *s)
{
    const Word at = 0x80000340u, sp = 0x80100000u;
    unsigned k = 0;
    while (lift_table[k].start != at)
        ++k;
    CHECK(lift_live(s, k));
    s->process = true;
    s->process_end = sp;
    struct {
        Word code[5];
        bool native;
        const char *what;
    } cases[] = {
        {{0x27bdffe0u, 0xafa20000u, 0x03e00008u, 0x27bd0020u, 0}, false, "a store of v0 at that word"},
        {{0x27bdffe0u, 0xafa20010u, 0x03e00008u, 0x27bd0020u, 0}, true, "a store of v0 above it"},
        {{0x27bdffc0u, 0xafa20010u, 0x03e00008u, 0x27bd0040u, 0}, true, "a store of v0 below it"},
        {{0x27bdffe0u, 0xafb00000u, 0x03e00008u, 0x27bd0020u, 0}, true, "saving s0 there"},
        {{0x27bdffe0u, 0x02008021u, 0xafb00000u, 0x03e00008u, 0x27bd0020u}, false, "storing s0 after a change"},
        {{0x27bdffe0u, 0x27a40000u, 0x03e00008u, 0x27bd0020u, 0}, false, "taking a local's address there"},
        {{0x27bdfff0u, 0x0040f809u, 0, 0x03e00008u, 0x27bd0010u}, false, "a call through a register"},
        {{0x27bdfff0u, 0x0c0002d0u, 0, 0x03e00008u, 0x27bd0010u}, true, "a call of self_switch"},
        {{0x27bdfff0u, 0x0c000e00u, 0, 0x03e00008u, 0x27bd0010u}, false, "a call of unknown code"},
    };
    unsigned cache = total * (176 / 8);
    for (unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        code(s, at, cases[i].code, 5);
        memset(s->lift.reach, 0, cache);
        if (lift_live(s, k) != cases[i].native) {
            fprintf(stderr, "%s\n", cases[i].what);
            return 1;
        }
        s->lift.every = true;
        CHECK(lift_live(s, k));
        s->lift.every = false;
    }
    /* Native execution makes the same saves. */
    code(s, at, cases[3].code, 5);
    memset(s->lift.reach, 0, cache);
    s->cpu.r[16] = 4711;
    put32(s, sp - 32, 1);
    put32(s, 0x80000e00u, 1234);
    CHECK(call(s, at) == 1234 && word_at(s, sp - 32) == 4711 && s->cpu.r[16] == 4711);
    /* An argument register that goes into its home in the caller's frame. */
    struct {
        Word code[5];
        bool native;
        const char *what;
    } homes[] = {
        {{0xafa40000u, 0x03e00008u, 0, 0, 0}, true, "storing a0 in its home"},
        {{0xe7ac0000u, 0x03e00008u, 0, 0, 0}, true, "storing f12 in its home"},
        {{0x27bdfff0u, 0xafa40010u, 0x03e00008u, 0x27bd0010u, 0}, true, "storing a0 in its home from a frame"},
        {{0x24840001u, 0xafa40000u, 0x03e00008u, 0, 0}, false, "storing a0 after a change"},
        {{0x46006300u, 0xe7ac0000u, 0x03e00008u, 0, 0}, false, "storing f12 after a change"},
        {{0x10800002u, 0, 0xafa40000u, 0x03e00008u, 0}, false, "storing a0 on one path"},
        {{0xafa80000u, 0x03e00008u, 0, 0, 0}, false, "storing t0 there"},
    };
    s->cpu.r[29] = sp - 32;
    for (unsigned i = 0; i < sizeof(homes) / sizeof(homes[0]); i++) {
        code(s, at, homes[i].code, 5);
        memset(s->lift.reach, 0, cache);
        if (lift_live(s, k) != homes[i].native) {
            fprintf(stderr, "%s\n", homes[i].what);
            return 1;
        }
        /* Recovered C has its arguments elsewhere, so it calls through the PC. */
        CHECK(!lift_direct(s, k));
        if (!homes[i].native) continue;
        s->cpu.r[4] = 5822;
        s->cpu.f[12] = 5822;
        put32(s, sp - 32, 1);
        call(s, at);
        CHECK(word_at(s, sp - 32) == 5822);
    }
    s->cpu.r[29] = sp;
    s->process = false;
    put32(s, sp - 32, 1);
    CHECK(call(s, at) == 1234 && word_at(s, sp - 32) == 1);
    s->cpu.r[16] = 70;
    return 0;
}

static int threads(Machine *s)
{
    /* Locals of both sides survive each other's turns. */
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 4;
    CHECK(call(s, 0x80000680u) == 16 && word_at(s, COUNTER) == 5 + 6 + 7 + 8);
    ContextStats c = context_stats(s);
    CHECK(c.stacks == 1 && c.started == 1 && c.switches == 8 && !c.replaced);
    /* The untouched record resumes, a rewritten one starts again. */
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2 && word_at(s, COUNTER) == 26 + 9);
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2 && word_at(s, COUNTER) == 5);
    c = context_stats(s);
    CHECK(c.stacks == 1 && c.started == 2 && c.replaced == 1);
    /* A restart drops the thread's frames and takes the record's entry. */
    worker(s, 0x80000700u);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000680u) == 4 && word_at(s, COUNTER) == 1000 + 5 + 6);
    CHECK(context_stats(s).restarted == 1 && s->cpu.r[29] == 0x80100000u);
    /* It loads no saved registers and leaves the record's address in s0. */
    CHECK(word_at(s, WORKER + 16) == WORKER);
    /* A switch to itself saves, loads and returns. */
    c = context_stats(s);
    s->cpu.r[4] = 41;
    CHECK(call(s, 0x80000b40u) == 42 && word_at(s, DRIVER + 4) < 0x80100000u);
    CHECK(context_stats(s).stacks == c.stacks && context_stats(s).started == c.started);
    /* A suspended stack ends when another thread saves in its record. Putting
     * the old twelve words back does not revive it: they start a thread at
     * the return address of a finished host call, which is an error. */
    Word image[12];
    worker(s, 0x800006c0u);
    put32(s, WORKER + 20, 123); /* its s1 */
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2);
    for (unsigned i = 0; i < 12; i++)
        image[i] = word_at(s, WORKER + 4 * i);
    CHECK(image[0] == 0x80000000u + RETURN_PC); /* never a function's entry */
    c = context_stats(s);
    worker(s, 0x80000700u); /* another occupant */
    put32(s, WORKER + 20, 456);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2 && context_stats(s).replaced == c.replaced + 1);
    code(s, WORKER, image, 12);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 0xdeadbeefu && strstr(s->error, "thread returned"));
    /* A thread can be interpreted: v0 = 7, count it, switch, repeat. */
    const Word code_worker[] = {0x3c108000u, 0x24110007u, 0xae110f00u, 0x26041200u, 0x0c01f2beu,
                                0x26051300u, 0x1000fffbu, 0x26310001u};
    code(s, 0x80002800u, code_worker, 8);
    worker(s, 0x80002800u);
    s->cpu.r[4] = 3;
    CHECK(call(s, 0x80000680u) == 8 && word_at(s, COUNTER) == 9);
    /* A thread's own functions stay on the original instructions if those use
     * a saved register and no layout says when. The source adds 5, 6, 7. */
    code(s, 0x800006c0u, code_worker, 8);
    memset(s->lift.keeps, 0, total);
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 3;
    CHECK(call(s, 0x80000680u) == 8 && word_at(s, COUNTER) == 9 && word_at(s, WORKER + 20) == 9);
    s->lift.every = true;
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 3;
    CHECK(call(s, 0x80000680u) == 8 && word_at(s, COUNTER) == 5 + 6 + 7);
    s->lift.every = false;
    memset(s->ram + 0x6c0, 0, 64);
    memset(s->lift.keeps, 0, total);
    /* Compared calls that reach a switch are undone and run once, natively. */
    s->lift.verify = true;
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000680u) == 4 && word_at(s, COUNTER) == 5 + 6 && s->lift.switched == 2);
    CHECK(s->lift.mismatches == 0 && !s->lift.shadow && !s->lift.journal_on);
    s->lift.verify = false;
    /* An error on a guest thread ends the step on the host's stack. */
    worker(s, 0x80002900u);
    put32(s, 0x80002900u, 0xffffffffu);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 0xdeadbeefu && strstr(s->error, "unsupported instruction"));
    return 0;
}

/* layouts.tsv: native code leaves what the original would have. */
static int laid_out(Machine *s)
{
    enum { STACK = 0x80100000u, FRAME = STACK - 40 };
    const Word original[] = {0x27bdffd8u}; /* its frame has 40 bytes */
    code(s, 0x80000bc0u, original, 1);
    /* Offset 0 is a word like any other, so the list of given-up words ends in -1. */
    for (unsigned k = 0; k < total; k++)
        if (lift_table[k].exact) CHECK(lift_table[k].loose[0] == 12 && lift_table[k].loose[1] == -1);
    s->process = true;
    s->process_end = STACK;
    worker(s, 0x80000bc0u);
    put32(s, WORKER + 4, STACK);
    put32(s, WORKER + 16, 0x1111);
    put32(s, WORKER + 20, 0x2222);
    for (Word at = STACK - 256; at < STACK; at += 4)
        put32(s, at, 0xa5a5a5a5u);
    s->cpu.r[4] = 1;
    s->cpu.r[29] = 0x80120000u;
    CHECK(call(s, 0x80000680u) == 2 && word_at(s, COUNTER) == 5);
    /* s0 and s1 while it waits, its caller's in the frame, a stack word. */
    CHECK(word_at(s, WORKER + 16) == 6 && word_at(s, WORKER + 20) == 1234);
    CHECK(word_at(s, FRAME + 24) == 0x1111 && word_at(s, FRAME + 28) == 0x2222);
    CHECK(half_at(s, FRAME + 20) == 0 && half_at(s, FRAME + 22) == 0xa5a5);
    /* `pair` has no place in that frame, so it is kept elsewhere. */
    for (Word at = FRAME; at < STACK; at += 4)
        CHECK(word_at(s, at) != 10);
    CHECK(word_at(s, lift_aside(s, FRAME)) == 5 && word_at(s, lift_aside(s, FRAME) + 4) == 10);
    /* A rule with a condition. */
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2 && word_at(s, WORKER + 16) == 7 && word_at(s, WORKER + 20) == 21);
    /* Code that no log reached reports itself. */
    const unsigned long long before = s->lift.leftovers;
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2 && s->lift.leftovers == before + 1);
    CHECK(!strncmp(s->lift.leftover[2], "stepper.", 8));
    /* A run that checks exactness ends there instead. */
    worker(s, 0x80000bc0u);
    put32(s, WORKER + 4, STACK);
    s->lift.stop = true;
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000680u) == 4 && s->lift.leftovers == before + 1);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 0xdeadbeefu && s->lift.leftovers == before + 2);
    CHECK(strstr(s->error, "stepper."));
    s->lift.stop = false;
    s->process = false;
    s->cpu.r[29] = STACK;
    put32(s, COUNTER, 0);
    return 0;
}

static int paused(Machine *s)
{
    if (setjmp(s->trap)) return 0;
    put32(s, 0x80000e00u, 2);
    CHECK(context_run(s, 0x800009c0u) == 0x800009c8u && word_at(s, COUNTER) == 0);
    CHECK(context_continue(s) == 0x800009c8u && word_at(s, COUNTER) == 1);
    CHECK(context_continue(s) == 0x800009d0u && word_at(s, COUNTER) == 2);
    CHECK(context_continue(s) == 0x800009d0u); /* still nobody */
    put32(s, 0x80000e00u, 2);
    CHECK(context_continue(s) == 0x800009c8u && word_at(s, COUNTER) == 2);
    return 0;
}

int main(void)
{
    Machine *s = calloc(1, sizeof(*s));
    int state = 0;
    CHECK(s && machine_open(s, &host, &state, sizeof(state)));
    for (unsigned k = 1; k < total; k++)
        CHECK(lift_table[k - 1].start <= lift_table[k].start);
    CHECK(total == 61);
    s->hooks[(PLAY - 0x80000000u) / 4] = 1;
    s->hooks[0x9c8 / 4] = s->hooks[0x9d0 / 4] = 1; /* pause points do not block a function */
    context_install(s);
    s->budget = 1000000;
    lift_bind(s);
    LiftStats summary = lift_stats(s);
    /* Without host stacks, functions that can wait stay interpreted. */
    unsigned waiting = 0;
    for (unsigned k = 0; k < total; k++)
        waiting += lift_table[k].waits;
    CHECK(waiting == 6);
    CHECK(summary.live == (s->threads ? 61 : 55) && s->hooks[0x100 / 4] == LIFT_HOOK);
    s->cpu.r[29] = 0x80100000u;

    /* Bit fields and a signed char in a big-endian record at 80003000. */
    Word r = 0x80003000u;
    put8(s, r, 0xfb);
    put16(s, r + 2, 300);
    put32(s, r + 8, 0x40060000u); /* 2.75 */
    put32(s, r + 12, 0);
    put32(s, r + 20, (5u << 29) | 0x0001ffffu);
    s->cpu.r[4] = r;
    CHECK(call(s, 0x80000140u) == 294);
    CHECK(word_at(s, r + 20) == ((5u << 29) | (6u << 22) | (0x1du << 17) | 0x0001ffffu));

    /* Variable shift counts use the low five bits, like sllv and srav. */
    s->cpu.r[4] = 0x80000001u;
    s->cpu.r[5] = 33;
    s->cpu.r[6] = 33;
    CHECK(call(s, 0x80000180u) == 0xc0000002u);

    /* GCC's float to unsigned conversion; out of range traps. */
    s->cpu.f[12] = bits32(3e9f);
    CHECK(call(s, 0x800001c0u) == 3000000000u);
    s->cpu.f[12] = bits32(-2.0f);
    CHECK(call(s, 0x800001c0u) == 0xfffffffeu);
    s->cpu.f[12] = bits32(5e9f);
    CHECK(call(s, 0x800001c0u) == 0xdeadbeefu);

    /* Pointer difference, a byte through a guest pointer, a global. */
    put32(s, 0x80001000u + 24 + 16, 0x80002000u);
    put8(s, 0x80002002u, 0x7f);
    put32(s, 0x80000f00u, 40);
    CHECK(call(s, 0x80000200u) == 42 && byte_at(s, 0x80002002u) == 0x80);

    /* Address-taken locals in a guest frame, a structure copy and the
     * inlined helper inside a native call. The stack pointer is restored. */
    for (Word i = 0; i < 24; i++)
        put8(s, 0x80001000u + i, i * 7 + 1);
    CHECK(call(s, 0x80000240u) == (Word)-2 && s->cpu.r[29] == 0x80100000u);
    for (Word i = 0; i < 24; i++)
        CHECK(byte_at(s, 0x80001000u + 48 + i) == ((i * 7 + 1) & 0xff));

    s->cpu.r[4] = 0;
    CHECK(call(s, 0x80000280u) == 10);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000280u) == 21);
    s->cpu.r[4] = 7;
    CHECK(call(s, 0x80000280u) == 21);

    s->cpu.r[4] = 7;
    s->cpu.r[5] = (Word)-2;
    CHECK(call(s, 0x800002c0u) == (Word)-3);
    s->cpu.r[5] = 0;
    CHECK(call(s, 0x800002c0u) == 0xdeadbeefu); /* GCC's break 7 */

    put32(s, 0x80000e00u, 1234);
    CHECK(call(s, 0x80000340u) == 1234);
    CHECK(!traps(s, e_global_uses_global));
    CHECK(lift_stats(s).calls >= 13);

    /* A resident binding beyond index 32 dispatches; the Temple-bank
     * entry declines while the bank is not loaded. */
    LiftFunction fn;
    CHECK(lift_function(s, 34, &fn) && fn.live && fn.start == 0x80000670u);
    CHECK(call(s, 0x80000670u) == 23);
    CHECK(lift_function(s, 59, &fn) && fn.live && fn.start == 0x802f0000u);
    s->bank = 0;
    CHECK(!lift_live(s, 59) && call(s, 0x802f0000u) == 0xbadu);
    s->bank = 0xa0;
    CHECK(lift_live(s, 59) && call(s, 0x802f0000u) == 77);

    s->bank = 0xa2;
    CHECK(!lift_live(s, 59) && lift_live(s, 60) && call(s, 0x802f0000u) == 88);
    s->bank = 0x9c;
    CHECK(call(s, 0x802f0000u) == 0xbadu);
    s->bank = 0xa0;
    CHECK(call(s, 0x802f0000u) == 77);

    /* Words that nothing assigned: the register or stack word itself, or a
     * counted zero where the table says nothing. */
    s->cpu.r[16] = 70;
    s->cpu.r[17] = 80;
    s->cpu.r[4] = 0;
    put32(s, 0x80100000u - 24, 90);
    CHECK(call(s, 0x80000300u) == 70 && call(s, 0x80000780u) == 81);
    CHECK(call(s, 0x800007c0u) == 92 && call(s, 0x80000800u) == 83);
    CHECK(used(s, "inherited.phase") == 1 && used(s, "recorded.phase") == 1);
    CHECK(s->lift.leftovers == 0 && call(s, 0x80000840u) == 4 && s->lift.leftovers == 1);
    s->lift.stop = true;
    CHECK(call(s, 0x80000840u) == 0xdeadbeefu);
    s->lift.stop = false;
    s->lift.incoming = feed;
    CHECK(call(s, 0x80000780u) == 1081 && call(s, 0x800007c0u) == 1092 && call(s, 0x80000800u) == 1083);
    CHECK(reads == 3);
    s->lift.incoming = NULL;
    s->cpu.r[4] = 5; /* an assigned local is not a leftover */
    CHECK(call(s, 0x80000780u) == 6 && call(s, 0x800007c0u) == 7);
    s->cpu.r[4] = 3; /* the callee sees the counter that lives in s0 */
    CHECK(call(s, 0x80000880u) == 3 && s->cpu.r[16] == 70);

    put32(s, COUNTER, 0);
    CHECK(call(s, 0x80000940u) == (1 + 4 + 9 + 36 + 50) * 100 + 6 - 14);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000980u) == 22);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000980u) == 0xdeadbeefu);
    s->cpu.r[4] = 0;
    CHECK(call(s, 0x80000980u) == 11);
    put32(s, 0x80000e00u, 0);
    CHECK(call(s, 0x80000a00u) == 0xdeadbeefu && strstr(s->error, "endless wait"));

    /* 64-bit division repeats the original's routine: 2^40 / 2^38 is 3, and
     * only divisors of 2^32 or more are special. Zero traps. */
    s->cpu.r[4] = 0x100, s->cpu.r[5] = 0, s->cpu.r[6] = 0x40, s->cpu.r[7] = 0;
    CHECK(call(s, 0x80000a40u) == 3);
    s->cpu.r[4] = 0x100, s->cpu.r[5] = 0, s->cpu.r[6] = 0xffffffffu, s->cpu.r[7] = 0xc0000000u;
    CHECK(call(s, 0x80000a40u) == (Word)-1024);
    s->cpu.r[4] = 0x100, s->cpu.r[5] = 1, s->cpu.r[6] = 0, s->cpu.r[7] = 0;
    CHECK(call(s, 0x80000a40u) == 0xdeadbeefu);

    /* A value that no return statement gave. */
    const unsigned long long unknown = s->lift.leftovers;
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000d00u) == 5 && call(s, 0x80000d40u) == 5);
    s->cpu.r[4] = 0;
    CHECK(call(s, 0x80000d40u) == 0x8000u && s->lift.leftovers == unknown);
    CHECK(call(s, 0x80000d00u) == 0 && s->lift.leftovers == unknown + 1);

    /* 0x80000081 is nearest to 2^31 + 256. Converted as signed and then
     * raised by 2^32, as IDO does it, it ends at 2^31. */
    s->cpu.r[4] = 0x80000081u;
    call(s, 0x80000d80u);
    CHECK(s->cpu.f[0] == 0x4f000000u);
    s->cpu.r[4] = 0x7fffffffu;
    call(s, 0x80000d80u);
    CHECK(s->cpu.f[0] == 0x4f000000u);

    /* A held function runs its original instructions, however it is reached.
     * They return 6 here and the source says 5. */
    const Word original_held[] = {0x03e00008u, 0x24020006u};
    code(s, 0x80000a80u, original_held, 2);
    CHECK(call(s, 0x80000a80u) == 0xbadu && call(s, 0x80000ac0u) == 7);

    if (leftovers(s)) return 1;
    if (s->threads && (threads(s) || laid_out(s) || paused(s))) return 1;
    put32(s, 0x80000e00u, 1234);

    /* A native call into the interpreter: cue calls the sound service. */
    events = 0;
    CHECK(call(s, 0x80000380u) != 0xdeadbeefu && events == 1);

    /* Comparison mode against hand-written originals. */
    s->lift.verify = true;
    const Word load[] = {0x3c088000u, 0x8d020e00u, 0x03e00008u, 0};             /* v0 = named_global */
    const Word extra[] = {0x3c088000u, 0x8d020e00u, 0xad020e04u, 0x03e00008u, 0}; /* also stores it */
    const Word dead[] = {0x3c088000u, 0xafa0fff8u, 0x8d020e00u, 0x03e00008u, 0}; /* stores below sp */
    code(s, 0x80000340u, load, 4);
    CHECK(compared(s, 0x80000340u) == 0 && s->cpu.r[2] == 1234 && s->lift.compared == 1);
    code(s, 0x80000340u, dead, 5);
    CHECK(compared(s, 0x80000340u) == 0);
    code(s, 0x80000340u, extra, 5);
    CHECK(compared(s, 0x80000340u) == 1 && strstr(s->lift.first_mismatch, "byte 80000e06")); /* 1234 */
    /* Only the interpreted side writes through the uncached alias. */
    Region *block = region_new(&s->regions, 4);
    CHECK(block);
    Word alias = block->base | 0x20000000u;
    const Word outside[] = {0x3c088000u, 0x8d020e00u, 0x3c090000u | (alias >> 16),
                            0xad220000u | (alias & 0xffff), 0x03e00008u, 0};
    code(s, 0x80000340u, outside, 6);
    CHECK(compared(s, 0x80000340u) == 1 && strstr(s->lift.first_mismatch, "byte ") && word_at(s, block->base) == 1234);
    CHECK(compared(s, 0x80000340u) == 0); /* same final value */
    const Word cue_as_written[] = {0x27bdffe8u, 0xafbf0014u, 0x24040006u, 0x0c000100u, 0x2405005au,
                                   0x8fbf0014u, 0x03e00008u, 0x27bd0018u};
    events = 0;
    code(s, 0x80000380u, cue_as_written, 8);
    CHECK(compared(s, 0x80000380u) == 0 && events == 1); /* the native run is muted */
    Word louder[8];
    memcpy(louder, cue_as_written, sizeof(louder));
    louder[4] = 0x2405005bu; /* level 91: only the sound parameters differ */
    code(s, 0x80000380u, louder, 8);
    CHECK(compared(s, 0x80000380u) == 1 && strstr(s->lift.first_mismatch, "effects"));
    /* After the sound stack was used, a write between it and the caller's
     * stack (807b8000) is still compared. */
    const Word far[] = {0x27bdffe8u, 0xafbf0014u, 0x24040006u, 0x0c000100u, 0x2405005au,
                        0x3c08807cu, 0xad008000u, 0x8fbf0014u, 0x03e00008u, 0x27bd0018u};
    code(s, 0x80000380u, far, 10);
    put32(s, 0x807b8000u, 5);
    CHECK(compared(s, 0x80000380u) == 1 && strstr(s->lift.first_mismatch, "byte 807b8003"));
    /* A saved context holds the frame of whoever saved it. */
    const Word saves[] = {0x3c048000u, 0x27bdffe0u, 0xafbf0010u, 0x0c01f299u, 0x24841200u,
                          0x8fbf0010u, 0x03e00008u, 0x27bd0020u};
    code(s, 0x80000740u, saves, 8);
    CHECK(compared(s, 0x80000740u) == 0 && word_at(s, 0x80001204u) == 0x807bffe0u);
    machine_close(s);
    free(s);
    return 0;
}
