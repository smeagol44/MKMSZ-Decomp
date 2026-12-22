/* Delta VII lifetime probe: scoped code references and a reference-counted
 * resource cache. Synthetic only; nothing here reads src/ or game data.
 *
 * Part A, overlay-scoped references. Stage overlays share one base address
 * (802ECE30 on the N64), so a guest address alone does not name code. A
 * reference is the tuple (bank, address, load generation). Banks load into
 * one shared window. A host table resolves a reference only while the same
 * bank and the same load are resident, and reports every other case. A
 * "global address" table, which keys on the address alone, is run beside it
 * to show the silent collapse the architecture notes warn about.
 *
 * Part B, the palette cache contract recorded in config/contracts/pickups.tsv:
 * 8-byte handles where active == -1 means free, CPU handle = index + 0x80, a
 * cache keyed by source identity that is compared only when its size entry is
 * nonzero, a reference count decremented on release and freeing the handle at
 * zero, a hit returning the original handle, and a bulk release that frees
 * every 256-entry handle while 512-entry handles survive. The allocation order
 * (lowest free index) is a test choice, not a recorded contract.
 */
#include "emit.h"

/* ---------------- Part A ---------------- */
enum { BASE = 0x802ECE30u, NBANK = 4 };
static const uint32_t bank_size[NBANK] = {0x4000, 0x9000, 0x2000, 0x6800};
static int resident = -1;                 /* bank in the window, -1 none */
static uint32_t generation[NBANK];        /* loads per bank */
static uint32_t window_gen;               /* generation of the resident load */

typedef struct { int bank; uint32_t addr; uint32_t gen; } CodeRef;
enum { R_OK, R_NOT_RESIDENT, R_OTHER_BANK, R_STALE_LOAD, R_OUTSIDE, R_MISALIGNED, R_N };
static const char *const rname[R_N] = {"ok", "not_resident", "other_bank", "stale_load", "outside", "misaligned"};

static void load(int bank) { resident = bank; window_gen = ++generation[bank]; }
static void unload(void) { resident = -1; }

static CodeRef make_ref(int bank, uint32_t addr) { CodeRef r = {bank, addr, generation[bank]}; return r; }

static int resolve(CodeRef r)
{
    if (r.addr & 3) return R_MISALIGNED;
    if (r.addr < BASE || r.addr >= BASE + bank_size[r.bank]) return R_OUTSIDE;
    if (resident < 0) return R_NOT_RESIDENT;
    if (resident != r.bank) return R_OTHER_BANK;
#ifndef DELTA7_MUTANT_NOGEN_LOAD
    if (window_gen != r.gen) return R_STALE_LOAD;
#endif
    return R_OK;
}

/* Address-only lookup: anything inside the resident window "resolves". */
static int resolve_global(uint32_t addr)
{
    return resident >= 0 && addr >= BASE && addr < BASE + bank_size[resident];
}

/* ---------------- Part B ---------------- */
enum { NHANDLE = 6, FREE = -1 };
typedef struct { int16_t index, active; int32_t size; } Handle;              /* 8 bytes */
typedef struct { uint32_t source; uint16_t refs; uint16_t handle; } Entry;  /* 8 bytes */
static Handle handles[NHANDLE];
static Entry cache[NHANDLE];
static int32_t entry_size[NHANDLE];          /* parallel size table, 0 = empty */

static void pal_reset(void)
{
    for (int i = 0; i < NHANDLE; i++) { handles[i].index = 0; handles[i].active = FREE; handles[i].size = 0; cache[i].source = 0; cache[i].refs = 0; cache[i].handle = 0; entry_size[i] = 0; }
}

/* Returns the CPU handle, or 0 when no handle is free. */
static int pal_acquire(uint32_t source, int32_t size)
{
    for (int i = 0; i < NHANDLE; i++)
        if (entry_size[i] != 0 && cache[i].source == source) { cache[i].refs++; return cache[i].handle; }
    for (int i = 0; i < NHANDLE; i++) {
        if (handles[i].active == FREE) {
            handles[i].index = (int16_t)i; handles[i].active = (int16_t)i; handles[i].size = size;
            cache[i].source = source; cache[i].refs = 1; cache[i].handle = (uint16_t)(i + 0x80); entry_size[i] = size;
            return i + 0x80;
        }
    }
    return 0;
}

static void pal_free(int i) { handles[i].active = FREE; entry_size[i] = 0; cache[i].refs = 0; }

static void pal_release(int handle)
{
    int i = handle - 0x80;
    if (i < 0 || i >= NHANDLE || handles[i].active == FREE) return;
#ifdef DELTA7_MUTANT_NOREF
    pal_free(i);
#else
    if (--cache[i].refs == 0) pal_free(i);
#endif
}

static void pal_bulk_release(void)
{
    for (int i = 0; i < NHANDLE; i++) {
#ifdef DELTA7_MUTANT_BULK_ALL
        if (handles[i].active != FREE) pal_free(i);
#else
        if (handles[i].active != FREE && handles[i].size != 512) pal_free(i);
#endif
    }
}

static void pal_print(const char *op, int result)
{
    out_s("pal "); out_s(op); out_sp(); out_i64(result);
    for (int i = 0; i < NHANDLE; i++) {
        out_sp(); out_i64(handles[i].active); out_c('/'); out_i64(handles[i].size); out_c('/'); out_u64(cache[i].refs);
    }
    out_nl();
}

static int d6_main(void)
{
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    out_s("layout handle "); out_u64(sizeof(Handle)); out_s(" entry "); out_u64(sizeof(Entry)); out_nl();

    /* Part A script. */
    CodeRef refs[8];
    int nref = 0;
    load(0);
    refs[nref++] = make_ref(0, BASE + 0x100);     /* fire-like bank, live */
    refs[nref++] = make_ref(0, BASE + 0x3FFC);    /* last word of bank 0 */
    refs[nref++] = make_ref(0, BASE + 0x4000);    /* first word past bank 0 */
    refs[nref++] = make_ref(0, BASE + 0x102);     /* misaligned */
    for (int step = 0; step < 6; step++) {
        if (step == 1) { unload(); load(1); refs[nref++] = make_ref(1, BASE + 0x100); refs[nref++] = make_ref(1, BASE + 0x8000); }
        if (step == 2) { unload(); }
        if (step == 3) { load(0); }                /* the same bank again: a new load */
        if (step == 4) { refs[nref++] = make_ref(0, BASE + 0x100); }
        if (step == 5) { unload(); load(3); }
        out_s("ovl step "); out_i64(step); out_s(" resident "); out_i64(resident); out_sp(); out_u64(window_gen);
        for (int i = 0; i < nref; i++) {
            out_sp(); out_s(rname[resolve(refs[i])]); out_c('/'); out_u64((uint64_t)resolve_global(refs[i].addr));
        }
        out_nl();
    }

    /* Part B script. */
    pal_reset();
    int h[8];
    h[0] = pal_acquire(0x1000, 256);  pal_print("acquire", h[0]);
    h[1] = pal_acquire(0x2000, 512);  pal_print("acquire", h[1]);
    h[2] = pal_acquire(0x1000, 256);  pal_print("hit", h[2]);          /* same source: same handle */
    h[3] = pal_acquire(0x3000, 256);  pal_print("acquire", h[3]);
    pal_release(h[0]);                pal_print("release", h[0]);       /* refs 2 -> 1, still active */
    h[4] = pal_acquire(0x2000, 512);  pal_print("hit", h[4]);
    pal_bulk_release();               pal_print("bulk", 0);             /* 256s go, the 512 stays */
    h[5] = pal_acquire(0x1000, 256);  pal_print("acquire", h[5]);       /* index 0 is reused */
    pal_release(h[1]);                pal_print("release", h[1]);
    pal_release(h[1]);                pal_print("release", h[1]);       /* reaches zero, freed */
    pal_release(h[1]);                pal_print("release", h[1]);       /* already free: ignored */
    for (int k = 0; k < 7; k++) { int r = pal_acquire(0x4000u + (uint32_t)k * 16, k & 1 ? 512 : 256); pal_print("fill", r); }
    pal_bulk_release();               pal_print("bulk", 0);
    h[6] = pal_acquire(0x4010, 512);  pal_print("hit", h[6]);           /* a survivor is still a hit */
    return 0;
}
