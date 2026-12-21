/* Delta VI target-address and native-memory fixture.
 *
 * One synthetic world, three representations, the same contract:
 *
 *   R1  target-compatible: a big-endian guest image, references are
 *       TargetAddr values resolved by a checked resolver with an object
 *       directory. A permissive variant (raw address arithmetic) is run
 *       beside it to count what goes wrong without the directory.
 *   R2  native: host structs, references are generation-checked handles,
 *       callbacks are table indices. Conversion to and from the target
 *       image happens only at an explicit codec boundary.
 *   R3  host pointers stored in 32-bit words (the shortcut). Its results
 *       depend on where the host put the objects, so the runner records
 *       them as hazard lines and does not compare them with the oracle.
 *
 * The contract (docs/campaigns/delta/delta6.md section 1): a reference must name the start
 * of a live object, inside the segment, 4-byte aligned. Anything else is a
 * counted fault and is never dereferenced. Stored words survive a round trip
 * unchanged, including words that do not resolve. No game data is used.
 */
#include "emit.h"

#define BASE 0x80100000u
#define SIZE 0x200u
#define REC 24u
#define NREC 6
#define H_ADD 0x8002B574u
#define H_XOR 0x8002B5A0u
#define H_SUB 0x8002B5C8u

/* Distinct types: none converts implicitly to another or to an integer. */
typedef struct { uint32_t v; } TargetAddr;   /* a guest address, never a host pointer */
typedef struct { uint32_t v; } Handle;       /* (generation << 8) | (slot + 1), 0 = none */
typedef struct { uint32_t v; } FuncAddr;     /* a guest code address used as identity */

static int32_t to_s32(uint32_t v) { return (v & 0x80000000u) ? -(int32_t)(~v) - 1 : (int32_t)v; }
static uint32_t fnv(const uint8_t *p, uint32_t n) { uint32_t h = 2166136261u; while (n--) { h ^= *p++; h *= 16777619u; } return h; }

enum { F_OUTSIDE, F_MISALIGNED, F_NOTOBJECT, F_STALE, F_UNMAPPED, F_KINDS };
static const char *const fault_name[F_KINDS] = { "outside", "misaligned", "notobject", "stale", "unmapped" };

static const uint32_t slot_off[NREC] = { 0x40, 0x100, 0x70, 0x1A0, 0xA0, 0x130 };
static uint8_t original[SIZE];

static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static uint32_t get16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }

/* Record: +0 next, +4 kind u16, +6 flags u16, +8 partner, +12 handler,
 * +16 arg (an address when kind is odd, an integer otherwise), +20 value. */
static void build_image(void)
{
    static const struct { uint32_t kind, partner, handler, arg; int32_t value; } spec[NREC] = {
        { 1, 0x80100070u, H_ADD, 0x801001A0u, 1000 },
        { 2, 0, H_XOR, 77, -77 },
        { 3, 0x80100040u, H_ADD, 0x80100040u, 0x7FFF0000 },
        { 4, 0x80000010u, H_XOR, 0xFFFFFFFBu, 5 },
        { 5, 0x80100108u, 0x80001234u, 0x80100102u, 42 },
        { 6, 0x801000A0u, H_SUB, 0, -1 },
    };
    put32(original, BASE + slot_off[0]);
    for (int i = 0; i < NREC; i++) {
        uint8_t *r = original + slot_off[i];
        put32(r, i + 1 < NREC ? BASE + slot_off[i + 1] : 0);
        put16(r + 4, spec[i].kind); put16(r + 6, 0x8000u >> i);
        put32(r + 8, spec[i].partner); put32(r + 12, spec[i].handler);
        put32(r + 16, spec[i].arg); put32(r + 20, (uint32_t)spec[i].value);
    }
}

static int32_t call(uint32_t handler, int32_t a, int32_t b, int *mapped)
{
    *mapped = 1;
    switch (handler) {
    case H_ADD: return to_s32((uint32_t)a + (uint32_t)b);
    case H_XOR: return a ^ b;
    case H_SUB: return to_s32((uint32_t)a - (uint32_t)b);
    }
    *mapped = 0;
    return a;
}

static void show_faults(const char *tag, const uint32_t *f)
{
    out_s(tag); out_s(" faults");
    for (int k = 0; k < F_KINDS; k++) { out_sp(); out_s(fault_name[k]); out_c('='); out_u64(f[k]); }
    out_nl();
}

/* ---- R1: guest image and a checked resolver ----------------------------- */
typedef struct { uint8_t mem[SIZE]; int live[SIZE / 4]; uint32_t faults[F_KINDS]; int permissive; uint32_t alias, raw_reads; } Guest;

static int resolve(Guest *g, TargetAddr a, uint32_t *off)
{
    if (a.v < BASE || a.v - BASE > SIZE - REC) { g->faults[F_OUTSIDE]++; return 0; }
    if (a.v & 3) { g->faults[F_MISALIGNED]++; return 0; }
    uint32_t o = a.v - BASE;
    if (!g->live[o / 4]) {
        if (!g->permissive) { g->faults[F_NOTOBJECT]++; return 0; }
        g->raw_reads++;                     /* permissive: reads whatever bytes are there */
    }
    *off = o;
    return 1;
}
static int32_t gval(Guest *g, uint32_t o) { return to_s32(get32(g->mem + o + 20)); }

static void r1_step(Guest *g, uint32_t o, const char *tag, int show)
{
    uint32_t po;
    TargetAddr partner = { get32(g->mem + o + 8) };
    int32_t value = gval(g, o), pv = 0;
    if (partner.v && resolve(g, partner, &po)) pv = gval(g, po);
    int mapped;
    FuncAddr handler = { get32(g->mem + o + 12) };
    int32_t result = call(handler.v, value, pv, &mapped);
    if (!mapped) g->faults[F_UNMAPPED]++;
    if (get16(g->mem + o + 4) & 1) {
        TargetAddr arg = { get32(g->mem + o + 16) };
        uint32_t to;
        if (resolve(g, arg, &to)) put32(g->mem + to + 20, get32(g->mem + to + 20) + 1);
    }
    put32(g->mem + o + 20, (uint32_t)result);
    if (show) { out_s(tag); out_sp(); out_hex(BASE + o, 8); out_sp(); out_i64(value); out_sp(); out_i64(pv); out_sp(); out_i64(result); out_nl(); }
}

static void r1_run(int permissive)
{
    Guest g; memset(&g, 0, sizeof g); g.permissive = permissive;
    memcpy(g.mem, original, SIZE);
    for (int i = 0; i < NREC; i++) g.live[slot_off[i] / 4] = 1;
    const char *tag = permissive ? "r1p" : "r1";
    for (uint32_t a = get32(g.mem); a; a = get32(g.mem + (a - BASE))) r1_step(&g, a - BASE, tag, !permissive);
    /* Release record 4 and reuse its storage for a detached object. */
    uint32_t o4 = slot_off[4], o3 = slot_off[3];
    put32(g.mem + o3, get32(g.mem + o4));
    g.live[o4 / 4] = 0;
    uint8_t *n = g.mem + o4;
    memset(n, 0, REC); put16(n + 4, 9); put32(n + 20, 500);
    g.live[o4 / 4] = 1;                     /* same address, new object */
    /* Record 5 still names the old object by address. A guest address cannot
     * tell the two apart, so only an external lifetime record could. */
    uint32_t before = g.faults[F_STALE];
    r1_step(&g, slot_off[5], tag, !permissive);
    if (g.faults[F_STALE] == before) g.alias++;
    if (permissive) { out_s("r1p alias_undetected "); out_u64(g.alias); out_s(" raw_reads "); out_u64(g.raw_reads); out_nl(); return; }
    show_faults("r1", g.faults);
    out_s("r1 alias_undetected "); out_u64(g.alias); out_nl();
    line_x("r1 image", fnv(g.mem, SIZE), 8);
}

/* ---- R2: native objects, handles and a codec boundary ------------------- */
typedef enum { FN_NONE, FN_ADD, FN_XOR, FN_SUB } FnId;
typedef struct Ref { Handle h; uint32_t raw; } Ref;   /* raw keeps the stored word */
typedef struct {
    uint32_t kind, flags;
    Ref next, partner, arg_ref;
    FnId fn; uint32_t fn_raw;
    int32_t arg_int; int32_t value;
    uint32_t address;                       /* where the codec placed it */
} Obj;
typedef struct { Obj obj[NREC + 1]; uint32_t gen[NREC + 1]; int live[NREC + 1]; uint32_t faults[F_KINDS]; } World;

static Handle handle_of(World *w, uint32_t addr)
{
    Handle h = { 0 };
    for (int i = 0; i <= NREC; i++) if (w->live[i] && w->obj[i].address == addr) { h.v = w->gen[i] << 8 | (uint32_t)(i + 1); break; }
    return h;
}
static Obj *deref(World *w, Ref r, int count)
{
    int s = (int)(r.h.v & 0xFF) - 1;
#ifdef DELTA6_MUTANT_NOGEN
    if (r.h.v && s >= 0 && s <= NREC && w->live[s]) return &w->obj[s];   /* mutant: generations ignored */
#else
    if (r.h.v && s >= 0 && s <= NREC && w->live[s] && w->gen[s] == r.h.v >> 8) return &w->obj[s];
#endif
    if (!count) return 0;
    if (r.h.v) w->faults[F_STALE]++;
    else if (r.raw < BASE || r.raw - BASE > SIZE - REC) w->faults[F_OUTSIDE]++;
    else if (r.raw & 3) w->faults[F_MISALIGNED]++;
    else w->faults[F_NOTOBJECT]++;
    return 0;
}

/* Decode boundary: every address word becomes a handle or stays a raw word. */
static Ref import_ref(World *w, uint32_t word) { Ref r = { handle_of(w, word), word }; return r; }
static FnId import_fn(uint32_t word) { return word == H_ADD ? FN_ADD : word == H_XOR ? FN_XOR : word == H_SUB ? FN_SUB : FN_NONE; }
static uint32_t export_fn(FnId f, uint32_t raw) { return f == FN_ADD ? H_ADD : f == FN_XOR ? H_XOR : f == FN_SUB ? H_SUB : raw; }
static uint32_t export_ref(World *w, Ref r)
{
    int s = (int)(r.h.v & 0xFF) - 1;
    if (r.h.v && s >= 0 && s <= NREC && w->live[s] && w->gen[s] == r.h.v >> 8) return w->obj[s].address;
    return r.raw;                           /* unresolved or stale: the stored word, unchanged */
}

static void r2_decode(World *w, const uint8_t *img)
{
    memset(w, 0, sizeof *w);
    for (int i = 0; i < NREC; i++) { w->live[i] = 1; w->gen[i] = 1; w->obj[i].address = BASE + slot_off[i]; }
    for (int i = 0; i < NREC; i++) {
        const uint8_t *r = img + slot_off[i];
        Obj *o = &w->obj[i];
        o->kind = get16(r + 4); o->flags = get16(r + 6);
        o->next = import_ref(w, get32(r)); o->partner = import_ref(w, get32(r + 8));
        o->fn_raw = get32(r + 12); o->fn = import_fn(o->fn_raw);
        if (o->kind & 1) o->arg_ref = import_ref(w, get32(r + 16)); else o->arg_int = to_s32(get32(r + 16));
        o->value = to_s32(get32(r + 20));
    }
}
static void r2_encode(World *w, uint8_t *img, const uint8_t *base_image)
{
    memcpy(img, base_image, SIZE);          /* bytes outside live objects are kept */
    put32(img, export_ref(w, import_ref(w, get32(base_image))));
    for (int i = 0; i <= NREC; i++) {
        if (!w->live[i]) continue;
        Obj *o = &w->obj[i];
        uint8_t *r = img + (o->address - BASE);
        put32(r, export_ref(w, o->next)); put16(r + 4, o->kind); put16(r + 6, o->flags);
        put32(r + 8, export_ref(w, o->partner)); put32(r + 12, export_fn(o->fn, o->fn_raw));
        put32(r + 16, (o->kind & 1) ? export_ref(w, o->arg_ref) : (uint32_t)o->arg_int);
        put32(r + 20, (uint32_t)o->value);
    }
}
static void r2_step(World *w, Obj *o)
{
    int32_t value = o->value, pv = 0;
    if (o->partner.h.v || o->partner.raw) { Obj *p = deref(w, o->partner, 1); if (p) pv = p->value; }
    int mapped = 1;
    int32_t result = o->fn == FN_ADD ? to_s32((uint32_t)value + (uint32_t)pv) : o->fn == FN_XOR ? (value ^ pv)
                   : o->fn == FN_SUB ? to_s32((uint32_t)value - (uint32_t)pv) : (mapped = 0, value);
    if (!mapped) w->faults[F_UNMAPPED]++;
    if (o->kind & 1) { Obj *t = deref(w, o->arg_ref, 1); if (t) t->value = to_s32((uint32_t)t->value + 1); }
    o->value = result;
    out_s("r2 "); out_hex(o->address, 8); out_sp(); out_i64(value); out_sp(); out_i64(pv); out_sp(); out_i64(result); out_nl();
}

static void r2_run(void)
{
    World w; r2_decode(&w, original);
    /* Traverse by handle from the image's head word. */
    Ref head = import_ref(&w, get32(original));
    for (Obj *o = deref(&w, head, 0); o; o = deref(&w, o->next, 0)) r2_step(&w, o);
    w.obj[3].next = w.obj[4].next;          /* unlink record 4 */
    w.live[4] = 0;                          /* release it */
    w.live[4] = 1; w.gen[4]++;              /* reuse the slot: new generation */
    uint32_t keep_addr = w.obj[4].address;
    memset(&w.obj[4], 0, sizeof w.obj[4]);
    w.obj[4].kind = 9; w.obj[4].value = 500; w.obj[4].address = keep_addr;
    uint32_t before = w.faults[F_STALE];
    r2_step(&w, &w.obj[5]);
    uint8_t img[SIZE]; r2_encode(&w, img, original);
    show_faults("r2", w.faults);
    out_s("r2 alias_undetected "); out_u64(w.faults[F_STALE] == before); out_nl();
    line_x("r2 image", fnv(img, SIZE), 8);
    /* A clean round trip of the untouched image through the codec. */
    World fresh; r2_decode(&fresh, original);
    uint8_t again[SIZE]; r2_encode(&fresh, again, original);
    line_i("r2 roundtrip_identical", memcmp(again, original, SIZE) == 0);
}

/* ---- R3: host pointers in 32-bit words (hazard) -------------------------- */
typedef struct HostRec { struct HostRec *next; uint32_t kind; struct HostRec *partner; int32_t value; } HostRec;
static HostRec host[NREC];

static void r3_run(void)
{
    unsigned survived = 0;
    for (int i = 0; i < NREC; i++) {
        uint32_t word = (uint32_t)(uintptr_t)&host[i];       /* the shortcut: truncates on LP64 */
        if ((HostRec *)(uintptr_t)word == &host[i]) survived++;
    }
    out_s("hazard r3_pointer_word_survives "); out_u64(survived); out_c('/'); out_u64(NREC); out_nl();
    out_s("hazard r3_host_record_bytes "); out_u64(sizeof(HostRec)); out_nl();
    struct Widened { uintptr_t next, kind, partner, handler, arg; int32_t value; };
    out_s("hazard r3_widened_record_bytes "); out_u64(sizeof(struct Widened)); out_nl();
}

static int d6_main(void)
{
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    _Static_assert(sizeof(TargetAddr) == 4 && sizeof(Handle) == 4 && sizeof(FuncAddr) == 4, "fixed width");
    build_image();
    line_x("image", fnv(original, SIZE), 8);
    r1_run(0);
    r2_run();
    r1_run(1);
    r3_run();
    return 0;
}
