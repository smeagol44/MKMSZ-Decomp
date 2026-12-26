/* Binding, interpreter calls and the comparison mode for lifted recovered C.
 *
 * BYWARD_LIFT=off keeps every lifted function on the interpreter.
 * BYWARD_LIFT_EXCLUDE=name,name keeps the named functions interpreted.
 * BYWARD_LIFT_VERIFY=1 runs each outermost lifted call twice: natively, then
 * (after undoing every write) with all lifted code disabled. A call that
 * reaches a thread switch runs once. The interpreter's result is kept. Memory
 * written by either run, outside the dead stack below the entry SP and saved
 * thread records, return registers and the game's own state must agree.
 * BYWARD_LIFT_VERIFY=strict stops the run at the first difference.
 * BYWARD_LIFT_UNPROVEN=stop ends the run at a place whose exactness nothing
 * has shown. By default it says so, counts it and goes on. */
#include <byward/context.h>
#include <byward/lift.h>
#include <stdio.h>
#include <stdlib.h>

static const LiftModule no_module = {0};

enum { RESIDUE = 176 }; /* deeper bytes are never read before they are set */

static unsigned first(const LiftModule *m, Word pc)
{
    unsigned lo = 0, hi = m->entries;
    while (lo < hi) {
        unsigned mid = (lo + hi) / 2;
        if (m->entry[mid].start < pc)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

enum { NONE = UINT32_MAX };

/* The function at pc in the loaded banks, whether or not it may run now. */
static unsigned find_entry(const Machine *s, Word pc)
{
    const LiftModule *m = s->lift.module;
    for (unsigned k = first(m, pc); k < m->entries && m->entry[k].start == pc; ++k)
        if (!m->entry[k].bank || m->entry[k].bank == s->bank) return k;
    return NONE;
}

static unsigned find(Machine *s, Word pc)
{
    const LiftModule *m = s->lift.module;
    if (!m) return NONE;
    for (unsigned k = first(m, pc); k < m->entries && m->entry[k].start == pc; ++k)
        if (lift_live(s, k)) return k;
    return NONE;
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

static bool pauses(const LiftModule *m, const LiftEntry *e, Word at)
{
    for (unsigned i = 0; i < m->pauses; i++)
        if (m->pause[i].start == e->start && m->pause[i].address == at) return true;
    return false;
}

void lift_bind(Machine *s)
{
    LiftState *l = &s->lift;
    const LiftModule *m = s->host->lifted ? s->host->lifted : &no_module;
    const char *mode = getenv("BYWARD_LIFT"), *verify = getenv("BYWARD_LIFT_VERIFY");
    const char *skip = getenv("BYWARD_LIFT_EXCLUDE"), *unproven = getenv("BYWARD_LIFT_UNPROVEN");
    if (!l->live) {
        size_t n = m->entries + 1;
        l->live = calloc(n, 1);
        l->calls = calloc(n, sizeof(*l->calls));
        l->verified = calloc(n, sizeof(*l->verified));
        l->reach = calloc(n, RESIDUE / 8);
        l->keeps = calloc(n, 1);
        l->used = calloc(m->leftovers + 1, sizeof(*l->used));
        l->declined = calloc(n, sizeof(*l->declined));
        l->snapshots = calloc(3, s->state_size + 1);
        if (!l->live || !l->calls || !l->verified || !l->reach || !l->keeps || !l->used || !l->declined || !l->snapshots)
            machine_fail(s, "lift allocation", 0);
        l->module = m;
    }
    l->verify = verify && *verify && strcmp(verify, "0");
    l->strict = verify && !strcmp(verify, "strict");
    l->stop = l->strict || (unproven && !strcmp(unproven, "stop"));
    if (mode && !strcmp(mode, "off")) return;
    for (unsigned k = 0; k < m->leftovers; k++)
        if (m->leftover[k].shared && m->leftover[k].place + RESIDUE < 8) machine_fail(s, "leftover depth", k);
    for (unsigned k = 0; k < m->entries; k++) {
        const LiftEntry *e = &m->entry[k];
        Word first = (e->start - 0x80000000u) / 4, last = (e->end - 0x80000000u) / 4;
        bool clear = e->start >= 0x80000000u && e->end > e->start && last <= sizeof(s->hooks);
        for (Word i = first; clear && i < last; i++)
            /* Different banks can overlap at any instruction. A hook is
             * only a hint to look up (loaded bank, PC), never a cached call. */
            clear = !s->hooks[i] || s->hooks[i] == BOUNDARY_HOOK || (e->bank && s->hooks[i] == LIFT_HOOK) ||
                    (e->bank && s->hooks[i] < CONTEXT_HOOK && s->host->claims &&
                     !s->host->claims(s->hooks[i], e->bank)) ||
                    pauses(m, e, 0x80000000u + 4 * i) ||
                    /* A service at the entry keeps the first say. */
                    (i == first && s->hooks[i] < BOUNDARY_HOOK);
        if (!clear || excluded(skip, e->name) || (e->waits && !s->threads)) continue;
        if (s->host->replaced && s->host->replaced(s, e->start, e->end, e->bank)) continue;
        bool guarded = s->hooks[first] && s->hooks[first] != LIFT_HOOK;
        l->live[k] = guarded ? 2 : 1;
        if (!guarded) s->hooks[first] = LIFT_HOOK;
    }
}

void lift_release(Machine *s)
{
    free(s->lift.live);
    free(s->lift.reach);
    free(s->lift.keeps);
    free(s->lift.used);
    free(s->lift.declined);
    free(s->lift.calls);
    free(s->lift.verified);
    free(s->lift.expected);
    free(s->lift.journal);
    free(s->lift.snapshots);
    memset(&s->lift, 0, sizeof(s->lift));
}

/* Some process bodies read a register or stack word that nothing in them has
 * set. The game reuses thread records without clearing them, so the word is
 * what the previous thread in the record left. To keep those words exact,
 * a function stays on the original instructions inside guest threads if
 *   - it can be on the thread's stack while the thread waits, and it uses a
 *     saved register, or
 *   - it can write one of the stack words, which lie just below the end of
 *     the thread's stack, other than by saving registers at its start. Its
 *     caller is then interpreted or has an exact layout, so those registers
 *     are exact and native execution makes the same saves (save_registers).
 *     The same goes for arguments that it stores in the caller's frame.
 * The original instructions themselves tell which ones do. */

/* Bytes below the end of a thread's stack that such a body reads. */
static bool residue(const LiftModule *m, Word deep, Word shallow)
{
    for (unsigned k = 0; k < m->leftovers; k++) {
        const LiftLeftover *e = &m->leftover[k];
        if (!e->shared || e->place > 0) continue;
        /* Some threads start eight bytes further down. */
        Word from = (Word)-e->place + 8, to = (Word)-e->place - e->size;
        if (deep > to && shallow < from) return true;
    }
    return false;
}

/* Whether the instruction at `at` saves $s0-$s7, $fp or $ra in the frame, before
 * the first branch of the function that starts at `start`. */
static bool save(const Machine *s, Word start, Word at)
{
    Word op = big32(s->ram + (at - 0x80000000u)), what = op >> 16 & 31;
    if (op >> 26 != 43 || (op >> 21 & 31) != 29 || !((what >= 16 && what < 24) || what >= 30)) return false;
    for (Word a = start; a < at; a += 4) {
        Word o = big32(s->ram + (a - 0x80000000u)), kind = o >> 26, to = kind ? o >> 16 & 31 : o >> 11 & 31;
        if ((kind && kind < 8) || (kind >= 20 && kind < 24) || (kind == 17 && (o >> 21 & 31) == 8) ||
            (!kind && ((o & 63) == 8 || (o & 63) == 9)))
            return a + 4 == at && kind < 20; /* the delay slot still belongs to it */
        if (to == what && kind < 40) return false; /* it no longer holds the caller's value */
    }
    return true;
}

/* Whether the instruction at `at` puts an argument that came in a register
 * into its home in the caller's frame, before anything else can change it. */
static bool homes(const Machine *s, Word start, Word at)
{
    Word op = big32(s->ram + (at - 0x80000000u)), what = op >> 16 & 31, frame = 0;
    const bool real = op >> 26 == 57;
    if ((!real && op >> 26 != 43) || (op >> 21 & 31) != 29) return false;
    if (real ? what != 12 && what != 14 : what < 4 || what > 7) return false;
    for (Word a = start; a < at; a += 4) {
        Word o = big32(s->ram + (a - 0x80000000u)), kind = o >> 26, to = kind ? o >> 16 & 31 : o >> 11 & 31;
        if (o >> 16 == 0x27bd) {
            frame = 0u - (Word)(int16_t)o;
            continue;
        }
        if ((kind < 8 && (kind || (o & 63) == 8 || (o & 63) == 9)) || (kind >= 16 && kind < 24)) return false;
        if (kind == 49 || kind == 53 || (!real && to == what && kind < 40)) return false;
    }
    return (int16_t)op >= (int16_t)frame && (int16_t)op < (int16_t)(frame + 16);
}

/* Kinds of store at the start of a function that native code makes too:
 * the caller's saved registers, or arguments that came in registers. */
enum { SAVES = 3, HOMES = 4 };

/* Whether the original function at pc, entered `depth` bytes below the end of
 * a thread's stack, can write one of them. Answers yes when unsure. With
 * `saving`, those stores only set it to their kind, HOMES if both occur. */
static bool reaches(Machine *s, Word pc, Word depth, unsigned nested, uint8_t *saving)
{
    if (depth >= RESIDUE) return false;
    unsigned k = find_entry(s, pc);
    Word where = pc - 0x80000000u;
    const MachineMap *map = &s->host->map;
    if (where == map->save || where == map->resume || where == map->change || where == map->restart)
        return false; /* they write the thread's record, not its stack */
    if (k == NONE || nested > 8) return true;
    if (s->lift.module->entry[k].assembly) return false;
    Word frame = 0;
    for (Word at = s->lift.module->entry[k].start; at < s->lift.module->entry[k].end; at += 4) {
        Word op = big32(s->ram + (at - 0x80000000u)), kind = op >> 26, base = op >> 21 & 31, to = op >> 16 & 31;
        Word offset = (Word)(int16_t)op;
        if (kind == 9 && base == 29 && to == 29) {
            if ((int16_t)op < 0) {
                if (frame) return true;
                frame = 0u - offset;
            }
        } else if (kind == 9 && base == 29) {
            /* The address of a local. Anything above it may be written. */
            if (residue(s->lift.module, depth + frame - offset, depth)) return true;
        } else if (kind >= 40 && kind != 49 && kind != 53 && base == 29) {
            Word deep = depth + frame - offset, size = kind == 40 ? 1 : kind == 41 ? 2 : kind == 61 ? 8 : 4;
            if (!residue(s->lift.module, deep, deep - size)) continue;
            if (!saving) return true;
            if (homes(s, s->lift.module->entry[k].start, at))
                *saving = HOMES;
            else if (!frame || !save(s, s->lift.module->entry[k].start, at))
                return true;
            else if (!*saving)
                *saving = SAVES;
        } else if (kind == 3) {
            if (reaches(s, (at & 0xf0000000u) | (op & 0x3ffffff) << 2, depth + frame, nested + 1, NULL)) return true;
        } else if (kind == 2) {
            Word to_pc = (at & 0xf0000000u) | (op & 0x3ffffff) << 2;
            if (to_pc < s->lift.module->entry[k].start || to_pc >= s->lift.module->entry[k].end) return true;
        } else if (!kind && ((op & 63) == 9 || (op >> 11 & 31) == 29 ||
                             ((op & 63) != 8 && (base == 29 || to == 29) && (op & 63) != 24)))
            return true; /* a call through a pointer, or arithmetic with the stack pointer */
    }
    return false;
}

/* Whether the original changes $s0-$s7 or $fp, also if it restores them. */
static bool saves(const Machine *s, unsigned k)
{
    for (Word at = s->lift.module->entry[k].start; at < s->lift.module->entry[k].end; at += 4) {
        Word op = big32(s->ram + (at - 0x80000000u)), kind = op >> 26, to = kind ? op >> 16 & 31 : op >> 11 & 31;
        bool writes = !kind || (kind >= 8 && kind < 16) || (kind >= 32 && kind < 40) ||
                      (kind == 17 && !(op >> 21 & 31));
        if (writes && ((to >= 16 && to < 24) || to == 30)) return true;
    }
    return false;
}

/* What the original does with registers at the start of k, for the words above. */
static void save_registers(Machine *s, unsigned k)
{
    Word sp = s->cpu.r[29], depth = s->process_end - sp, frame = 0;
    if (!s->process || s->lift.every || depth >= RESIDUE || s->lift.reach[k * (RESIDUE / 8) + depth / 8] < SAVES) return;
    for (Word at = s->lift.module->entry[k].start; at < s->lift.module->entry[k].end; at += 4) {
        Word op = big32(s->ram + (at - 0x80000000u));
        if (op >> 16 == 0x27bd) {
            if (frame) break;
            frame = 0u - (Word)(int16_t)op;
        } else if (save(s, s->lift.module->entry[k].start, at))
            lift_u32(s, sp - frame + (Word)(int16_t)op, s->cpu.r[op >> 16 & 31]);
        else if (homes(s, s->lift.module->entry[k].start, at))
            lift_u32(s, sp - frame + (Word)(int16_t)op, (op >> 26 == 57 ? s->cpu.f : s->cpu.r)[op >> 16 & 31]);
    }
}

Word lift_aside(Machine *s, Word fp)
{
    const Word at = fp - 0x80000000u;
    const MachineMap *map = &s->host->map;
    if (at >= map->threads && at < map->threads_end) return fp + map->threads_aside;
    if (at >= RAM_SIZE) {
        const Region *r = region_find(&s->regions, fp);
        if (r && fp - r->base < r->aside) return fp + r->aside;
        machine_fail(s, "frame outside the stacks", fp);
    }
    if (at < map->host_stacks) machine_fail(s, "frame outside the stacks", fp);
    return fp - map->host_aside;
}

/* The original's stack frame. */
static Word frame_of(const Machine *s, unsigned k)
{
    for (Word at = s->lift.module->entry[k].start; at < s->lift.module->entry[k].end; at += 4) {
        Word op = big32(s->ram + (at - 0x80000000u));
        if (op >> 16 == 0x27bd && op & 0x8000) return 0u - (Word)(int16_t)op;
    }
    return 0;
}

/* Whether k may run natively now. */
static bool allowed(Machine *s, unsigned k)
{
    if (!s->process || s->lift.every) return true;
    if (s->lift.module->entry[k].waits && !s->lift.module->entry[k].exact) {
        uint8_t *known = &s->lift.keeps[k];
        if (!*known) *known = saves(s, k) ? 2 : 1;
        if (*known == 2) return false;
    }
    Word depth = s->process_end - s->cpu.r[29];
    if (depth >= RESIDUE) return true;
    /* Depths are multiples of eight. Remember each answer. */
    uint8_t *known = &s->lift.reach[k * (RESIDUE / 8) + depth / 8];
    if (depth & 7) return false;
    if (!*known && s->lift.module->entry[k].exact) {
        /* Its callees are judged when it calls them. */
        const Word frame = frame_of(s, k);
        *known = 1;
        for (const short *at = s->lift.module->entry[k].loose; *at >= 0; at++)
            if (residue(s->lift.module, depth + frame - (Word)*at, depth + frame - (Word)*at - 4)) *known = 2;
    }
    if (!*known) {
        uint8_t saving = 0;
        *known = reaches(s, s->lift.module->entry[k].start, depth, 0, &saving) ? 2 : saving ? saving : 1;
    }
    return *known != 2;
}

bool lift_live(Machine *s, unsigned k)
{
    if (!s->lift.live[k] || s->lift.interpret || (s->lift.module->entry[k].bank && s->bank != s->lift.module->entry[k].bank)) return false;
    if (allowed(s, k)) return true;
    s->lift.declined[k]++;
    return false;
}

/* Whether recovered C may call k without going through its PC: no service
 * wants to see the call and no comparison should start there. */
bool lift_direct(Machine *s, unsigned k)
{
    if (s->lift.live[k] != 1 || (s->lift.verify && !s->lift.shadow) || !lift_live(s, k)) return false;
    /* The argument registers hold something else here. lift_call sets them. */
    const Word depth = s->process_end - s->cpu.r[29];
    if (s->process && !s->lift.every && depth < RESIDUE && s->lift.reach[k * (RESIDUE / 8) + depth / 8] == HOMES) return false;
    save_registers(s, k);
    return true;
}

Word lift_arg(Machine *s, unsigned slot)
{
    return slot < 4 ? s->cpu.r[4 + slot] : word_at(s, s->cpu.r[29] + 4 * slot);
}

/* trunc.w stops the interpreter outside the int range. */
int32_t lift_f2i(Machine *s, double x)
{
    if (!(x >= -2147483648.0 && x < 2147483648.0)) machine_fail(s, "lifted float conversion", s->pc);
    return (int32_t)x;
}

/* GCC's unsigned conversion: subtract 2^31 at and above it, then trunc.w. */
uint32_t lift_f2u(Machine *s, double x)
{
    if (x < 2147483648.0) return (uint32_t)lift_f2i(s, x);
    return (uint32_t)lift_f2i(s, x - 2147483648.0) ^ 0x80000000u;
}

void lift_zero(Machine *s, Word a, Word n)
{
    for (Word i = 0; i < n; i++)
        put8(s, a + i, 0);
}

/* Ascending bytes, as GCC's inline block moves for these non-overlapping copies. */
Word lift_copy(Machine *s, Word to, Word from, Word n)
{
    for (Word i = 0; i < n; i++)
        put8(s, to + i, byte_at(s, from + i));
    return to;
}

void lift_divide_fault(Machine *s)
{
    machine_fail(s, "lifted division trap", s->pc);
}

/* Two things leave a run without a proven result. It says so once for each
 * place and counts them. Play goes on, because the likely harm is one wrong
 * word in a later thread and the certain harm of stopping is a lost game.
 * Whatever checks exactness stops or fails: strict comparison, lockstep, the
 * recorded routes of the player, and any run with BYWARD_LIFT_UNPROVEN=stop. */
static void unproven(Machine *s, const char *where, const char *why)
{
    LiftState *l = &s->lift;
    ++l->leftovers;
    unsigned i = 0;
    while (i < 8 && *l->leftover[i] && strcmp(l->leftover[i], where))
        ++i;
    if (i < 8 && !*l->leftover[i]) {
        snprintf(l->leftover[i], sizeof(l->leftover[i]), "%s", where);
        fprintf(stderr, "Byward: %s %s\n", where, why);
    }
    if (l->stop) machine_fail(s, where, 0);
}

/* A local read before its first assignment, on a path nobody has traced to
 * the register or slot the original used. The original's word is unknown.
 * Zero keeps the run deterministic. */
Word lift_leftover(Machine *s, const char *what)
{
    unproven(s, what, "was read before anything set it. The original's value is unknown, using 0.");
    return 0;
}

/* Code that no generated input reached when the layout was derived, so what
 * it leaves in saved registers was never compared. Only a guest thread hands
 * them on. */
void lift_unseen(Machine *s, const char *where)
{
    if (s->process) unproven(s, where, "was never reached while its layout was derived. Saved registers may differ from the original's.");
}

/* Otherwise the registers and stack words themselves are still there. Only
 * tests can see the reads, and replace them with what the original machine held. */
Word lift_incoming(Machine *s, unsigned k)
{
    Word v = s->cpu.r[s->lift.module->leftover[k].place];
    if (s->lift.incoming) s->lift.incoming(s->lift.incoming_context, k, &v, 1);
    return v;
}

void lift_incoming_slot(Machine *s, unsigned k, Word sp)
{
    const LiftLeftover *e = &s->lift.module->leftover[k];
    if (!s->lift.incoming) return;
    Word v[8], at = sp + (Word)e->place, n = e->size / 4;
    if (n > 8) machine_fail(s, "leftover size", k);
    for (Word i = 0; i < n; i++)
        v[i] = word_at(s, at + 4 * i);
    s->lift.incoming(s->lift.incoming_context, k, v, n);
    for (Word i = 0; i < n; i++)
        put32(s, at + 4 * i, v[i]);
}

/* A path reached that uses the word although nothing has assigned it. */
Word lift_used(Machine *s, unsigned k, Word value)
{
    ++s->lift.used[k];
    return value;
}

/* An index past a label table jumps to whatever follows it. */
void lift_wild_jump(Machine *s)
{
    machine_fail(s, "lifted jump table", s->pc);
}

/* Wait for the host. An unlisted wait could never end, like an original
 * instruction loop that exhausts the step budget. */
void lift_pause(Machine *s, Word at)
{
    if (!at) machine_fail(s, "endless wait in lifted code", s->pc);
    if (s->lift.shadow) lift_abandon(s);
    context_pause(s, at);
}

LiftResult lift_call(Machine *s, Word entry, const Word *slots, unsigned count, LiftFloat fp)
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
    /* The callee may save its return address where a later thread finds it.
     * A caller with a layout has set the original's. Any other value also
     * marks the end of this call, together with the stack pointer. */
    const Word back = s->cpu.r[31];
    Word off = entry - 0x80000000u;
    bool served = false;
    if (off < RAM_SIZE && s->hooks[off / 4]) {
        s->lift.asked = true;
        served = machine_service(s, entry);
    }
    if (!served) {
        Word at = execute_until(s, entry, back);
        if (at != RETURN_PC && s->host->stops(s, 0x80000000u + at) == MACHINE_LEAVE) context_leave(s, at);
        if (at != RETURN_PC) machine_fail(s, "lifted call did not return", entry);
    }
    LiftResult r = {s->cpu.r[2], s->cpu.r[3], s->cpu.f[0], s->cpu.f[1]};
    s->cpu = saved;
    s->pc = pc;
    return r;
}

bool machine_effect(Machine *s, const uint32_t *words, unsigned count)
{
    LiftState *l = &s->lift;
    if (l->verify) {
        for (unsigned i = 0; i < count; i++)
            l->effect_hash = (l->effect_hash ^ words[i]) * 16777619u;
        ++l->effects;
    }
    return !l->mute;
}

static bool native_local(const Machine *s, Word address)
{
    const Word off = address & 0x1fffffffu;
    if (off < RAM_SIZE) return machine_aside(&s->host->map, off);
    const Word cached = 0x80000000u | off;
    const Region *r = region_find(&s->regions, cached);
    return r && r->aside && cached - r->base >= r->aside;
}

/* The journal has already checked this byte. Resolve aliases by guest
 * address, never by subtracting pointers into unrelated host allocations. */
static uint16_t *expected_byte(Machine *s, Word address)
{
    Word off = address & 0x1fffffffu;
    if (off < RAM_SIZE) return s->lift.expected + off;
    Word cached = 0x80000000u | off;
    Region *r = region_find(&s->regions, cached);
    if (!r) machine_fail(s, "journal region", address);
    if (!r->expected) {
        r->expected = calloc(r->size, sizeof *r->expected);
        if (!r->expected) machine_fail(s, "region comparison", address);
    }
    return r->expected + (cached - r->base);
}

void lift_journal(Machine *s, Word a, Word n)
{
    LiftState *l = &s->lift;
    Word sp = s->cpu.r[29];
    /* A call aside runs on its own stack, which is excluded on its own. It
     * must not widen the caller's dead stack. */
    if (s->side) {
        if (sp < l->side_sp) l->side_sp = sp;
    } else if (sp < l->min_sp)
        l->min_sp = sp;
    if (l->journal_len + n > l->journal_cap) {
        size_t cap = l->journal_cap ? l->journal_cap : 4096;
        while (cap < l->journal_len + n)
            cap *= 2;
        LiftWrite *grown = realloc(l->journal, cap * sizeof(*grown));
        if (!grown) machine_fail(s, "lift journal", a);
        l->journal = grown;
        l->journal_cap = cap;
    }
    const uint8_t *p = span(s, a, n);
    for (Word i = 0; i < n; i++)
        l->journal[l->journal_len++] = (LiftWrite){a + i, p[i]};
}

/* Everything outside guest memory that a call can change. */
typedef struct {
    Registers cpu;
    Word bank;
    bool side;
    void *state; /* one of the three snapshots */
} Outside;

static Outside outside(const Machine *s, unsigned slot)
{
    Outside v = {s->cpu, s->bank, s->side, (char *)s->lift.snapshots + slot * s->state_size};
    memcpy(v.state, s->state, s->state_size);
    return v;
}

static void restore(Machine *s, const Outside *v)
{
    s->cpu = v->cpu;
    s->bank = v->bank;
    s->side = v->side;
    memcpy(s->state, v->state, s->state_size);
}

static void mismatch(Machine *s, unsigned k, const char *what, Word where, Word native, Word original)
{
    LiftState *l = &s->lift;
    if (!l->mismatches++)
        snprintf(l->first_mismatch, sizeof(l->first_mismatch), "step %u %s: %s %08x native %08x original %08x",
                 s->step, s->lift.module->entry[k].name, what, where, native, original);
    if (l->strict) machine_fail(s, "lifted call differs", s->lift.module->entry[k].start);
}

/* A saved context holds the caller's registers and stack pointer. */
static bool in_saved(const LiftState *l, Word a)
{
    for (unsigned i = 0; i < l->saves; i++)
        if (a - l->saved[i] < 48) return true;
    return false;
}

/* Run k natively, undo it, run the original instructions, compare. */
static void compare(Machine *s, unsigned k, Word pc)
{
    LiftState *l = &s->lift;
    const Outside before = outside(s, 0);
    Word entry_sp = s->cpu.r[29], ra = s->cpu.r[31], side = s->host->map.side_stack;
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
        save_registers(s, k);
        s->lift.module->entry[k].entry(s);
        return;
    }
    l->journal_len = 0;
    l->saves = 0;
    l->min_sp = entry_sp;
    l->side_sp = side;
    l->journal_on = l->shadow = l->mute = true;
    l->effect_hash = 2166136261u;
    l->effects = 0;
    save_registers(s, k);
    s->lift.module->entry[k].entry(s);
    l->mute = false;
    const Outside native = outside(s, 1);
    uint32_t native_hash = l->effect_hash, native_effects = l->effects;
    size_t native_len = l->journal_len;
    /* A transfer can touch hundreds of thousands of bytes. Use one
     * sparse reset over RAM instead of sorting two byte logs per call.
     * Zero means unseen, otherwise the entry holds the final byte + 1.
     * Walk backwards to undo the native run. The first value observed
     * for each physical address is its last write, including aliases. */
    if (!l->expected) {
        l->expected = calloc(RAM_SIZE, sizeof(*l->expected));
        if (!l->expected) machine_fail(s, "lift compare", pc);
    }
    for (size_t i = native_len; i-- > 0;) {
        LiftWrite w = l->journal[i];
        uint8_t *p = span(s, w.addr, 1);
        uint16_t *expected = expected_byte(s, w.addr);
        if (!*expected) *expected = (uint16_t)(*p + 1);
        *p = w.old;
    }
    restore(s, &before);
    /* Append the original run to the journal. Keep both halves until
     * the comparison, including writes present on only one side. */
    l->effect_hash = 2166136261u;
    l->effects = 0;
    l->interpret = l->original = true;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (execute(s, pc) != RETURN_PC) machine_fail(s, "compared call did not return", pc);
    l->interpret = l->shadow = l->journal_on = false;
    Registers result = s->cpu;
    s->cpu.r[31] = ra;
    ++l->compared;
    ++l->verified[k];

    /* For bytes touched only by the original, the expected value
     * is the byte before its first store. */
    for (size_t i = native_len; i < l->journal_len; ++i) {
        LiftWrite w = l->journal[i];
        uint16_t *expected = expected_byte(s, w.addr);
        if (!*expected) *expected = (uint16_t)(w.old + 1);
    }
    bool different = false;
    for (size_t i = 0; i < l->journal_len; ++i) {
        Word a = l->journal[i].addr;
        uint8_t *p = span(s, a, 1);
        uint16_t *expected = expected_byte(s, a);
        if (!*expected) continue;
        Word value = *expected - 1u;
        *expected = 0;
        /* Ignore only dead stack bytes, not the gap between the
         * caller's stack and the one aside. */
        if ((a >= l->min_sp && a < entry_sp) || (a >= l->side_sp && a < side + 32) || in_saved(l, a))
            continue;
        if (i < native_len && native_local(s, a)) continue; /* locals that the original keeps in registers */
        if (!different && value != *p) {
            mismatch(s, k, "byte", a, value, *p);
            different = true;
        }
    }
    switch (s->lift.module->entry[k].ret) {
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
    const Outside now = outside(s, 2);
    if (memcmp(native.state, now.state, s->state_size) || native.bank != now.bank || native.side != now.side)
        mismatch(s, k, "host state", 0, 0, 0);
    if (native_effects != l->effects || native_hash != l->effect_hash)
        mismatch(s, k, "effects", native_effects, native_hash, l->effect_hash);
}

void lift_saved(Machine *s, Word record)
{
    LiftState *l = &s->lift;
    if (in_saved(l, record)) return;
    if (l->saves == sizeof(l->saved) / sizeof(l->saved[0])) machine_fail(s, "saved contexts", record);
    l->saved[l->saves++] = record;
}

void lift_abandon(Machine *s)
{
    if (s->lift.original) machine_fail(s, "only the original call switches threads", s->pc);
    longjmp(s->lift.retreat, 1);
}

bool lift_bound(Machine *s, Word pc)
{
    return find(s, pc) != NONE;
}

bool lift_service(Machine *s, Word pc)
{
    LiftState *l = &s->lift;
    unsigned k = find(s, pc);
    if (k == NONE) return false;
    if (l->verify && !l->shadow) {
        compare(s, k, pc);
        return true;
    }
    save_registers(s, k);
    s->lift.module->entry[k].entry(s);
    return true;
}

LiftStats lift_stats(const Machine *s)
{
    const LiftState *l = &s->lift;
    const LiftModule *m = l->module ? l->module : &no_module;
    LiftStats v = {m->entries, 0, 0, l->compared, l->mismatches, l->first_mismatch, l->leftovers, {0}, l->switched};
    for (unsigned k = 0; k < m->entries; k++) {
        v.live += l->live[k] != 0;
        v.calls += l->calls[k];
    }
    for (unsigned i = 0; i < 8; i++)
        v.leftover[i] = l->leftover[i];
    return v;
}

bool lift_function(const Machine *s, unsigned k, LiftFunction *out)
{
    const LiftState *l = &s->lift;
    if (!l->module || k >= l->module->entries) return false;
    const LiftEntry *e = &l->module->entry[k];
    *out = (LiftFunction){e->name, e->start, l->live[k] != 0, l->calls[k], l->verified[k]};
    return true;
}
