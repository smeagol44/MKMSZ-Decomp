/* Delta VI component fixture: host-side implementations of contracts that an
 * earlier campaign established, written from the contract text and checked
 * against independent Python oracles (tools/delta6.py).
 *
 *   mips   fixed-width MIPS arithmetic (wrap, shift masks, mult/div HI and LO)
 *   rng    the shared random generator (Sigma, docs/campaigns/sigma/sigma.md)
 *   wait   dispatcher waits, phase rounding, rate timer, latency (Prism I)
 *   root   vector_length_estimate (Omega, docs/campaigns/omega/01/omega-vector-root.md)
 *   endian byte-assembled big-endian access and an explicit record codec
 *   pool   synthetic object lifetime: handles, generations, allocation order
 *
 * Inputs are generated here by a stated xorshift32, so the oracle can generate
 * the same ones. Nothing from src/ is included; no game data is used.
 */
#include "emit.h"

static uint32_t xs = 0x2545F491u;
static uint32_t rnd(void) { xs ^= xs << 13; xs ^= xs >> 17; xs ^= xs << 5; return xs; }

/* Conversions with the target meaning spelled out, never left to the host. */
static int32_t to_s32(uint32_t v) { return (v & 0x80000000u) ? -(int32_t)(~v) - 1 : (int32_t)v; }
static int32_t s16(uint32_t v) { v &= 0xFFFFu; return (v & 0x8000u) ? (int32_t)v - 0x10000 : (int32_t)v; }
static int32_t s8(uint32_t v) { v &= 0xFFu; return (v & 0x80u) ? (int32_t)v - 0x100 : (int32_t)v; }

/* ---- mips -------------------------------------------------------------- */
typedef struct { uint32_t hi, lo; int fault; } HiLo;

static HiLo mips_mult(uint32_t a, uint32_t b)
{
    int64_t p = (int64_t)to_s32(a) * (int64_t)to_s32(b);
    uint64_t u = (uint64_t)p;
    HiLo r = { (uint32_t)(u >> 32), (uint32_t)u, 0 };
    return r;
}
static HiLo mips_multu(uint32_t a, uint32_t b)
{
    uint64_t u = (uint64_t)a * b;
    HiLo r = { (uint32_t)(u >> 32), (uint32_t)u, 0 };
    return r;
}
/* div: LO = quotient truncated toward zero, HI = remainder with the
 * dividend's sign. MIPS does not trap on INT_MIN / -1 (LO wraps). A zero
 * divisor leaves HI and LO unpredictable: reported, never computed. */
static HiLo mips_div(uint32_t a, uint32_t b)
{
    HiLo r = { 0, 0, 0 };
    int32_t x = to_s32(a), y = to_s32(b);
    if (y == 0) { r.fault = 1; return r; }
    if (x == INT32_MIN && y == -1) { r.lo = 0x80000000u; r.hi = 0; return r; }
    r.lo = (uint32_t)(x / y);
    r.hi = (uint32_t)(x % y);
    return r;
}
static HiLo mips_divu(uint32_t a, uint32_t b)
{
    HiLo r = { 0, 0, 0 };
    if (b == 0) { r.fault = 1; return r; }
    r.lo = a / b; r.hi = a % b;
    return r;
}

static void mips_case(uint32_t a, uint32_t b)
{
    HiLo m = mips_mult(a, b), mu = mips_multu(a, b), d = mips_div(a, b), du = mips_divu(a, b);
    out_s("mips "); out_hex(a, 8); out_sp(); out_hex(b, 8);
    out_sp(); out_hex(a + b, 8);                            /* addu */
    out_sp(); out_hex(a - b, 8);                            /* subu */
    out_sp(); out_hex(a << (b & 31), 8);                    /* sllv */
    out_sp(); out_hex(a >> (b & 31), 8);                    /* srlv */
#ifdef DELTA6_MUTANT_SRAV
    out_sp(); out_hex(a >> (b & 31), 8);                    /* mutant: srav as a logical shift */
#else
    out_sp(); out_hex((uint32_t)(to_s32(a) < 0 ? ~(~a >> (b & 31)) : a >> (b & 31)), 8); /* srav */
#endif
    out_sp(); out_hex(m.hi, 8); out_sp(); out_hex(m.lo, 8);
    out_sp(); out_hex(mu.hi, 8); out_sp(); out_hex(mu.lo, 8);
    if (d.fault) out_s(" fault fault"); else { out_sp(); out_hex(d.lo, 8); out_sp(); out_hex(d.hi, 8); }
    if (du.fault) out_s(" fault fault"); else { out_sp(); out_hex(du.lo, 8); out_sp(); out_hex(du.hi, 8); }
    out_sp(); out_i64(to_s32(a) < to_s32(b));               /* slt */
    out_sp(); out_i64(a < b);                               /* sltu */
    out_sp(); out_i64(s16(a)); out_sp(); out_i64(s8(a));    /* lh / lb of the low lanes */
    out_nl();
}

static void run_mips(void)
{
    static const uint32_t edge[] = { 0, 1, 2, 3, 31, 32, 33, 0x7FFFFFFFu, 0x80000000u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0x8000u, 0xFFFF8000u };
    unsigned n = sizeof edge / sizeof edge[0];
    for (unsigned i = 0; i < n; i++)
        for (unsigned j = 0; j < n; j++)
            mips_case(edge[i], edge[j]);
    for (int i = 0; i < 200; i++) { uint32_t a = rnd(); mips_case(a, rnd()); }
}

/* ---- rng (Sigma) ------------------------------------------------------- */
typedef struct { uint32_t x, b, c; int32_t product; } Rng;

static void rng_seed(Rng *r, uint32_t a, uint32_t b)
{
    r->x = a & 0xFFFFu; r->b = b & 0xFFFFu;
#ifdef DELTA6_MUTANT_RNG_FLOOR
    int32_t p = s16(a) * s16(b);                            /* mutant: floor division */
    r->c = (uint32_t)(p >= 0 ? p / 3 : -((-p + 2) / 3)) & 0xFFFFu;
#else
    r->c = (uint32_t)((s16(a) * s16(b)) / 3) & 0xFFFFu;    /* truncating signed division */
#endif
    r->product = 0;
}
static int32_t rng_step(Rng *r)
{
    uint32_t c = r->c, b = r->b, x = r->x;
    uint32_t v = (c ^ ((x ^ ((b * 32u + c * 8u - 1u) & 0xFFFFu)) - b)) & 0xFFFFu;
    r->c = (s16(c + 1) > s16(b) ? c + 2 : c + 1) & 0xFFFFu;
    r->x = b; r->b = v;
    return s16(v);
}
static int32_t rng_word(Rng *r)
{
    int32_t first = rng_step(r);
    int32_t second = rng_step(r);
    r->product = first * second;                            /* |s16 * s16| < 2^31 */
    return r->product;
}
static uint32_t rng_uniform(Rng *r, uint32_t n) { return n == 0 ? 0 : ((uint32_t)rng_word(r) % n) + 1; }
static int32_t rng_spread(Rng *r, uint32_t limit) { return to_s32(rng_uniform(r, limit * 2u) - limit); }
static uint32_t rng_permille(Rng *r, uint32_t n) { return (((uint32_t)rng_word(r) >> 7) % 1000u) < (n & 0xFFFFu) ? 0x8000u : 0x4000u; }

static void run_rng(void)
{
    static const uint32_t seeds[][2] = { {0, 0}, {1, 1}, {0x7FFF, 0x7FFF}, {0x8000, 0x8000}, {0xFFFF, 1}, {0x1234, 0xFEDC}, {3, 0xFFFD} };
    static const uint32_t ns[] = { 0, 1, 2, 3, 7, 100, 1000, 0x7FFFFFFFu, 0xFFFFFFFFu };
    for (unsigned s = 0; s < 7 + 9; s++) {
        uint32_t a, b;
        if (s < 7) { a = seeds[s][0]; b = seeds[s][1]; } else { a = rnd(); b = rnd(); }
        Rng r; rng_seed(&r, a, b);
        out_s("rng seed "); out_hex(a & 0xFFFF, 4); out_sp(); out_hex(b & 0xFFFF, 4); out_sp(); out_hex(r.c, 4); out_nl();
        out_s("rng words");
        for (int i = 0; i < 24; i++) { out_sp(); out_i64(rng_word(&r)); }
        out_nl();
        out_s("rng uniform");
        for (unsigned i = 0; i < sizeof ns / sizeof ns[0]; i++) { out_sp(); out_u64(rng_uniform(&r, ns[i])); }
        out_nl();
        out_s("rng spread");
        out_sp(); out_i64(rng_spread(&r, 0)); out_sp(); out_i64(rng_spread(&r, 5)); out_sp(); out_i64(rng_spread(&r, 0x40000000u));
        out_s(" permille");
        out_sp(); out_u64(rng_permille(&r, 0)); out_sp(); out_u64(rng_permille(&r, 500)); out_sp(); out_u64(rng_permille(&r, 1000)); out_sp(); out_u64(rng_permille(&r, 0x103E8));
        out_s(" product "); out_i64(r.product);
        out_nl();
    }
}

/* ---- wait, phase, rate, latency (Prism I) ------------------------------- */
#define CTRL 8
static unsigned dispatch(int32_t *waits, const uint32_t *classes, const int32_t *reload, uint32_t extra, uint32_t mode)
{
    unsigned woken = 0;
    for (unsigned i = 0; i < CTRL; i++) {
        if (mode < 3) {
#ifdef DELTA6_MUTANT_WAIT_NOWRAP
            int32_t w = waits[i] - (int32_t)(extra + 1);    /* mutant: no s16 wrap */
#else
            int32_t w = s16((uint32_t)waits[i] - (extra + 1));
#endif
            if (w <= 0) { woken |= 1u << i; waits[i] = s16((uint32_t)reload[i]); }
            else waits[i] = w;
        } else if ((classes[i] & 0xFF00u) == 0x400u) {
            int32_t w = s16((uint32_t)waits[i] - 1);
            waits[i] = w;
            if (w == 0) { woken |= 1u << i; waits[i] = s16((uint32_t)reload[i]); }
        }
    }
    return woken;
}
static uint32_t phase_ticks(uint32_t t) { t &= 0xFFFFu; return (t & 1) && t > 1 ? t - 1 : t; }
static uint32_t rate_advances(uint32_t period, uint32_t calls)
{
    uint32_t timer = period == 0xFFF ? 0xFFF : 1, adv = 0;
    for (uint32_t i = 0; i < calls; i++) { timer = (timer - 1) & 0xFFFFu; if (timer == 0) { timer = period; adv++; } }
    return adv;
}

static void run_wait(void)
{
    static const uint32_t pick[] = { 0x100, 0x400, 0x4FF, 0x200, 0x401, 0x040 };
    static const uint32_t extras[][6] = {
        {1, 1, 1, 1, 1, 1}, {2, 2, 2, 2, 2, 2}, {3, 3, 3, 3, 3, 3}, {1, 2, 1, 3, 1, 2}, {0, 0, 0, 0, 0, 0}, {1, 1, 4, 1, 1, 6},
    };
    static const uint32_t modes[] = { 0, 1, 2, 3, 5 };
    for (unsigned sc = 0; sc < 6; sc++)
        for (unsigned mi = 0; mi < 5; mi++) {
            int32_t waits[CTRL], reload[CTRL]; uint32_t classes[CTRL];
            for (unsigned i = 0; i < CTRL; i++) {
                uint32_t v = rnd();
                waits[i] = i == 0 ? -32768 : i == 1 ? 32767 : i == 2 ? 1 : s16(v);
                reload[i] = i < 3 ? (int32_t)(i * 3 + 1) : s16(v >> 16);
                classes[i] = pick[(v >> 8) % 6];
            }
            for (unsigned step = 0; step < 30; step++) {
                uint32_t extra = extras[sc][step % 6];
                unsigned woken = dispatch(waits, classes, reload, extra, modes[mi]);
                out_s("wait "); out_u64(sc); out_sp(); out_u64(modes[mi]); out_sp(); out_u64(step); out_sp(); out_hex(woken, 2);
                for (unsigned i = 0; i < CTRL; i++) { out_sp(); out_i64(waits[i]); }
                out_nl();
            }
        }
    static const uint32_t ticks[] = { 0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 0x7FFF, 0x8000, 0x8001, 0xFFFF, 0x10003 };
    out_s("phase");
    for (unsigned i = 0; i < sizeof ticks / sizeof ticks[0]; i++) { out_sp(); out_u64(phase_ticks(ticks[i])); }
    out_nl();
    static const uint32_t periods[] = { 0, 1, 2, 3, 7, 30, 0xFFE, 0xFFF, 0x1000 };
    static const uint32_t calls[] = { 0, 1, 2, 5, 60, 200 };
    for (unsigned p = 0; p < sizeof periods / sizeof periods[0]; p++) {
        out_s("rate "); out_hex(periods[p], 4);
        for (unsigned c = 0; c < sizeof calls / sizeof calls[0]; c++) { out_sp(); out_u64(rate_advances(periods[p], calls[c])); }
        out_nl();
    }
    for (int32_t n = 1; n <= 12; n++) {
        out_s("latency "); out_i64(n);
        for (int32_t vi = 1; vi <= 4; vi++) {
            int32_t remaining = n, retraces = 0;
            do { retraces += vi; remaining -= vi + 1; } while (remaining > 0);
            out_sp(); out_i64(retraces);
        }
        out_nl();
    }
}

/* ---- vector_length_estimate (Omega) ------------------------------------ */
/* Truncating signed 64-bit division, the documented behavior of the
 * resident helper. A zero divisor is reported instead of computed. */
static int div64(int64_t n, int64_t d, int64_t *q)
{
    if (d == 0) return 0;
    uint64_t un = n < 0 ? 0 - (uint64_t)n : (uint64_t)n, ud = d < 0 ? 0 - (uint64_t)d : (uint64_t)d;
    uint64_t uq = un / ud;
    *q = ((n < 0) != (d < 0)) ? (int64_t)(0 - uq) : (int64_t)uq;
#ifdef DELTA6_MUTANT_ROOT_FLOOR
    if (((n < 0) != (d < 0)) && uq * ud != un) *q -= 1;     /* mutant: floor division */
#endif
    return 1;
}
static int root(uint32_t square, int32_t *out)
{
    int64_t estimate = 1, q;
    int64_t error = to_s32(1u - square);                    /* word subtraction, then sign extension */
    for (int i = 0; i < 16; i++) {
        if (!div64(error, 2 * estimate, &q)) return 0;
        estimate -= q;
        error = estimate * estimate - (int64_t)to_s32(square);
    }
    *out = to_s32((uint32_t)(uint64_t)estimate);            /* returned as a word */
    return 1;
}
static void run_root(void)
{
    uint32_t inputs[400]; unsigned n = 0;
    for (uint32_t v = 1; v <= 200; v++) inputs[n++] = v;
    static const uint32_t big[] = { 0x7FFFFFFFu, 0x40000000u, 0x3FFF0001u, 65536, 65535, 65537, 1u << 30 | 1, 2147395600u, 2147395601u, 99980001u };
    for (unsigned i = 0; i < 10; i++) inputs[n++] = big[i];
    while (n < 400) inputs[n++] = (rnd() & 0x7FFFFFFFu) | 1;
    for (unsigned i = 0; i < n; i++) {
        int32_t r;
        out_s("root "); out_u64(inputs[i]); out_sp();
        if (root(inputs[i], &r)) out_i64(r); else out_s("zero-divisor");
        out_nl();
    }
}

/* ---- endian access and an explicit record codec ------------------------- */
typedef struct { const uint8_t *p; uint32_t size; uint32_t faults; } View;
static int ok(View *v, uint32_t off, uint32_t n) { if (off > v->size || n > v->size - off) { v->faults++; return 0; } return 1; }
static uint32_t be16(View *v, uint32_t o) { return ok(v, o, 2) ? (uint32_t)v->p[o] << 8 | v->p[o + 1] : 0; }
static uint32_t be32(View *v, uint32_t o)
{
    return ok(v, o, 4) ? (uint32_t)v->p[o] << 24 | (uint32_t)v->p[o + 1] << 16 | (uint32_t)v->p[o + 2] << 8 | v->p[o + 3] : 0;
}
static void put32(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v; }
static void put16(uint8_t *p, uint32_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }

/* Synthetic 16-byte record, offsets stated: +0 u32 address, +4 u16 kind,
 * +6 s16 wait, +8 u8 flags, +9 pad, +10 u16 lane, +12 s32 value. */
typedef struct { uint32_t address; uint32_t kind; int32_t wait; uint32_t flags; uint32_t lane; int32_t value; } Rec;
static Rec decode(View *v, uint32_t o)
{
    Rec r = { be32(v, o), be16(v, o + 4), s16(be16(v, o + 6)), ok(v, o + 8, 1) ? v->p[o + 8] : 0, be16(v, o + 10), to_s32(be32(v, o + 12)) };
    return r;
}
static void encode(uint8_t *p, const Rec *r)
{
    put32(p, r->address); put16(p + 4, r->kind); put16(p + 6, (uint32_t)r->wait); p[8] = (uint8_t)r->flags; p[9] = 0;
    put16(p + 10, r->lane); put32(p + 12, (uint32_t)r->value);
}
static uint32_t fnv(const uint8_t *p, uint32_t n) { uint32_t h = 2166136261u; while (n--) { h ^= *p++; h *= 16777619u; } return h; }

static void run_endian(void)
{
    uint8_t buf[96];
    for (unsigned i = 0; i < sizeof buf; i++) buf[i] = (uint8_t)(rnd() >> 24);
    buf[9] = buf[25] = buf[41] = buf[57] = buf[73] = 0;     /* records keep their pad byte zero */
    View v = { buf, sizeof buf, 0 };
    for (uint32_t o = 0; o + 4 <= sizeof buf; o += 3) {
        out_s("endian "); out_u64(o); out_sp(); out_hex(be16(&v, o), 4); out_sp(); out_hex(be32(&v, o), 8);
        out_sp(); out_i64(s16(be16(&v, o))); out_sp(); out_i64(s8(buf[o])); out_nl();
    }
    be32(&v, 93); be16(&v, 95); be32(&v, 0xFFFFFFFEu);      /* three reads past the end */
    line_i("endian faults", v.faults);
    for (uint32_t o = 0; o + 16 <= sizeof buf; o += 16) {
        Rec r = decode(&v, o);
        uint8_t again[16]; encode(again, &r);
        out_s("record "); out_u64(o); out_sp(); out_hex(r.address, 8); out_sp(); out_u64(r.kind); out_sp(); out_i64(r.wait);
        out_sp(); out_u64(r.flags); out_sp(); out_hex(r.lane, 4); out_sp(); out_i64(r.value);
        out_sp(); out_i64(memcmp(again, buf + o, 16) == 0); out_nl();
    }
    put32(buf + 1, 0xA1B2C3D4u); put16(buf + 7, 0xBEEF);    /* writes at odd offsets */
    line_x("endian hash", fnv(buf, sizeof buf), 8);
}

/* ---- synthetic object lifetime ----------------------------------------- */
/* A pool of 6 slots. A handle is (generation << 8) | (slot + 1); 0 is none.
 * Two allocation policies (LIFO free list, lowest free slot) and a raw slot
 * reference without generations are run on the same operation script. */
#define SLOTS 6
typedef struct { uint32_t gen[SLOTS]; int live[SLOTS]; int freelist[SLOTS]; int nfree; int lifo; uint32_t fails, stale, alias; } Pool;
static void pool_init(Pool *p, int lifo)
{
    memset(p, 0, sizeof *p); p->lifo = lifo;
    for (int i = 0; i < SLOTS; i++) p->freelist[i] = SLOTS - 1 - i;  /* pop gives slot 0 first */
    p->nfree = SLOTS;
}
static uint32_t pool_alloc(Pool *p)
{
    int s = -1;
    if (p->lifo) { if (p->nfree) s = p->freelist[--p->nfree]; }
    else for (int i = 0; i < SLOTS; i++) if (!p->live[i]) { s = i; break; }
    if (s < 0) { p->fails++; return 0; }
    p->live[s] = 1; p->gen[s] = (p->gen[s] + 1) & 0xFFFFFFu;
    return p->gen[s] << 8 | (uint32_t)(s + 1);
}
static int pool_valid(Pool *p, uint32_t h)
{
    if (!h) return 0;
    int s = (int)(h & 0xFF) - 1;
    return s >= 0 && s < SLOTS && p->live[s] && p->gen[s] == h >> 8;
}
static void pool_free(Pool *p, uint32_t h)
{
    if (!pool_valid(p, h)) { p->stale++; return; }
    int s = (int)(h & 0xFF) - 1;
    p->live[s] = 0;
    if (p->lifo) p->freelist[p->nfree++] = s;
}

static void run_pool(void)
{
    for (int lifo = 1; lifo >= 0; lifo--) {
        Pool p; pool_init(&p, lifo);
        uint32_t held[12] = { 0 };
        xs = 0x9E3779B9u;                                    /* same script for both policies */
        out_s(lifo ? "pool lifo" : "pool lowest");
        for (int op = 0; op < 60; op++) {
            uint32_t r = rnd(), k = r % 12;
            if ((r >> 8) % 3 != 0) {
                if (!held[k]) { held[k] = pool_alloc(&p); out_sp(); out_hex(held[k], 4); }
                else {
                    uint32_t old = held[k];
                    pool_free(&p, old); held[k] = 0;
                    pool_free(&p, old);                      /* a second release is stale */
                }
            } else if (held[k]) {
                /* A raw slot reference keeps only the slot: it aliases whatever
                 * reuses the slot after a release. */
                uint32_t raw = held[k] & 0xFF;
                pool_free(&p, held[k]); held[k] = 0;
                uint32_t next = pool_alloc(&p);
                if (next && (next & 0xFF) == raw) p.alias++;
                for (int i = 0; i < 12; i++) if (!held[i]) { held[i] = next; break; }
            }
        }
        out_nl();
        out_s(lifo ? "pool lifo" : "pool lowest");
        out_s(" fails "); out_u64(p.fails); out_s(" stale "); out_u64(p.stale); out_s(" alias "); out_u64(p.alias); out_nl();
    }
}

static int d6_main(void)
{
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    run_mips();
    run_rng();
    run_wait();
    run_root();
    run_endian();
    run_pool();
    return 0;
}
