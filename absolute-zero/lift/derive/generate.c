/* Runs each lifted function on generated state twice: the original's
 * instructions in the interpreter, then a native build of its C. Both reach
 * the same stand-in instead of every callee. It logs its arguments, returns
 * a generated result and sometimes changes memory, as a callee could.
 *
 *   generate FUNCTIONS OUT RUNS KEEP PART PARTS SNAPSHOT...
 *
 * With a traced build (lift.py --trace) OUT holds the logs that derive.py
 * turns into layouts. With --check=LIST in place of OUT and a build that has
 * layouts, it compares registers and frames at every call instead and prints
 * what differs. --results=LIST compares only what a function does: its
 * calls, their arguments, memory at each of them and its result. That needs
 * no layouts. SNAPSHOT is a dump of guest memory named NAME_OVERLAY, which
 * play.c writes. Nothing here reaches the repository: the snapshots come
 * from the owner's image.
 *
 * Inputs are not random bits. A load that nothing wrote before gets a value
 * that suits it: a pointer where the snapshot has one, a constant that the
 * code after it compares with, a value seen before. A run that reaches new
 * code is kept, and later runs repeat its first decisions and then differ.
 * A function with code that nothing has reached gets three times RUNS.
 *
 * ONLY names a file with the functions to run. With WANT="3 17" OUT gets just
 * those runs, which is how one that --check found reaches infer.py. */
#include <math.h>
#include "record.h"
#ifndef _WIN32
#include <signal.h>
#include <unistd.h>
#endif

enum {
    ENTRY_STACK = 0x807f0000u,
    LOG_WORDS = 1300000,
    STEPS = 80000,
    DECISIONS = 6000,
    EPOCH = 500, /* runs between fresh starts */
    CHANGES = 16384,
    SNAPSHOTS = 64,
    CURRENT = 0x802ece20u, /* the running thread */
    EXIT = 0x80028564u /* controller_exit_current ends the thread, so nothing runs after a call to it */
};

/* Logs --------------------------------------------------------------- */

static uint32_t *logs[2];
static size_t length[2];
static bool native;
static Function *f; /* the function under test */

static void put(uint32_t word)
{
    if (length[native] < LOG_WORDS) logs[native][length[native]++] = word;
}

static void put_frame(Machine *s, Word sp)
{
    unsigned n = (ENTRY_STACK + 16 - sp) / 4;
    if (n > FRAME_WORDS) n = 0;
    put(n);
    for (unsigned i = 0; i < n; i++) put(instruction(s, sp + 4 * i));
}

/* The state of memory outside the stack at each call, as a hash of what the
 * run has changed. The first call where the two forms differ is where a run
 * stops telling anything about registers: later values can differ because
 * memory does. `log_end` is where the log of each call ends. */
enum { MOST_CALLS = 1 << 16 };
static uint64_t state_hash[2][MOST_CALLS];
static bool results; /* compare only what a function does, not what it leaves in registers */
static size_t log_end[2][MOST_CALLS], settled;
static uint64_t hash_now;
static uint8_t before_write[0x800000];
static uint32_t byte_seen[0x800000 / 32], word_run[0x200000], word_batch[0x200000], run_id, batch_id;
static Word word_before[0x200000];
static uint64_t word_hash[0x200000];

static bool on_stack(Word a)
{
    return (a & 0x7fffff) - ((ENTRY_STACK & 0x7fffff) - 0x8000) < 0x10000;
}

static uint64_t hash_word(Word word, Word value)
{
    /* Each compiler places its locals in its own way. */
    if (value - 0x80000000u < 0x800000 && on_stack(value)) value = 0x5ac0;
    uint64_t z = ((uint64_t)word << 32 | value) + 0x9e3779b97f4a7c15u;
    z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9u;
    z = (z ^ z >> 27) * 0x94d049bb133111ebu;
    return z ^ z >> 31;
}

static void hash_restart(const Machine *s)
{
    ++run_id;
    hash_now = 0;
    settled = s->lift.journal_len;
}

/* The generator itself gave the word this value before the run began. */
static void hash_given(const Machine *s, Word a)
{
    const Word word = (a & 0x7fffff) >> 2;
    word_run[word] = run_id;
    word_before[word] = big32(s->ram + 4 * word);
    word_hash[word] = 0;
}

static uint64_t hash_memory(const Machine *s)
{
    static Word words[1 << 20];
    const LiftState *l = &s->lift;
    unsigned n = 0;
    ++batch_id;
    for (size_t i = l->journal_len; i-- > settled;) {
        const Word at = l->journal[i].addr & 0x7fffff, word = at >> 2;
        if (on_stack(at)) continue;
        if (word_batch[word] != batch_id && n < sizeof words / sizeof *words) {
            word_batch[word] = batch_id;
            words[n++] = word;
        }
        before_write[at] = l->journal[i].old; /* the first write of the batch comes last */
        byte_seen[at >> 5] |= 1u << (at & 31);
    }
    for (unsigned i = 0; i < n; i++) {
        const Word word = words[i], now_there = big32(s->ram + 4 * word);
        if (word_run[word] != run_id) {
            Word old = 0;
            for (Word at = 4 * word; at < 4 * word + 4; at++)
                old = old << 8 | (byte_seen[at >> 5] >> (at & 31) & 1 ? before_write[at] : s->ram[at]);
            word_run[word] = run_id;
            word_before[word] = old;
            word_hash[word] = 0;
        }
        byte_seen[word >> 3] &= ~(15u << (4 * (word & 7)));
        hash_now -= word_hash[word];
        word_hash[word] = now_there == word_before[word] ? 0 : hash_word(word, now_there) - hash_word(word, word_before[word]);
        hash_now += word_hash[word];
    }
    settled = l->journal_len;
    return hash_now;
}

static void stop(Machine *s, int why)
{
    s->leave = why;
    longjmp(s->trap, 2);
}

void lift_entered(Machine *s, unsigned k)
{
    (void)s, (void)k;
}

Word lift_event(Machine *s, unsigned id, Word value)
{
    if (length[1] + 2000 > LOG_WORDS) stop(s, TOO_LONG);
    put(VALUE | (id & 8191));
    put(value);
    return value;
}

/* Decisions ------------------------------------------------------------ */

static uint64_t mix;
static uint32_t decision[DECISIONS], *repeated;
static unsigned decided, repeat;

static uint32_t draw(void)
{
    uint64_t z = (mix += 0x9e3779b97f4a7c15u);
    z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9u;
    z = (z ^ z >> 27) * 0x94d049bb133111ebu;
    return (uint32_t)(z >> 32);
}

static uint32_t choose(void)
{
    uint32_t v = decided < repeat ? repeated[decided] : draw();
    if (decided < DECISIONS) decision[decided] = v;
    ++decided;
    return v;
}

/* Pointers in the snapshot, constants of the function, recent values. */
typedef struct {
    uint8_t *ram;
    unsigned bank, pointers, threads;
    Word pointer[4096], thread[256];
} Snapshot;
static Snapshot snapshot[SNAPSHOTS], *now;
static unsigned snapshots;
static Word compared[256], constant[512], recent[16];
static unsigned compares, constants, recents;
static Word variable[256]; /* addresses that the function forms */
static unsigned variables;

static Word fraction(unsigned scale)
{
    return bits32((float)((int)(choose() >> 12) - (1 << 19)) / (float)scale);
}

static Word number(void)
{
    const uint32_t x = choose();
    switch (x & 15) {
    case 0:
    case 1:
    case 2:
        return 0;
    case 3:
        return 1;
    case 4:
        return UINT32_MAX;
    case 5:
        return x >> 8 & 15;
    case 6:
    case 8:
    case 9:
    case 10:
        if (!compares) return x >> 8 & 15;
        return compared[(x >> 8) % compares] + (x >> 5 & 7 ? 0 : (x >> 20 & 3) - 1);
    case 7:
        return x >> 8 & 255;
    case 11:
    case 12:
        if (constants) return constant[(x >> 8) % constants] + (x >> 4 & 15 ? 0 : (x >> 20 & 3) - 1);
        /* fall through */
    case 13:
        if (recents && x & 0x100) return recent[(x >> 10) % (recents < 16 ? recents : 16)];
        return (Word)(int16_t)(x >> 12);
    case 14:
        return fraction(256);
    default:
        return choose();
    }
}

/* Not one into a variable that the function also uses by name. The two
 * compilers may order such accesses differently, and the game has no
 * object there. */
static Word some_pointer(void)
{
    Word p = 0;
    for (int tries = 0; tries < 4; tries++) {
        p = now->pointer[choose() % now->pointers];
        bool own = false;
        for (unsigned i = 0; i < variables && !own; i++) own = p - variable[i] + 0x200 < 0x240;
        if (!own) break;
    }
    return p;
}

/* A replacement for a word that memory holds. */
static Word like(Word old)
{
    if (old == 0x80000000u + RETURN_PC) return 0; /* the end of a run, not an address */
    if (old >= 0x80000400u && old < 0x80700000u) {
        const uint32_t x = choose() & 7;
        return x == 0 ? 0 : x < 3 ? old : some_pointer();
    }
    if (old >= 0x3a000000u && old < 0x48000000u) return fraction(choose() & 1 ? 256 : 4096);
    return number();
}

static Word narrowed(int kind, Word v)
{
    switch (kind) {
    case SIGNED16:
        return (Word)(int16_t)v;
    case UNSIGNED16:
        return (uint16_t)v;
    case SIGNED8:
        return (Word)(int8_t)v;
    case UNSIGNED8:
        return (uint8_t)v;
    default:
        return v;
    }
}

/* What faults have taught: an input has to be a pointer or a small index. */
enum { ANY, ADDRESS, INDEX };
static uint8_t *load_hint, result_hint[FUNCTIONS], argument_hint[24];

static Word hinted(int hint, Word v)
{
    return hint == ADDRESS ? some_pointer() : hint == INDEX ? choose() >> 4 & 15 : v;
}

/* Constants that code compares a register with soon after `at`. */
typedef struct {
    short count; /* -1: none */
    Word value[14];
} Compared;
static Compared *sites; /* per instruction, per call result, per argument */

static void add_compared(Compared *c, Word v)
{
    if (c->count < 14) c->value[c->count++] = v;
}

static const Compared *compared_after(Machine *s, Word at, unsigned reg, unsigned slot)
{
    Compared *c = &sites[slot];
    if (c->count) return c->count > 0 ? c : NULL;
    /* Follow copies of the register (`holds`, plus `bias`) and constants. */
    bool holds[32] = {0}, known[32] = {0};
    Word bias[32] = {0}, value[32] = {0};
    holds[reg] = true;
    for (Word pc = at; pc < at + 4 * 28 && pc < f->end && c->count < 12; pc += 4) {
        const Word op = instruction(s, pc), kind = op >> 26, rs = op >> 21 & 31, rt = op >> 16 & 31, rd = op >> 11 & 31;
        const Word low = op & 0xffff, wide = (Word)(int16_t)op;
        switch (kind) {
        case 0: {
            const Word what = op & 63;
            if (what == 42 || what == 43) {
                if (holds[rs] && known[rt]) add_compared(c, value[rt] - bias[rs]), add_compared(c, value[rt] - bias[rs] - 1);
                if (holds[rt] && known[rs]) add_compared(c, value[rs] - bias[rt]), add_compared(c, value[rs] - bias[rt] + 1);
                holds[rd] = known[rd] = false;
            } else if ((what == 33 || what == 37) && !rt) {
                holds[rd] = holds[rs], bias[rd] = bias[rs], known[rd] = known[rs], value[rd] = value[rs];
            } else if (what == 0 || what == 2 || what == 3) {
                if (rd != rt) holds[rd] = holds[rt], bias[rd] = bias[rt], known[rd] = false;
            } else if (rd) {
                holds[rd] = known[rd] = false;
            }
            break;
        }
        case 3:
            for (int i = 1; i < 16; i++) holds[i] = known[i] = false;
            holds[24] = holds[25] = false;
            break;
        case 4:
        case 5:
        case 20:
        case 21:
            if (holds[rs] && known[rt]) add_compared(c, value[rt] - bias[rs]);
            if (holds[rt] && known[rs]) add_compared(c, value[rs] - bias[rt]);
            break;
        case 9:
            if (!rs) {
                known[rt] = true, value[rt] = wide, holds[rt] = false;
            } else if (known[rs]) {
                known[rt] = true, value[rt] = value[rs] + wide, holds[rt] = false;
            } else {
                const bool held = holds[rs];
                const Word before = bias[rs];
                known[rt] = false, holds[rt] = held, bias[rt] = before + wide;
            }
            break;
        case 10:
        case 11:
            if (holds[rs]) {
                add_compared(c, wide - bias[rs]);
                add_compared(c, wide - 1 - bias[rs]);
                if (bias[rs]) add_compared(c, 0u - bias[rs]);
            }
            holds[rt] = known[rt] = false;
            break;
        case 12:
            if (holds[rs]) {
                const Word before = bias[rs];
                add_compared(c, low);
                holds[rt] = low == 0xffff || low == 0xff || rt == rs;
                bias[rt] = before;
            } else {
                holds[rt] = false;
            }
            known[rt] = false;
            break;
        case 13:
            if (!rs || known[rs]) known[rt] = true, value[rt] = (rs ? value[rs] : 0) | low;
            else known[rt] = false;
            holds[rt] = false;
            break;
        case 14:
            if (holds[rs]) add_compared(c, low - bias[rs]);
            holds[rt] = known[rt] = false;
            break;
        case 15:
            known[rt] = true, value[rt] = low << 16, holds[rt] = false;
            break;
        default:
            if (kind >= 32 && kind < 40) holds[rt] = known[rt] = false;
        }
    }
    if (!c->count) c->count = -1;
    return c->count > 0 ? c : NULL;
}

static Word compared_or(Machine *s, Word at, unsigned reg, unsigned slot, Word v)
{
    const Compared *c = compared_after(s, at, reg, slot);
    return c && (choose() & 3) < 2 ? c->value[(choose() >> 4) % (unsigned)c->count] : v;
}

/* Memory ----------------------------------------------------------------- */

/* A word gets a new value at its first load, unless the run wrote it. */
static uint8_t *touched;
static Word touch[65536];
static unsigned touches;

/* The original's run decides these. The native run repeats them: those from
 * loads before it starts, the others at the same call. */
typedef struct {
    int call, argument; /* argument: `at` is an offset from that pointer; -1: an address */
    Word at, value;
    int width;
} Change;
static Change change[CHANGES];
static unsigned changes;

/* Whether a stretch of the original reached one address through different
 * operands, once at least to write it. Generated objects overlap as the
 * game's never do, and then the order in which a compiler puts such accesses
 * shows. A difference without this has another cause. */
static struct {
    unsigned run;
    int call;
    Word operand;
    bool wrote;
} access_of[0x200000];
static int calls;
static int first_overlap;

static void watch_overlap(Word a, Word op, bool writes)
{
    const Word word = (a & 0x7fffff) >> 2, operand = op & 0x03e0ffffu;
    if (access_of[word].run == run_id && access_of[word].call == calls) {
        if (access_of[word].operand != operand && (writes || access_of[word].wrote) && first_overlap < 0) first_overlap = calls;
        access_of[word].wrote |= writes;
        return;
    }
    access_of[word].run = run_id, access_of[word].call = calls, access_of[word].operand = operand, access_of[word].wrote = writes;
}

static bool in_stack(Word a)
{
    return a - ENTRY_STACK + 0x1000 < 0x1100;
}

static void mark(Word a)
{
    const Word word = (a & 0x1fffffff) >> 2;
    if (word >= RAM_SIZE / 4 || touched[word]) return;
    touched[word] = 1;
    if (touches < sizeof(touch) / sizeof(*touch)) touch[touches++] = a & ~3u;
}

static void apply(Machine *s, Word a, Word v, int width)
{
    if (!native) mark(a);
    if (width == 1)
        put8(s, a, v);
    else if (width == 2)
        put16(s, a, v);
    else
        put32(s, a, v);
}

static int load_width(Word kind)
{
    switch (kind) {
    case 32:
    case 36:
        return 1;
    case 33:
    case 37:
        return 2;
    case 35:
    case 49:
    case 53:
        return 4;
    default:
        return 0;
    }
}

/* Another instruction that reads the same field may be the one that is
 * followed by a comparison. */
static Word same_field(Machine *s, Word pc)
{
    const Word op = instruction(s, pc);
    const unsigned n = (f->end - f->start) / 4, first = choose() % n;
    for (unsigned i = 0; i < n; i++) {
        const Word at = f->start + 4 * ((first + i) % n);
        if (((instruction(s, at) ^ op) & 0xfc00ffffu) == 0) return at;
    }
    return pc;
}

static unsigned share; /* of first loads that get a new value, in percent */

static void before_access(Machine *s, Word pc)
{
    static const uint8_t alignment[64] = {[33] = 1, [35] = 3, [37] = 1, [41] = 1, [43] = 3,
                                          [49] = 3, [53] = 7, [57] = 3, [61] = 7};
    const Word op = instruction(s, pc), kind = op >> 26, base = op >> 21 & 31;
    const Word a = s->cpu.r[base] + (Word)(int16_t)op, index = (pc - f->start) / 4;
    if (a & alignment[kind]) machine_fail(s, "address", a); /* the console raises an exception */
    if (base == 29) return;
    /* A stray pointer into its own code. */
    if (kind >= 32 && (a & 0x1fffffff) - (f->start & 0x1fffffff) < f->end - f->start) stop(s, TOO_LONG);
    if (kind >= 32 && kind != 47 && a - 0x80000000u < 0x800000) watch_overlap(a, op, kind >= 40 && kind != 49 && kind != 53);
    if (kind == 40 || kind == 41 || kind == 43 || kind == 57 || kind == 61) {
        mark(a);
        if (kind == 61) mark(a + 4);
        return;
    }
    const int width = load_width(kind);
    const Word offset = a & 0x1fffffff;
    /* Half of an unaligned load has the word as it is, so it has to stay. */
    if ((kind == 34 || kind == 38) && offset < RAM_SIZE - 8 && !in_stack(a)) mark(a);
    if (!width || offset >= RAM_SIZE - 8 || in_stack(a) || touched[offset >> 2]) return;
    mark(a);
    if (choose() % 100 >= share && !load_hint[index]) return;
    /* A constant of the program: C has its value, not its address. */
    if (results && (kind == 49 || kind == 53) && pc > f->start && instruction(s, pc - 4) >> 16 == (0x3c00u | base)) return;
    const Word old = width == 4 ? word_at(s, a) : 0;
    Word v = width == 4 ? like(old) : number();
    const Word reader = choose() & 1 ? same_field(s, pc) : pc;
    v = compared_or(s, reader + 4, instruction(s, reader) >> 16 & 31, (reader - f->start) / 4, v);
    v = hinted(load_hint[index], v);
    if (width == 4 && old >= f->start && old < f->end) v = old; /* a jump table */
    recent[recents++ & 15] = v;
    apply(s, a, v, width);
    hash_given(s, a);
    change[changes++] = (Change){-1, -1, a, v, width};
    if (changes > CHANGES - 96) stop(s, TOO_LONG);
}

/* Callees ------------------------------------------------------------------ */

typedef struct {
    Word v0, v1, f0, f1;
} Result;
static Result result[MOST_CALLS];
static int most_calls;
static Word last_pc; /* the original's instruction whose result is not logged yet */

static int callee_at(const Machine *s, Word pc)
{
    for (unsigned i = 0; i < functions; i++)
        if (function[i].start == pc && (!function[i].bank || function[i].bank == s->bank)) return (int)i;
    return -1;
}

static void put_last(Machine *s)
{
    if (!last_pc) return;
    put(VALUE | (last_pc - f->start) / 4);
    put(result_of(s, instruction(s, last_pc)));
    last_pc = 0;
}

/* An argument of the call that is about to happen, when none is wider than a word. */
static Word argument_word(Machine *s, int i)
{
    return i < 4 ? s->cpu.r[4 + i] : big32(s->ram + ((s->cpu.r[29] + 4 * (Word)i) & 0x7fffff));
}

/* In every other run a callee mostly repeats its last result, as in a loop
 * that goes on while nothing happens. */
static bool steady;
static struct {
    unsigned run;
    Word v0;
} last_result[FUNCTIONS];

static void invent(Machine *s, int callee, Result *q)
{
    const Word *r = s->cpu.r, back = r[31];
    q->v0 = number();
    if (callee >= 0 && function[callee].result == POINTER)
        q->v0 = choose() & 7 ? some_pointer() : 0;
    else if (callee < 0 && choose() & 1)
        q->v0 = some_pointer();
    if (back >= f->start && back < f->end)
        q->v0 = compared_or(s, back, 2, (back - f->start) / 4 + (f->end - f->start) / 4, q->v0);
    if (callee >= 0)
        q->v0 = function[callee].result >= SIGNED16 ? narrowed(function[callee].result, q->v0)
                                                    : hinted(result_hint[callee], q->v0);
    if (callee >= 0 && steady) {
        if (last_result[callee].run == run_id && (choose() & 31)) q->v0 = last_result[callee].v0;
        last_result[callee].run = run_id;
        last_result[callee].v0 = q->v0;
    }
    q->v1 = number();
    q->f0 = fraction(256);
    q->f1 = 0;
    if (callee >= 0 && function[callee].result == DOUBLE) {
        const double d = real32(q->f0);
        uint64_t bits;
        memcpy(&bits, &d, 8);
        q->f0 = (Word)bits;
        q->f1 = (Word)(bits >> 32);
    }
    if (changes > CHANGES - 96) stop(s, TOO_LONG);
    /* What it writes: the caller's locals that it has pointers to, and now
     * and then a word that the function has used. */
    for (int i = 0; callee >= 0 && !function[callee].idle && i < (int)function[callee].count; i++) {
        unsigned size = function[callee].pointee[i];
        if (argument_word(s, i) - ENTRY_STACK + 0x1000 >= 0x1000) continue;
        /* A buffer of bytes comes with its size, which is an argument too. */
        if (function[callee].kind[i] == POINTER && size <= 1 && i < 3 && i + 1 < (int)function[callee].count &&
            r[5 + i] - 1 < 64)
            size = r[5 + i];
        for (unsigned at = 0, width; at < size && at < 64; at += width) {
            width = size - at >= 4 ? 4 : size - at >= 2 ? 2 : 1;
            change[changes++] = (Change){calls, i, at, number(), (int)width};
        }
    }
    if (results) return; /* C leaves open when a word is read around a call that changes it */
    if (callee >= 0 && function[callee].idle) return;
    for (unsigned n = choose() & 3; n-- && touches && changes < CHANGES - 96;) {
        const Word a = touch[choose() % touches];
        /* A word that holds an address in this function is in a jump table. */
        if (word_at(s, a) - f->start < f->end - f->start) continue;
        if (!in_stack(a) && a != CURRENT) change[changes++] = (Change){calls, -1, a, like(word_at(s, a)), 4};
    }
}

/* Every instruction is hooked. */
static bool service(Machine *s, Word pc)
{
    Registers *c = &s->cpu;
    Word *r = c->r;
    if (pc >= f->start && pc < f->end) {
        if (native) machine_fail(s, "call of the function itself", pc);
        put_last(s);
        last_pc = pc;
        before_access(s, pc);
        return false;
    }
    if (!native) {
        /* A jump table lies in memory that this run has written over. */
        if (last_pc && (instruction(s, last_pc - 4) & 0xfc1fffffu) == 8 && (instruction(s, last_pc - 4) >> 21 & 31) != 31)
            stop(s, TOO_LONG);
        put_last(s);
    }
    if (calls + 1 < MOST_CALLS) state_hash[native][calls + 1] = hash_memory(s);
    put(CALL);
    put(pc);
    put(r[29]);
    for (int i = 4; i < 8; i++) put(r[i]);
    for (int i = 16; i < 24; i++) put(r[i]);
    put(r[30]);
    put(r[31]);
    if (++calls >= most_calls || pc == EXIT) {
        put(0);
        put(0);
        put_frame(s, r[29]);
        if (calls < MOST_CALLS) log_end[native][calls] = length[native];
        stop(s, STOPPED);
    }
    Result *q = &result[calls % MOST_CALLS];
    if (!native) invent(s, callee_at(s, pc), q);
    put(q->v0);
    put(q->v1);
    put_frame(s, r[29]);
    if (calls < MOST_CALLS) log_end[native][calls] = length[native];
    for (unsigned i = 0; i < changes; i++) {
        const Change *e = &change[i];
        if (e->call == calls) apply(s, e->argument < 0 ? e->at : argument_word(s, e->argument) + e->at, e->value, e->width);
    }
    for (Word i = 1; i < 16; i++) r[i] = 0xdead0000u | (Word)calls << 8 | i;
    r[24] = 0xdead0018u;
    r[25] = 0xdead0019u;
    r[2] = q->v0;
    r[3] = q->v1;
    for (Word i = 2; i < 20; i++) c->f[i] = 0x7fc00000u | i;
    c->f[0] = q->f0;
    c->f[1] = q->f1;
    return true;
}

/* Runs --------------------------------------------------------------------- */

/* An original run ended at a bad address. Walk back through its log to the
 * load, result or argument that the address came from: later runs give that
 * a pointer, or a small number if it was an index. */
static void learn(Machine *s)
{
    static uint32_t entry[LOG_WORDS / 2];
    const uint32_t *log = logs[0];
    if (s->pc < f->start || s->pc >= f->end) return;
    unsigned reg = instruction(s, s->pc) >> 21 & 31;
    int hint = ADDRESS;
    long n = 0;
    for (size_t at = 33; at + 1 < length[0]; at += log[at] >> 24 == 1 ? 2 : CALL_WORDS + log[at + CALL_WORDS - 1])
        entry[n++] = (uint32_t)at;
    for (long j = n - 1; j >= 0; j--) {
        const uint32_t *e = log + entry[j];
        if (*e == CALL) {
            if (reg != 2) continue;
            const int callee = callee_at(s, e[1]);
            if (callee >= 0) result_hint[callee] = (uint8_t)hint;
            return;
        }
        const Word index = *e & 0xffffff, op = instruction(s, f->start + 4 * index), kind = op >> 26;
        const Word to = kind ? op >> 16 & 31 : op >> 11 & 31, rs = op >> 21 & 31, rt = op >> 16 & 31, what = op & 63;
        if ((!kind && (what == 8 || what == 13)) || (kind >= 1 && kind < 8) || (kind >= 16 && kind < 32) || kind >= 40)
            continue;
        if (to != reg) continue;
        if (kind >= 32) {
            if (rs != 29) load_hint[index] = kind == 35 ? (uint8_t)hint : INDEX;
            return;
        }
        if (kind == 15) return;
        if (kind) {
            reg = rs;
            if (!reg) return;
        } else if (what < 4) {
            reg = rt;
            hint = INDEX;
        } else if (!rt) {
            reg = rs;
        } else if (!rs) {
            reg = rt;
        } else {
            /* A sum. One part is the pointer and the other the index. */
            Word value[2] = {0, 0};
            bool found[2] = {false, false};
            for (long m = j - 1; m >= 0 && !(found[0] && found[1]); m--) {
                const uint32_t *w = log + entry[m];
                if (*w == CALL) break;
                const Word o = instruction(s, f->start + 4 * (*w & 0xffffff)), d = o >> 26 ? o >> 16 & 31 : o >> 11 & 31;
                if (!found[0] && d == rs) found[0] = true, value[0] = w[1];
                if (!found[1] && d == rt) found[1] = true, value[1] = w[1];
            }
            const bool first = value[0] - 0x80000000u < RAM_SIZE, second = value[1] - 0x80000000u < RAM_SIZE;
            reg = first && !second ? rt : rs;
            if (first != second) hint = INDEX;
        }
    }
    if (reg >= 4 && reg < 8) argument_hint[reg - 4] = (uint8_t)hint;
}

/* The end shows what the frame leaves behind. The native form may have no
 * frame of its own, but its log needs an end as well. */
static void put_return(Machine *s, unsigned frame)
{
    if (!f->frame) return;
    put(CALL);
    put(RETURN);
    put(ENTRY_STACK - frame);
    for (int i = 3; i < 19; i++) put(0);
    put_frame(s, ENTRY_STACK - frame);
}

static unsigned set_arguments(Machine *s, Registers *in, Word words[24])
{
    const bool floats = f->count && (f->kind[0] == FLOAT || f->kind[0] == DOUBLE);
    unsigned slot = 0;
    for (unsigned i = 0; i < f->count; i++) {
        const unsigned kind = f->kind[i];
        if (kind == WIDE || kind == DOUBLE) slot += slot & 1;
        if ((kind == FLOAT || kind == DOUBLE) && floats && i < 2) {
            const Word x = fraction(256), at = i ? 14 : 12;
            in->f[at] = x;
            if (kind == DOUBLE) {
                const double d = real32(x);
                uint64_t bits;
                memcpy(&bits, &d, 8);
                in->f[at] = (Word)bits;
                in->f[at + 1] = (Word)(bits >> 32);
            }
            slot += kind == DOUBLE ? 2 : 1;
            continue;
        }
        Word v = kind == POINTER ? (choose() & 15 ? some_pointer() : 0)
                 : kind == FLOAT ? fraction(256)
                                 : narrowed((int)kind, number());
        if (slot < 4) v = compared_or(s, f->start, 4 + slot, 2 * ((f->end - f->start) / 4) + slot, v);
        words[slot] = kind < FLOAT ? hinted(argument_hint[slot], v) : narrowed((int)kind, v);
        ++slot;
        if (kind == WIDE || kind == DOUBLE) words[slot++] = choose();
    }
    return slot;
}

/* Constants of the function itself, for number(). */
static void read_constants(Machine *s)
{
    compares = constants = variables = 0;
    Word high[32] = {0};
    for (Word pc = f->start; pc < f->end; pc += 4) {
        const Word op = instruction(s, pc), kind = op >> 26, low = op & 0xffff, rs = op >> 21 & 31, rt = op >> 16 & 31;
        const Word wide = (Word)(int16_t)op;
        if (kind == 15) high[rt] = low << 16;
        if ((kind == 9 || kind >= 32) && high[rs] >= 0x80000000u && high[rs] < 0x80800000u && variables < 256)
            variable[variables++] = high[rs] + wide;
        if (constants < 500) {
            if ((kind == 9 || kind == 10 || kind == 11) && rs != 29)
                constant[constants++] = wide, constant[constants++] = 0u - wide;
            else if (kind == 12 || kind == 13 || kind == 14)
                constant[constants++] = low;
            else if (kind == 15 && (low < 0x8000 || low > 0x80ff))
                constant[constants++] = low << 16;
        }
        if (compares >= 240) continue;
        if (kind == 10 || kind == 11) {
            compared[compares++] = wide;
        } else if (kind == 12 || kind == 14) {
            compared[compares++] = low;
        } else if (kind == 9 && op & 0x8000 && rs != 29) {
            /* `x - first < count`, as for a switch */
            for (Word next = pc + 4; next < pc + 12 && next < f->end; next += 4) {
                const Word o = instruction(s, next);
                if (o >> 26 != 11 && o >> 26 != 10) continue;
                compared[compares++] = 0u - wide;
                compared[compares++] = 0u - wide + (o & 0xffff) - 1;
                compared[compares++] = 0u - wide + (o & 0xffff) / 2;
                break;
            }
        } else if ((kind == 9 || kind == 13) && !rs) {
            for (Word next = pc; next < pc + 32 && next < f->end; next += 4) {
                const Word o = instruction(s, next), k = o >> 26;
                if ((k == 4 || k == 5 || k == 20 || k == 21) && ((o >> 21 & 31) == rt || (o >> 16 & 31) == rt)) {
                    compared[compares++] = kind == 9 ? wide : low;
                    break;
                }
            }
        }
    }
}

static void read_snapshot(const char *path)
{
    Snapshot *q = &snapshot[snapshots];
    FILE *in = fopen(path, "rb");
    const char *tag = strrchr(path, '_');
    q->ram = malloc(RAM_SIZE);
    if (!in || !tag || !q->ram || snapshots == SNAPSHOTS || fread(q->ram, 1, RAM_SIZE, in) != RAM_SIZE) {
        fprintf(stderr, "snapshot %s\n", path);
        exit(1);
    }
    fclose(in);
    q->bank = (unsigned)strtoul(tag + 1, NULL, 16);
    for (unsigned i = 0; i < 200000 && q->pointers < 3000; i++) {
        const Word v = big32(q->ram + 0x400 + (i * 2654435761u >> 8) * 4 % 0x6f0000);
        if (v >= 0x80090000u && v < 0x80600000u && !(v & 3)) q->pointer[q->pointers++] = v;
    }
    /* Thread records, the live ones twice, with their actors. */
    for (Word i = 0; i < 65; i++) q->pointer[q->pointers++] = 0x80000000u + THREAD_AREA + i * 0x720;
    Word at = 0x80111eacu;
    for (int i = 0; i < 64 && at - 0x80000000u < 0x700000; i++) {
        q->pointer[q->pointers++] = at;
        q->thread[q->threads++] = at;
        const Word actor = big32(q->ram + ((at + 0x6e0) & 0xffffff));
        for (int j = 0; j < 8 && actor - 0x80000400u < 0x6ffc00; j++) q->pointer[q->pointers++] = actor;
        at = big32(q->ram + (at & 0xffffff));
    }
    ++snapshots;
}

/* Low memory reads as zeros, so that a null record is empty and not code. */
enum { LOW_MEMORY = 0x20000 };
static uint8_t (*low_memory)[LOW_MEMORY];

static void show_function(bool shown)
{
    const Word at = f->start & 0xffffff;
    if (at >= LOW_MEMORY) return;
    for (unsigned i = 0; i < snapshots; i++) {
        if (shown)
            memcpy(snapshot[i].ram + at, low_memory[i] + at, f->end - f->start);
        else
            memset(snapshot[i].ram + at, 0, f->end - f->start);
    }
}

#ifndef _WIN32
static Machine *watched;
static void too_slow(int signal_number)
{
    (void)signal_number;
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGALRM);
    sigprocmask(SIG_UNBLOCK, &set, NULL);
    stop(watched, STUCK);
}
#endif

typedef struct {
    int calls, end;
    Registers left;
    bool vague; /* native code read a local that nothing had set */
} Outcome;

static Outcome run(Machine *s, const Registers *in, bool c, unsigned frame, bool timed)
{
    static Outcome out; /* longjmp keeps it */
    LiftState *l = &s->lift;
    const unsigned long long unset = l->leftovers;
    native = c;
    calls = 0;
    last_pc = 0;
    s->cpu = *in;
    s->contexts = NULL;
    s->leave = 0;
    *s->error = 0;
    hash_restart(s);
    s->budget = c ? 1u << 30 : STEPS;
    const int why = setjmp(s->trap);
    if (!why) {
#ifndef _WIN32
        if (timed) ualarm(300000, 0);
#else
        (void)timed;
#endif
        if (c) {
            lift_module.entry[f - function].entry(s);
        } else {
            execute(s, f->start);
            put_last(s);
        }
        put_return(s, frame);
        if (calls + 1 < MOST_CALLS) state_hash[c][calls + 1] = hash_memory(s), log_end[c][calls + 1] = length[c];
        out.end = ENDED;
    } else {
        out.end = why == 1 ? FAULTED : s->leave;
    }
#ifndef _WIN32
    if (timed) ualarm(0, 0);
#endif
    out.calls = calls;
    out.left = s->cpu;
    out.vague = l->leftovers != unset;
    return out;
}

/* The first call that the two forms make in different states, 0 if none:
 * another callee, other arguments or other memory. */
static struct {
    const char *what;
    Word original, native;
} why_apart;

static int apart_in(int call, const char *what, Word original, Word native_one)
{
    why_apart.what = what, why_apart.original = original, why_apart.native = native_one;
    return call;
}

/* Whether $a0 + k holds parameter k. With a float in front none does, and a
 * wide one moves those behind it. */
static bool in_register(const Function *e, unsigned k)
{
    if (k >= e->count || e->kind[0] == FLOAT) return false;
    for (unsigned i = 0; i <= k; i++)
        if (e->kind[i] == DOUBLE || e->kind[i] == WIDE) return false;
    return true;
}

static int first_apart(const Machine *s, const Outcome *a, const Outcome *b)
{
    static const char *const argument[] = {"a0", "a1", "a2", "a3"};
    int call = 1;
    for (size_t i = 33, j = 0;; call++) {
        while (i < length[0] && logs[0][i] >> 24 == 1) i += 2;
        while (j < length[1] && logs[1][j] >> 24 == 1) j += 2;
        if (i + CALL_WORDS > length[0] || j + CALL_WORDS > length[1] || call >= MOST_CALLS) break;
        const uint32_t *x = logs[0] + i, *y = logs[1] + j;
        if (x[1] != y[1]) return apart_in(call, "callee", x[1], y[1]);
        if (state_hash[0][call] != state_hash[1][call]) return apart_in(call, "memory", x[1], y[1]);
        const int callee = callee_at(s, x[1]);
        const Function *e = callee < 0 ? NULL : &function[callee];
        for (unsigned k = 0; e && k < 4 && k < e->count && x[1] != RETURN; k++) {
            if (!in_register(e, k)) break;
            const Word p = x[3 + k], q = y[3 + k];
            if (p >> 16 == 0xdead || (on_stack(p) && on_stack(q)) || narrowed((int)e->kind[k], p) == narrowed((int)e->kind[k], q))
                continue;
            return apart_in(call, argument[k], p, q);
        }
        i += CALL_WORDS + x[CALL_WORDS - 1];
        j += CALL_WORDS + y[CALL_WORDS - 1];
    }
    const bool cut = a->end == TOO_LONG || a->end == FAULTED || b->end == TOO_LONG || b->end == STUCK;
    if (cut) return 0;
    if (a->calls != b->calls || a->end != b->end) return apart_in(call, "end", (Word)a->end, (Word)b->end);
    if (a->end == ENDED && a->calls + 1 < MOST_CALLS && state_hash[0][a->calls + 1] != state_hash[1][a->calls + 1])
        return apart_in(call, "memory", RETURN, RETURN);
    if (a->end != ENDED) return 0;
    if (f->result == FLOAT)
        /* The host's own rules decide which operand's NaN a result keeps. */
        return a->left.f[0] == b->left.f[0] || (isnan(real32(a->left.f[0])) && isnan(real32(b->left.f[0])))
                   ? 0
                   : apart_in(call, "result", a->left.f[0], b->left.f[0]);
    if (f->result != NOTHING && f->result != DOUBLE && f->result != WIDE &&
        narrowed(f->result, a->left.r[2]) != narrowed(f->result, b->left.r[2]))
        return apart_in(call, "result", a->left.r[2], b->left.r[2]);
    return 0;
}

/* Both runs made the same calls and returned the same. */
static bool agree(const Outcome *a, const Outcome *b)
{
    if (!((a->calls == b->calls && a->end == b->end) ||
          ((a->end == TOO_LONG || a->end == FAULTED) && b->calls >= a->calls)))
        return false;
    for (size_t i = 33, j = 0;;) {
        while (i < length[0] && logs[0][i] >> 24 == 1) i += 2;
        while (j < length[1] && logs[1][j] >> 24 == 1) j += 2;
        if (i + CALL_WORDS > length[0] || j + CALL_WORDS > length[1]) break;
        if (logs[0][i + 1] != logs[1][j + 1]) return false;
        i += CALL_WORDS + logs[0][i + CALL_WORDS - 1];
        j += CALL_WORDS + logs[1][j + CALL_WORDS - 1];
    }
    if (a->end || b->end) return true;
    if (f->result == FLOAT) return a->left.f[0] == b->left.f[0];
    if (f->result == NOTHING || f->result == DOUBLE || f->result == WIDE) return true;
    return narrowed(f->result, a->left.r[2]) == narrowed(f->result, b->left.r[2]);
}

static bool wanted(const char *list, int n)
{
    for (char *end; *list; list = end) {
        if (strtol(list, &end, 10) == n && end != list) return true;
        if (end == list) return false;
    }
    return false;
}

/* Nobody sees what the saved registers hold during such a call. */
static bool is_quiet(int callee)
{
    return callee >= 0 && function[callee].quiet;
}

/* What a build with layouts keeps differently. One line for each kind. */
static bool check(const Machine *s, int number_of_run, unsigned *seen)
{
    static const char *const word[] = {"",   "callee", "sp", "a0", "a1", "a2", "a3", "s0", "s1",
                                       "s2", "s3",     "s4", "s5", "s6", "s7", "fp", "ra"};
    const LiftEntry *e = &lift_module.entry[f - function];
    bool wrong = false;
    int call = 0;
    for (size_t i = 33, j = 0;; call++) {
        while (i < length[0] && logs[0][i] >> 24 == 1) i += 2;
        while (j < length[1] && logs[1][j] >> 24 == 1) j += 2;
        if (i + CALL_WORDS > length[0] || j + CALL_WORDS > length[1]) return wrong;
        const uint32_t *a = logs[0] + i, *b = logs[1] + j;
        if (a[1] != b[1]) return wrong;
        const int callee = callee_at(s, a[1]);
        for (int k = 2; k < 17; k++) {
            if (a[k] == b[k] || a[k] >> 16 == 0xdead) continue; /* the original passes what an earlier call left */
            if (k > 6 && k < 16 && is_quiet(callee)) continue;
            if (k > 2 && k < 7 && !(callee >= 0 && in_register(&function[callee], (unsigned)k - 3))) continue;
            if (!(*seen >> k & 1))
                printf("%x %s: %s at call %d of run %d (%x): original %x, native %x\n", f->start, e->name, word[k], call,
                       number_of_run, a[1], a[k], b[k]);
            *seen |= 1u << k;
            wrong = true;
        }
        const unsigned n = a[CALL_WORDS - 1];
        for (unsigned k = 0; k < n && n == b[CALL_WORDS - 1]; k++) {
            bool loose = false;
            for (const short *z = e->loose; z && *z >= 0; z++) loose |= *z == (short)(4 * k);
            if (a[CALL_WORDS + k] == b[CALL_WORDS + k] || loose) continue;
            if (!(*seen >> 17 & 1))
                printf("%x %s: sp+%u at call %d of run %d (%x): original %x, native %x\n", f->start, e->name, 4 * k, call,
                       number_of_run, a[1], a[CALL_WORDS + k], b[CALL_WORDS + k]);
            *seen |= 1u << 17;
            wrong = true;
        }
        i += CALL_WORDS + a[CALL_WORDS - 1];
        j += CALL_WORDS + b[CALL_WORDS - 1];
    }
}

/* Did both forms leave the same memory outside the stack? Generated objects
 * can overlap in ways that the game's never do, and then the order in which
 * a compiler reads and writes them shows. */
static uint8_t left[0x800000], wrote[0x800000];
static Word stored[1 << 20];
static unsigned stores;

static void remember_memory(Machine *s, size_t before)
{
    for (unsigned i = 0; i < stores; i++) wrote[stored[i]] = 0;
    stores = 0;
    for (size_t i = before; i < s->lift.journal_len; i++) {
        const Word at = s->lift.journal[i].addr & 0x7fffff;
        if (on_stack(at) || wrote[at] || stores == sizeof stored / sizeof *stored) continue;
        wrote[at] = 1;
        left[at] = *span(s, 0x80000000u + at, 1);
        stored[stores++] = at;
    }
}

/* Two addresses of locals, which each compiler places in its own way? */
static bool both_locals(Machine *s, Word at)
{
    Word a = 0, b = 0;
    for (Word k = at & ~3u; k < (at & ~3u) + 4; k++) {
        if (wrote[k] != 1) return false;
        a = a << 8 | left[k];
        b = b << 8 | *span(s, 0x80000000u + k, 1);
    }
    return a >> 24 == b >> 24 && a - 0x80000000u < 0x800000 && b - 0x80000000u < 0x800000 && on_stack(a) && on_stack(b);
}

static bool same_memory(Machine *s, size_t before)
{
    bool same = true;
    for (size_t i = before; i < s->lift.journal_len; i++) {
        const Word at = s->lift.journal[i].addr & 0x7fffff;
        if (on_stack(at) || wrote[at]) continue;
        wrote[at] = 2; /* its first record has what was there before */
        same &= *span(s, 0x80000000u + at, 1) == s->lift.journal[i].old;
    }
    for (unsigned i = 0; i < stores; i++)
        same &= *span(s, 0x80000000u + stored[i], 1) == left[stored[i]] || both_locals(s, stored[i]);
    for (size_t i = before; i < s->lift.journal_len; i++) wrote[s->lift.journal[i].addr & 0x7fffff] = 0;
    for (unsigned i = 0; i < stores; i++) wrote[stored[i]] = 0;
    return same;
}

/* Drop the ends of logs that are longer than `most` words at a call that both have. */
static void trim(size_t most)
{
    size_t keep[2] = {33, 0};
    for (size_t i = 33, j = 0;;) {
        while (i < length[0] && logs[0][i] >> 24 == 1) i += 2;
        while (j < length[1] && logs[1][j] >> 24 == 1) j += 2;
        if (i >= length[0] || j >= length[1]) break;
        i += CALL_WORDS + logs[0][i + CALL_WORDS - 1];
        j += CALL_WORDS + logs[1][j + CALL_WORDS - 1];
        if (keep[0] > 33 && (i > most || j > most + most / 3)) break;
        keep[0] = i;
        keep[1] = j;
    }
    length[0] = keep[0];
    length[1] = keep[1];
}

/* Runs worth repeating, by their decisions. */
typedef struct {
    uint32_t *decisions;
    unsigned count, snapshot;
} Kept;

static void test(Machine *s, FILE *out, unsigned salt, int runs, int keep)
{
    const unsigned size = (f->end - f->start) / 4, index = (unsigned)(f - function);
    static Kept kept[4096];
    static uint8_t edge[1 << 16];
    uint8_t *covered = calloc(size + 1, 1);
    unsigned diverged[2] = {0, 0}; /* without and with an overlap */
    int differ[24];
    unsigned differing = 0;
    const char *want = getenv("WANT");
    unsigned kepts = 0, coverage = 0, choices[SNAPSHOTS], choice = 0, seen = 0;
    uint32_t header[6] = {MAGIC, index};
    const long at = out ? ftell(out) : 0;
    const unsigned frame = f->frame;
    LiftState *l = &s->lift;
    memset(edge, 0, sizeof edge);
    load_hint = calloc(size + 1, 1);
    sites = calloc(2 * size + 8, sizeof *sites);
    if (out) write_header(out, header);
    show_function(true);
    for (unsigned i = 0; i < snapshots; i++)
        if (!f->bank || snapshot[i].bank == f->bank) choices[choice++] = i;
    now = NULL;
    /* Longer where code is left that no run has reached, for as long as runs still find more. */
    int newest = 0, stuck = 0;
    for (int n = 0, still = 0; choice && (n < runs || (coverage < size && n < 20 * runs && n < newest + 4 * runs)); n++) {
        if (coverage == size && ++still > 400) break;
        if (stuck == 60) break; /* it waits for the hardware, and every such run costs its time limit */
        if (n % EPOCH == 0) {
            /* A wrong guess about a load can lock the way to other code. */
            memset(load_hint, 0, size + 1);
            memset(result_hint, 0, sizeof result_hint);
            memset(argument_hint, 0, sizeof argument_hint);
        }
        mix = (uint64_t)f->start << 32 ^ (uint64_t)salt * 0x1000003u ^ (uint64_t)n * 0x9e3779b1u;
        decided = repeat = recents = 0;
        unsigned which = choices[((unsigned)n + index) % choice];
        if (kepts && n % 200 >= 30) {
            const unsigned recent_ones = kepts < 12 ? kepts : 12;
            const Kept *k = &kept[draw() % 3 ? kepts - 1 - draw() % recent_ones : draw() % kepts];
            repeated = k->decisions;
            repeat = draw() % (k->count + 1);
            which = k->snapshot;
        }
        if (now != &snapshot[which]) {
            now = &snapshot[which];
            s->ram = now->ram;
            s->bank = now->bank;
            read_constants(s);
        }

        Registers in;
        Word words[24];
        const uint32_t kind = choose();
        memset(&in, 0, sizeof in);
        for (Word i = 1; i < 32; i++) in.r[i] = 0xc0000000u | (choose() & 0xfffff) << 4 | i >> 1;
        for (Word i = 0; i < 32; i++) in.f[i] = 0x7fc00000u | i;
        const unsigned slots = set_arguments(s, &in, words);
        in.r[29] = ENTRY_STACK;
        in.r[31] = 0x80000000u + RETURN_PC;
        l->journal_on = true;
        l->journal_len = 0;
        for (unsigned i = 0; i < slots; i++) {
            if (i < 4)
                in.r[4 + i] = words[i];
            else
                put32(s, ENTRY_STACK + 4 * i, words[i]);
        }
        put32(s, CURRENT, now->threads && choose() % 4 ? now->thread[choose() % now->threads]
                                                      : 0x80000000u + THREAD_AREA + choose() % 65 * 0x720);
        for (Word a = ENTRY_STACK - 0x600; a < ENTRY_STACK; a += 4) put32(s, a, 0xa5000000u | (results ? 0x5a5a : a & 0xffff));
        const size_t before = l->journal_len;

        length[0] = length[1] = 0;
        touches = changes = 0;
        first_overlap = -1;
        steady = kind >> 8 & 1;
        share = kind & 3 ? (kind & 3) == 1 ? 30 : 60 : 10;
        /* Some code waits for a loop's hundredth turn. */
        most_calls = (40 + (int)size / 6) * (n >= runs && n & 1 ? 10 : 1);
        native = false;
        put(START);
        for (int i = 0; i < 32; i++) put(in.r[i]);
        Outcome a = run(s, &in, false, frame, false);
        if (a.end == FAULTED && strstr(s->error, ": address ")) learn(s);
        if (a.end == FAULTED && strstr(s->error, "step budget")) a.end = TOO_LONG;
        for (unsigned i = 0; i < touches; i++) touched[(touch[i] & 0x1fffffff) >> 2] = 0;
        remember_memory(s, before);
        for (size_t i = l->journal_len; i-- > before;) *span(s, l->journal[i].addr, 1) = l->journal[i].old;
        l->journal_len = before;

        bool same = true, vague = false, memory = true;
        int apart = 0;
        if (!out && a.end == TOO_LONG && !a.calls) {
            same = true;
        } else {
            native = true;
            for (unsigned i = 0; i < changes; i++)
                if (change[i].call == -1) apply(s, change[i].at, change[i].value, change[i].width);
            if (a.end == TOO_LONG) most_calls = a.calls + 1;
            const Outcome b = run(s, &in, true, frame ? (out ? f->native_frame : frame) : 0, !out);
            vague = b.vague;
            stuck += b.end == STUCK;
            same = b.end == STUCK || agree(&a, &b);
            memory = same_memory(s, before) && b.end != STUCK;
            apart = vague || b.end == STUCK ? 0 : first_apart(s, &a, &b);
            if (apart) {
                const bool overlap = first_overlap >= 0 && first_overlap < apart;
                if (!diverged[overlap]++ && !out)
                    printf("%x %s: state apart at call %d of run %d: %s %x, native %x%s\n", f->start, lift_module.entry[index].name, apart,
                           n, why_apart.what, why_apart.original, why_apart.native, overlap ? ", after an overlap" : "");
                /* What came before still holds. */
                for (int k = 0; k < 2; k++) length[k] = apart > 1 ? log_end[k][apart - 1] : k ? 0 : 33;
                memory = same = true;
            }
            if (!out && !results && !vague && memory && b.end != STUCK && check(s, n, &seen) &&
                differing < sizeof(differ) / sizeof(*differ))
                differ[differing++] = n;
        }
        for (size_t i = l->journal_len; i-- > 0;) *span(s, l->journal[i].addr, 1) = l->journal[i].old;
        l->journal_len = 0;
        ++header[(same && memory) || vague ? 3 : 4];
        if (vague) continue;

        /* Which instructions ran, and which ran next to which. */
        bool fresh = false;
        Word previous = 0;
        for (size_t i = 33; i + 1 < length[0];) {
            if (logs[0][i] >> 24 != 1) {
                i += CALL_WORDS + logs[0][i + CALL_WORDS - 1];
                continue;
            }
            const Word x = logs[0][i] & 0xffffff, pair = (previous * 31 + x) & 0xffff;
            if (!covered[x]) covered[x] = 1, ++coverage, fresh = true, newest = n;
            if (!edge[pair]) edge[pair] = 1, fresh = true;
            previous = x;
            i += 2;
        }
        if (fresh && kepts < sizeof(kept) / sizeof(*kept)) {
            const unsigned count = decided < DECISIONS ? decided : DECISIONS;
            kept[kepts] = (Kept){malloc(4 * count + 4), count, which};
            memcpy(kept[kepts++].decisions, decision, 4 * count);
        }
        const int saved = (int)header[2];
        if (out && apart != 1 &&
            (want ? wanted(want, n) : saved < keep * 4 && (fresh || saved < keep / 2 || (n % 16 == 0 && saved < keep))) &&
            (a.calls || a.end == ENDED)) {
            trim(want ? LOG_WORDS : 120000);
            const uint32_t head[5] = {(uint32_t)n, (uint32_t)length[0], (uint32_t)length[1], (uint32_t)a.end, !memory};
            fwrite(head, 4, 5, out);
            fwrite(logs[0], 4, length[0], out);
            fwrite(logs[1], 4, length[1], out);
            ++header[2];
        }
    }
    show_function(false);
    header[5] = coverage;
    if (out) {
        const long end = ftell(out);
        fseek(out, at, SEEK_SET);
        write_header(out, header);
        fseek(out, end, SEEK_SET);
    } else {
        printf("%x %s %s: %u runs, %u behave differently, %u of %u instructions, %u apart, %u apart after an overlap", f->start,
               lift_module.entry[index].name, seen ? "DIFFERS" : "ok", header[3] + header[4], header[4], coverage, size, diverged[0],
               diverged[1]);
        for (unsigned i = 0; i < differing; i++) printf("%s%d", i ? " " : ", runs ", differ[i]);
        printf("\n");
        fflush(stdout);
    }
    for (unsigned i = 0; i < kepts; i++) free(kept[i].decisions);
    free(covered);
    free(load_hint);
    free(sites);
}

int main(int argc, char **argv)
{
    if (argc < 8 || !read_functions(argv[1])) return 2;
    results = !strncmp(argv[2], "--results=", 10);
    const char *list = results ? argv[2] + 10 : strncmp(argv[2], "--check=", 8) ? NULL : argv[2] + 8, *only = getenv("ONLY");
    const unsigned salt = getenv("SEED") ? (unsigned)strtoul(getenv("SEED"), NULL, 0) : 1;
    const unsigned part = (unsigned)atoi(argv[5]), parts = (unsigned)atoi(argv[6]);
    FILE *out = list ? NULL : fopen(argv[2], "wb");
    if (!list && !out) return 2;
    if (list && *list) only = list;
    bool *chosen = calloc(functions, sizeof *chosen);
    if (only) {
        FILE *in = fopen(only, "r");
        unsigned k;
        while (in && fscanf(in, "%u", &k) == 1)
            if (k < functions) chosen[k] = true;
        if (in) fclose(in);
    }
    for (int i = 7; i < argc; i++) read_snapshot(argv[i]);
    low_memory = malloc(snapshots * sizeof *low_memory);
    for (unsigned i = 0; i < snapshots; i++) {
        memcpy(low_memory[i], snapshot[i].ram, LOW_MEMORY);
        memset(snapshot[i].ram, 0, LOW_MEMORY);
    }
    /* The game's memory map with this file's service. A call ends where the
     * host takes over from the frame loop, so nothing after that is judged. */
    static MachineHost host;
    host.map = mkmsz_host.map;
    host.stops = mkmsz_host.stops;
    host.service = service;
    Stage *stage = calloc(1, sizeof *stage);
    Machine *s = &stage->machine;
    s->host = &host;
    s->lift.module = &lift_module;
    logs[0] = malloc(4 * (size_t)LOG_WORDS + 64);
    logs[1] = malloc(4 * (size_t)LOG_WORDS + 64);
    touched = calloc(RAM_SIZE / 4, 1);
    s->lift.live = calloc(lift_module.entries, 1);
    s->lift.calls = calloc(lift_module.entries, sizeof(*s->lift.calls));
    s->lift.used = calloc(lift_module.leftovers + 1, sizeof(*s->lift.used));
    /* Up to the end of the overlays. A wild jump beyond them runs into empty memory. */
    memset(s->hooks, 1, 0x300000 / 4);
#ifndef _WIN32
    watched = s;
    signal(SIGALRM, too_slow);
#endif
    for (unsigned k = part; k < functions; k += parts) {
        f = &function[k];
        if ((only && !chosen[k]) || f->end - f->start <= 4 || (list && !results && !lift_module.entry[k].exact)) continue;
        if (lift_module.entry[k].start != f->start) return 3;
        test(s, out, salt, atoi(argv[3]), atoi(argv[4]));
    }
    if (out) fclose(out);
    return 0;
}
