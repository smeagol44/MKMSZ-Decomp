/* Binding, interpreter calls and the comparison mode for lifted recovered C.
 *
 * AURORA_LIFT=off keeps every lifted function on the interpreter.
 * AURORA_LIFT_EXCLUDE=name,name keeps the named functions interpreted.
 * AURORA_LIFT_VERIFY=1 runs each call that enters from the interpreter twice:
 * natively, then (after undoing every write) with all lifted code disabled.
 * The interpreter's result is kept. Memory written by either run, outside the
 * dead stack below the entry SP, return registers and the stage's own state
 * must agree. AURORA_LIFT_VERIFY=strict stops the run at the first difference. */
#include "lift_runtime.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned find(const Stage *s, Word pc)
{
    unsigned lo = 0, hi = lift_count_total;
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
            clear = !s->hooks[i] || (e->overlay && s->hooks[i] == LIFT_HOOK);
        if (!clear || excluded(skip, e->name)) continue;
        l->live[k] = 1;
        s->hooks[first] = LIFT_HOOK;
    }
}

void lift_release(Stage *s)
{
    free(s->lift.live);
    free(s->lift.calls);
    free(s->lift.verified);
    free(s->lift.journal);
    memset(&s->lift, 0, sizeof(s->lift));
}

bool lift_live(const Stage *s, unsigned k)
{
    return s->lift.live[k] && !s->lift.interpret && (!lift_table[k].overlay || s->overlay == lift_table[k].overlay);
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
    /* actor_update_stage_contacts is the sole caller of the rope scan.
     * 80024CA0 copies s0 (the rope index) to a2 before 80024CA8 calls it.
     * A first-point hit consumes incoming s0 as the previous index. O32
     * argument marshalling alone therefore gives Wind an invalid point. */
    if (entry == 0x800258fcu && count == 4) s->cpu.r[16] = slots[2];
    if (fp.f12w == 4) s->cpu.f[12] = bits32((float)fp.f12);
    if (fp.f12w == 8) lift_set_fpair(s, 12, fp.f12);
    if (fp.f14w == 4) s->cpu.f[14] = bits32((float)fp.f14);
    if (fp.f14w == 8) lift_set_fpair(s, 14, fp.f14);
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (execute(s, entry) != RETURN_PC) fail(s, "lifted call did not return", entry);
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

typedef struct {
    Word addr;
    uint32_t seq;
    uint8_t old, final;
} Touched;

static int by_address(const void *a, const void *b)
{
    const Touched *x = a, *y = b;
    if (x->addr != y->addr) return x->addr < y->addr ? -1 : 1;
    return x->seq < y->seq ? -1 : x->seq > y->seq;
}

static void mismatch(Stage *s, unsigned k, const char *what, Word where, Word native, Word original)
{
    LiftState *l = &s->lift;
    if (!l->mismatches++)
        snprintf(l->first_mismatch, sizeof(l->first_mismatch), "step %u %s: %s %08x native %08x original %08x",
                 s->state.step + 1, lift_table[k].name, what, where, native, original);
    if (l->strict) fail(s, "lifted call differs", lift_table[k].start);
}

/* Run k natively, undo it, run the original instructions, compare. */
static void compare(Stage *s, unsigned k, Word pc)
{
    LiftState *l = &s->lift;
    Scalars before = scalars(s);
    Word entry_sp = s->cpu.r[29], ra = s->cpu.r[31];
    l->journal_len = 0;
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
    Touched *native_writes = malloc((native_len ? native_len : 1) * sizeof(*native_writes));
    if (!native_writes) fail(s, "lift compare", pc);
    for (size_t i = 0; i < native_len; i++) {
        Word a = l->journal[i].addr;
        native_writes[i] = (Touched){a, (uint32_t)i, l->journal[i].old, *span(s, a, 1)};
    }
    for (size_t i = native_len; i-- > 0;)
        *span(s, l->journal[i].addr, 1) = l->journal[i].old;
    restore(s, &before);
    l->journal_len = 0;
    l->sound_hash = 2166136261u;
    l->sound_events = 0;
    l->interpret = true;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (execute(s, pc) != RETURN_PC) fail(s, "compared call did not return", pc);
    l->interpret = l->shadow = l->journal_on = false;
    Registers result = s->cpu;
    s->cpu.r[31] = ra;
    ++l->compared;
    ++l->verified[k];

    size_t total = native_len + l->journal_len;
    Touched *all = malloc((total ? total : 1) * sizeof(*all));
    if (!all) fail(s, "lift compare", pc);
    memcpy(all, native_writes, native_len * sizeof(*all));
    for (size_t i = 0; i < l->journal_len; i++)
        all[native_len + i] = (Touched){l->journal[i].addr, (uint32_t)(native_len + i), l->journal[i].old, 0};
    qsort(all, total, sizeof(*all), by_address);
    qsort(native_writes, native_len, sizeof(*native_writes), by_address);
    Word low = l->min_sp;
    for (size_t i = 0, n = 0; i < total; i++) {
        Word a = all[i].addr;
        if (i && all[i - 1].addr == a) continue;
        /* Below the entry SP everything is dead after the return, and so is
         * the part of the sound constructors' private stack they used,
         * with its copied arguments. */
        if ((a >= low && a < entry_sp) || (a >= l->sound_sp && a < SOUND_STACK + 32)) continue;
        while (n < native_len && native_writes[n].addr < a)
            n++;
        Word native_value = all[i].old;
        size_t last = n;
        while (last < native_len && native_writes[last].addr == a)
            native_value = native_writes[last++].final;
        Word original = *span(s, a, 1);
        if (native_value != original) {
            mismatch(s, k, "byte", a, native_value, original);
            break;
        }
    }
    free(all);
    free(native_writes);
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
    StageLift v = {lift_count_total, 0, 0, 0, 0, ""};
    if (!s || !s->lift.live) return v;
    for (unsigned k = 0; k < lift_count_total; k++) {
        v.live += s->lift.live[k];
        v.calls += s->lift.calls[k];
    }
    v.compared = s->lift.compared;
    v.mismatches = s->lift.mismatches;
    v.first_mismatch = s->lift.first_mismatch;
    return v;
}

bool stage_lift_function(const Stage *s, unsigned k, StageLiftFunction *out)
{
    if (!s || !s->lift.live || k >= lift_count_total) return false;
    *out = (StageLiftFunction){lift_table[k].name, lift_table[k].start, s->lift.live[k] != 0, s->lift.calls[k],
                               s->lift.verified[k]};
    return true;
}
