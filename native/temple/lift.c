/* Binding, interpreter calls and the comparison mode for lifted recovered C.
 *
 * AURORA_LIFT=off keeps every lifted function on the interpreter.
 * AURORA_LIFT_EXCLUDE=name,name keeps the named functions interpreted.
 * AURORA_LIFT_VERIFY=1 runs each outermost lifted call twice: natively, then
 * (after undoing every write) with all lifted code disabled. A call that
 * reaches a thread switch runs once. The interpreter's result is kept. Memory
 * written by either run, outside the dead stack below the entry SP and saved
 * thread records, return registers and the stage's own state must agree.
 * AURORA_LIFT_VERIFY=strict stops the run at the first difference. */
#include "lift_runtime.h"
#include "context.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned find(const Stage *s, Word pc)
{
    unsigned lo = 0, hi = lift_count_total;
    if (!s->lift.live) return lift_count_total;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (lift_table[mid].start < pc)
            lo = mid + 1;
        else
            hi = mid;
    }
    for (; lo < lift_count_total && lift_table[lo].start == pc; ++lo)
        if (lift_live(s, lo)) return lo;
    return lift_count_total;
}

static bool excluded(const char *list, const char *name)
{
    size_t n = strlen(name);
    for (const char *p = list; p && *p;) {
        const char *end = strchr(p, ',');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (len == n && !strncmp(p, name, n)) return true;
        p = end ? end + 1 : NULL;
    }
    return false;
}

static bool pauses(const LiftEntry *e, Word at)
{
    for (unsigned i = 0; i < lift_pause_total; i++)
        if (lift_pauses[i].start == e->start && lift_pauses[i].address == at) return true;
    return false;
}

void lift_bind(Stage *s)
{
    LiftState *l = &s->lift;
    const char *mode = getenv("AURORA_LIFT"), *verify = getenv("AURORA_LIFT_VERIFY");
    const char *skip = getenv("AURORA_LIFT_EXCLUDE");
    if (!l->live) {
        size_t n = lift_count_total ? lift_count_total : 1;
        l->live = calloc(n, 1);
        l->calls = calloc(n, sizeof(*l->calls));
        l->verified = calloc(n, sizeof(*l->verified));
        if (!l->live || !l->calls || !l->verified) fail(s, "lift allocation", 0);
    }
    l->verify = verify && *verify && strcmp(verify, "0");
    l->strict = verify && !strcmp(verify, "strict");
    if (mode && !strcmp(mode, "off")) return;
    for (unsigned k = 0; k < lift_count_total; k++) {
        const LiftEntry *e = &lift_table[k];
        Word first = (e->start - 0x80000000u) / 4, last = (e->end - 0x80000000u) / 4;
        bool clear = e->start >= 0x80000000u && e->end > e->start && last <= sizeof(s->hooks);
        for (Word i = first; clear && i < last; i++)
            /* Different banks can overlap at any instruction. A hook is
             * only a hint to look up (loaded bank, PC), never a cached call. */
            clear = !s->hooks[i] || s->hooks[i] == BOUNDARY_HOOK || (e->overlay && s->hooks[i] == LIFT_HOOK) ||
                    (e->overlay && s->hooks[i] < OBSERVE_HOOK && s->hooks[i] > 1 &&
                     !bridge_claims(s->hooks[i], e->overlay)) ||
                    pauses(e, 0x80000000u + 4 * i) ||
                    /* A service at the entry keeps the first say. */
                    (i == first && s->hooks[i] < BOUNDARY_HOOK);
        if (!clear || excluded(skip, e->name) || (e->waits && !s->threads)) continue;
        bool guarded = s->hooks[first] && s->hooks[first] != LIFT_HOOK;
        l->live[k] = guarded ? 2 : 1;
        if (!guarded) s->hooks[first] = LIFT_HOOK;
    }
}

void lift_release(Stage *s)
{
    free(s->lift.live);
    free(s->lift.calls);
    free(s->lift.verified);
    free(s->lift.expected);
    free(s->lift.journal);
    memset(&s->lift, 0, sizeof(s->lift));
}

bool lift_live(const Stage *s, unsigned k)
{
    return s->lift.live[k] && !s->lift.interpret && (!lift_table[k].overlay || s->overlay == lift_table[k].overlay);
}

/* Whether recovered C may call k without going through its PC: no service
 * wants to see the call and no comparison should start there. */
bool lift_direct(const Stage *s, unsigned k)
{
    return s->lift.live[k] == 1 && !s->lift.interpret && (!s->lift.verify || s->lift.shadow) &&
           (!lift_table[k].overlay || s->overlay == lift_table[k].overlay);
}

Word lift_arg(Stage *s, unsigned slot)
{
    return slot < 4 ? s->cpu.r[4 + slot] : word_at(s, s->cpu.r[29] + 4 * slot);
}

/* trunc.w stops the interpreter outside the int range. */
int32_t lift_f2i(Stage *s, double x)
{
    if (!(x >= -2147483648.0 && x < 2147483648.0)) fail(s, "lifted float conversion", s->pc);
    return (int32_t)x;
}

/* GCC's unsigned conversion: subtract 2^31 at and above it, then trunc.w. */
uint32_t lift_f2u(Stage *s, double x)
{
    if (x < 2147483648.0) return (uint32_t)lift_f2i(s, x);
    return (uint32_t)lift_f2i(s, x - 2147483648.0) ^ 0x80000000u;
}

void lift_zero(Stage *s, Word a, Word n)
{
    for (Word i = 0; i < n; i++)
        put8(s, a + i, 0);
}

/* Ascending bytes, as GCC's inline block moves for these non-overlapping copies. */
Word lift_copy(Stage *s, Word to, Word from, Word n)
{
    for (Word i = 0; i < n; i++)
        put8(s, to + i, byte_at(s, from + i));
    return to;
}

void lift_divide_fault(Stage *s)
{
    fail(s, "lifted division trap", s->pc);
}

/* A local read before its first assignment, on a path nobody has traced to
 * the register or slot the original used. Zero keeps the run deterministic,
 * the count keeps it honest and strict comparison stops. */
Word lift_leftover(Stage *s, const char *what)
{
    LiftState *l = &s->lift;
    ++l->leftovers;
    unsigned i = 0;
    while (i < 8 && *l->leftover[i] && strcmp(l->leftover[i], what))
        ++i;
    if (i < 8) snprintf(l->leftover[i], sizeof(l->leftover[i]), "%s", what);
    if (l->strict) fail(s, what, 0);
    return 0;
}

/* Otherwise the registers and stack words themselves are still there. Only
 * tests can see the reads, and replace them with what the original machine held. */
Word lift_incoming(Stage *s, unsigned k)
{
    const LiftLeftover *e = &lift_leftovers[k];
    Word v = e->fixed ? e->value : s->cpu.r[e->place];
    if (s->lift.incoming) s->lift.incoming(s->lift.incoming_context, k, &v, 1);
    return v;
}

void lift_incoming_slot(Stage *s, unsigned k, Word sp)
{
    const LiftLeftover *e = &lift_leftovers[k];
    if (!s->lift.incoming && !e->fixed) return;
    Word v[8], at = sp + (Word)e->place, n = e->size / 4;
    if (n > 8) fail(s, "leftover size", k);
    for (Word i = 0; i < n; i++)
        v[i] = e->fixed ? e->value : word_at(s, at + 4 * i);
    if (s->lift.incoming) s->lift.incoming(s->lift.incoming_context, k, v, n);
    for (Word i = 0; i < n; i++)
        put32(s, at + 4 * i, v[i]);
}

/* An index past a label table jumps to whatever follows it. */
void lift_wild_jump(Stage *s)
{
    fail(s, "lifted jump table", s->pc);
}

/* Wait for the host. An unlisted wait could never end, like an original
 * instruction loop that exhausts the step budget. */
void lift_pause(Stage *s, Word at)
{
    if (!at) fail(s, "endless wait in lifted code", s->pc);
    if (s->lift.shadow) lift_abandon(s);
    context_pause(s, at);
}

LiftResult lift_call(Stage *s, Word entry, const Word *slots, unsigned count, LiftFloat fp)
{
    Registers saved = s->cpu;
    Word pc = s->pc, sp = s->cpu.r[29];
    for (unsigned i = 0; i < count; i++) {
        if (i < 4)
            s->cpu.r[4 + i] = slots[i];
        else
            put32(s, sp + 4 * i, slots[i]);
    }
    if (fp.f12w == 4) s->cpu.f[12] = bits32((float)fp.f12);
    if (fp.f12w == 8) lift_set_fpair(s, 12, fp.f12);
    if (fp.f14w == 4) s->cpu.f[14] = bits32((float)fp.f14);
    if (fp.f14w == 8) lift_set_fpair(s, 14, fp.f14);
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    Word off = entry - 0x80000000u;
    if (off >= sizeof(s->hooks) * 4 || !s->hooks[off / 4] || !service(s, entry)) {
        Word at = execute(s, entry);
        if (at == TITLE) context_leave(s, at);
        if (at != RETURN_PC) fail(s, "lifted call did not return", entry);
    }
    LiftResult r = {s->cpu.r[2], s->cpu.r[3], s->cpu.f[0], s->cpu.f[1]};
    s->cpu = saved;
    s->pc = pc;
    return r;
}

/* Every event the stage sends to the audio sink, field by field. While a
 * call is compared, its native run is muted and both runs are summarised. */
void lift_sound(Stage *s, const Sound *e)
{
    LiftState *l = &s->lift;
    if (l->verify) {
        const WessTrackParams *p = &e->params;
        const uint32_t fields[] = {(uint32_t)e->kind, e->step, (uint32_t)e->event, (uint32_t)e->tag, p->flags,
                                   p->level, p->pan, (uint16_t)p->patch, (uint16_t)p->pitch_bend, p->selector,
                                   p->control15, p->tempo, p->offset};
        for (unsigned i = 0; i < sizeof(fields) / sizeof(fields[0]); i++)
            l->sound_hash = (l->sound_hash ^ fields[i]) * 16777619u;
        ++l->sound_events;
    }
    if (!l->mute && s->sink) s->sink(s->context, e);
}

void lift_journal(Stage *s, Word a, Word n)
{
    LiftState *l = &s->lift;
    Word sp = s->cpu.r[29];
    /* The sound constructors run on their own stack (sound.c), which is
     * excluded on its own; it must not widen the caller's dead stack. */
    if (s->in_sound) {
        if (sp < l->sound_sp) l->sound_sp = sp;
    } else if (sp < l->min_sp)
        l->min_sp = sp;
    if (l->journal_len + n > l->journal_cap) {
        size_t cap = l->journal_cap ? l->journal_cap : 4096;
        while (cap < l->journal_len + n)
            cap *= 2;
        LiftWrite *grown = realloc(l->journal, cap * sizeof(*grown));
        if (!grown) fail(s, "lift journal", a);
        l->journal = grown;
        l->journal_cap = cap;
    }
    const uint8_t *p = span(s, a, n);
    for (Word i = 0; i < n; i++)
        l->journal[l->journal_len++] = (LiftWrite){a + i, p[i]};
}

typedef struct {
    Registers cpu;
    StageState state;
    Word file_address[256], sound_seed[3], pad;
    bool live, armed, in_sound;
    Word overlay;
} Scalars;

static Scalars scalars(const Stage *s)
{
    Scalars v;
    memset(&v, 0, sizeof(v));
    v.cpu = s->cpu;
    v.state = s->state;
    memcpy(v.file_address, s->file_address, sizeof(v.file_address));
    memcpy(v.sound_seed, s->sound_seed, sizeof(v.sound_seed));
    v.pad = s->pad;
    v.live = s->live;
    v.armed = s->armed;
    v.overlay = s->overlay;
    v.in_sound = s->in_sound;
    return v;
}

static void restore(Stage *s, const Scalars *v)
{
    s->cpu = v->cpu;
    s->state = v->state;
    memcpy(s->file_address, v->file_address, sizeof(v->file_address));
    memcpy(s->sound_seed, v->sound_seed, sizeof(v->sound_seed));
    s->pad = v->pad;
    s->live = v->live;
    s->armed = v->armed;
    s->overlay = v->overlay;
    s->in_sound = v->in_sound;
}

static void mismatch(Stage *s, unsigned k, const char *what, Word where, Word native, Word original)
{
    LiftState *l = &s->lift;
    if (!l->mismatches++)
        snprintf(l->first_mismatch, sizeof(l->first_mismatch), "step %u %s: %s %08x native %08x original %08x",
                 s->state.step + 1, lift_table[k].name, what, where, native, original);
    if (l->strict) fail(s, "lifted call differs", lift_table[k].start);
}

/* A saved context holds the caller's registers and stack pointer. */
static bool in_saved(const LiftState *l, Word a)
{
    for (unsigned i = 0; i < l->saves; i++)
        if (a - l->saved[i] < 48) return true;
    return false;
}

/* Run k natively, undo it, run the original instructions, compare. */
static void compare(Stage *s, unsigned k, Word pc)
{
    LiftState *l = &s->lift;
    Scalars before = scalars(s);
    Word entry_sp = s->cpu.r[29], ra = s->cpu.r[31];
    l->original = false;
    if (setjmp(l->retreat)) {
        /* Reached a thread switch, which two runs cannot share. Undo the
         * attempt and run once, natively. Its callees are compared one by
         * one, and the paired machines (lockstep) cover its own effects. */
        for (size_t i = l->journal_len; i-- > 0;)
            *span(s, l->journal[i].addr, 1) = l->journal[i].old;
        restore(s, &before);
        l->shadow = l->journal_on = l->mute = false;
        ++l->switched;
        lift_table[k].entry(s);
        return;
    }
    l->journal_len = 0;
    l->saves = 0;
    l->min_sp = entry_sp;
    l->sound_sp = SOUND_STACK;
    l->journal_on = l->shadow = l->mute = true;
    l->sound_hash = 2166136261u;
    l->sound_events = 0;
    lift_table[k].entry(s);
    l->mute = false;
    Scalars native = scalars(s);
    uint32_t native_sound = l->sound_hash, native_events = l->sound_events;
    size_t native_len = l->journal_len;
    /* A transfer can touch hundreds of thousands of bytes. Use one
     * sparse reset over RAM instead of sorting two byte logs per call.
     * Zero means unseen, otherwise the entry holds the final byte + 1.
     * Walk backwards to undo the native run. The first value observed
     * for each physical address is its last write, including aliases. */
    if (!l->expected) {
        l->expected = calloc(RAM_SIZE, sizeof(*l->expected));
        if (!l->expected) fail(s, "lift compare", pc);
    }
    for (size_t i = native_len; i-- > 0;) {
        LiftWrite w = l->journal[i];
        uint8_t *p = span(s, w.addr, 1);
        uint16_t *expected = &l->expected[p - s->ram];
        if (!*expected) *expected = (uint16_t)(*p + 1);
        *p = w.old;
    }
    restore(s, &before);
    /* Append the original run to the journal. Keep both halves until
     * the comparison, including writes present on only one side. */
    l->sound_hash = 2166136261u;
    l->sound_events = 0;
    l->interpret = l->original = true;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (execute(s, pc) != RETURN_PC) fail(s, "compared call did not return", pc);
    l->interpret = l->shadow = l->journal_on = false;
    Registers result = s->cpu;
    s->cpu.r[31] = ra;
    ++l->compared;
    ++l->verified[k];

    /* For bytes touched only by the original, the expected value
     * is the byte before its first store. */
    for (size_t i = native_len; i < l->journal_len; ++i) {
        LiftWrite w = l->journal[i];
        uint16_t *expected = &l->expected[span(s, w.addr, 1) - s->ram];
        if (!*expected) *expected = (uint16_t)(w.old + 1);
    }
    bool different = false;
    for (size_t i = 0; i < l->journal_len; ++i) {
        Word a = l->journal[i].addr;
        uint8_t *p = span(s, a, 1);
        uint16_t *expected = &l->expected[p - s->ram];
        if (!*expected) continue;
        Word value = *expected - 1u;
        *expected = 0;
        /* Ignore only dead stack bytes, not the gap between the
         * normal and sound stacks. */
        if ((a >= l->min_sp && a < entry_sp) || (a >= l->sound_sp && a < SOUND_STACK + 32) || in_saved(l, a))
            continue;
        if (!different && value != *p) {
            mismatch(s, k, "byte", a, value, *p);
            different = true;
        }
    }
    switch (lift_table[k].ret) {
    case 2:
        if (native.cpu.r[3] != result.r[3]) mismatch(s, k, "v1", 3, native.cpu.r[3], result.r[3]);
        /* fallthrough */
    case 1:
        if (native.cpu.r[2] != result.r[2]) mismatch(s, k, "v0", 2, native.cpu.r[2], result.r[2]);
        break;
    case 4:
        if (native.cpu.f[1] != result.f[1]) mismatch(s, k, "f1", 1, native.cpu.f[1], result.f[1]);
        /* fallthrough */
    case 3:
        if (native.cpu.f[0] != result.f[0]) mismatch(s, k, "f0", 0, native.cpu.f[0], result.f[0]);
        break;
    }
    for (unsigned i = 16; i < 24; i++)
        if (native.cpu.r[i] != result.r[i]) mismatch(s, k, "callee register", i, native.cpu.r[i], result.r[i]);
    for (unsigned i = 20; i < 32; i++)
        if (native.cpu.f[i] != result.f[i]) mismatch(s, k, "callee float", i, native.cpu.f[i], result.f[i]);
    if (native.cpu.r[29] != result.r[29] || native.cpu.r[30] != result.r[30])
        mismatch(s, k, "frame", 29, native.cpu.r[29], result.r[29]);
    Scalars now = scalars(s);
    if (memcmp(&native.state, &now.state, sizeof(now.state)) ||
        memcmp(native.file_address, now.file_address, sizeof(now.file_address)) ||
        memcmp(native.sound_seed, now.sound_seed, sizeof(now.sound_seed)) ||
        native.overlay != now.overlay || native.live != now.live || native.armed != now.armed ||
        native.pad != now.pad || native.in_sound != now.in_sound)
        mismatch(s, k, "stage state", 0, 0, 0);
    if (native_events != l->sound_events || native_sound != l->sound_hash)
        mismatch(s, k, "sound events", native_events, native_sound, l->sound_hash);
}

void lift_saved(Stage *s, Word record)
{
    LiftState *l = &s->lift;
    if (in_saved(l, record)) return;
    if (l->saves == sizeof(l->saved) / sizeof(l->saved[0])) fail(s, "saved contexts", record);
    l->saved[l->saves++] = record;
}

void lift_abandon(Stage *s)
{
    if (s->lift.original) fail(s, "only the original call switches threads", s->pc);
    longjmp(s->lift.retreat, 1);
}

bool lift_bound(const Stage *s, Word pc)
{
    return find(s, pc) != lift_count_total;
}

bool lift_service(Stage *s, Word pc)
{
    LiftState *l = &s->lift;
    unsigned k = find(s, pc);
    if (k == lift_count_total) return false;
    if (l->verify && !l->shadow) {
        compare(s, k, pc);
        return true;
    }
    lift_table[k].entry(s);
    return true;
}

StageLift stage_lift(const Stage *s)
{
    StageLift v = {lift_count_total, 0, 0, 0, 0, "", 0, {""}, 0};
    if (!s || !s->lift.live) return v;
    for (unsigned k = 0; k < lift_count_total; k++) {
        v.live += s->lift.live[k] != 0;
        v.calls += s->lift.calls[k];
    }
    v.compared = s->lift.compared;
    v.mismatches = s->lift.mismatches;
    v.first_mismatch = s->lift.first_mismatch;
    v.leftovers = s->lift.leftovers;
    v.switched = s->lift.switched;
    for (unsigned i = 0; i < 8; i++)
        v.leftover[i] = s->lift.leftover[i];
    return v;
}

bool stage_lift_function(const Stage *s, unsigned k, StageLiftFunction *out)
{
    if (!s || !s->lift.live || k >= lift_count_total) return false;
    *out = (StageLiftFunction){lift_table[k].name, lift_table[k].start, s->lift.live[k] != 0, s->lift.calls[k],
                               s->lift.verified[k]};
    return true;
}
