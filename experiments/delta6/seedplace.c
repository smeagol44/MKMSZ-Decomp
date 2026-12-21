/* Delta VI seeded placement fixture: a platform-independent model of a
 * randomizer's placement rules, with no game data and no patching.
 *
 * Shape (the same as the MKMSZR global generator, see docs/campaigns/delta/delta6.md s4):
 *   candidate  Fisher-Yates over item indices; swap index = first 8 bytes of
 *              SHA-256(domain | seed UTF-8 | 0 | attempt be32 | counter be32),
 *              read big-endian, modulo (i + 1);
 *   solver     a fixed point over location requirements (bit masks of
 *              abstract tokens), collecting every reachable location per pass;
 *   policy     an explicit completion rule supplied by the caller;
 *   retry      the first accepted attempt below an explicit ceiling.
 *
 * Locations, items and tokens are synthetic numbers. The output is a
 * canonical big-endian table, the only thing a platform integration would
 * consume. A "compat" section runs the candidate step alone with the domain
 * and size of the MKMSZR global generator, so the runner can compare it with
 * that repository's Python when a checkout is supplied.
 */
#include "emit.h"

/* ---- SHA-256 (FIPS 180-4), byte oriented ------------------------------- */
typedef struct { uint32_t h[8]; uint8_t buf[64]; uint32_t len; uint64_t total; } Sha;
static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};
static uint32_t ror(uint32_t x, unsigned n) { return x >> n | x << (32 - n); }
static void sha_block(Sha *s, const uint8_t *p)
{
    uint32_t w[64], a, b, c, d, e, f, g, h;
    for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3]; e = s->h[4]; f = s->h[5]; g = s->h[6]; h = s->h[7];
    for (int i = 0; i < 64; i++) {
        uint32_t t1 = h + (ror(e, 6) ^ ror(e, 11) ^ ror(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        uint32_t t2 = (ror(a, 2) ^ ror(a, 13) ^ ror(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}
static void sha_init(Sha *s)
{
    static const uint32_t iv[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
    for (int i = 0; i < 8; i++) s->h[i] = iv[i];
    s->len = 0; s->total = 0;
}
static void sha_add(Sha *s, const uint8_t *p, uint32_t n)
{
    while (n--) { s->buf[s->len++] = *p++; s->total++; if (s->len == 64) { sha_block(s, s->buf); s->len = 0; } }
}
static void sha_end(Sha *s, uint8_t out[32])
{
    uint64_t bits = s->total * 8;
    uint8_t one = 0x80, zero = 0;
    sha_add(s, &one, 1);
    while (s->len != 56) sha_add(s, &zero, 1);
    for (int i = 7; i >= 0; i--) { uint8_t b = (uint8_t)(bits >> (i * 8)); sha_add(s, &b, 1); }
    for (int i = 0; i < 8; i++) { out[i * 4] = (uint8_t)(s->h[i] >> 24); out[i * 4 + 1] = (uint8_t)(s->h[i] >> 16); out[i * 4 + 2] = (uint8_t)(s->h[i] >> 8); out[i * 4 + 3] = (uint8_t)s->h[i]; }
}
static uint32_t slen(const char *s) { uint32_t n = 0; while (s[n]) n++; return n; }

/* ---- candidate --------------------------------------------------------- */
static void candidate(const uint8_t *domain, uint32_t dlen, const char *seed, uint32_t attempt, uint32_t n, uint32_t *values)
{
    for (uint32_t i = 0; i < n; i++) values[i] = i;
    uint32_t counter = 0;
    for (uint32_t index = n - 1; index > 0; index--, counter++) {
        Sha s; uint8_t d[32], be[8], zero = 0;
        sha_init(&s);
        sha_add(&s, domain, dlen);
        sha_add(&s, (const uint8_t *)seed, slen(seed));
        sha_add(&s, &zero, 1);
        for (int i = 0; i < 4; i++) { be[i] = (uint8_t)(attempt >> (24 - 8 * i)); be[4 + i] = (uint8_t)(counter >> (24 - 8 * i)); }
        sha_add(&s, be, 8);
        sha_end(&s, d);
        uint64_t v = 0;
#ifdef DELTA6_MUTANT_LE
        for (int i = 7; i >= 0; i--) v = v << 8 | d[i];     /* mutant: little-endian read */
#else
        for (int i = 0; i < 8; i++) v = v << 8 | d[i];
#endif
        uint32_t swap = (uint32_t)(v % ((uint64_t)index + 1));
        uint32_t t = values[index]; values[index] = values[swap]; values[swap] = t;
    }
}

/* ---- synthetic world ---------------------------------------------------- */
/* 16 locations in five areas. Tokens: bit 0 key A, bit 1 key B, bit 2 key C,
 * bit 3 the second of two upgrades (an item count requirement), bit 4 an
 * optional lamp that only opens a side area. */
#define NLOC 16
static const uint32_t need[NLOC] = { 0, 0, 0, 0, 1, 1, 1, 3, 3, 2, 5, 5, 7, 15, 16, 18 };
/* Items: 0 key A, 1 key B, 2 key C, 3 and 4 upgrades, 5 lamp, 6..15 filler. */
static uint32_t grants(uint32_t item) { return item < 3 ? 1u << item : item == 5 ? 16u : 0; }

typedef struct { uint32_t reached, tokens, upgrades, passes; uint32_t sphere[NLOC]; } Reach;

static Reach solve(const uint32_t *assign)
{
    Reach r; memset(&r, 0, sizeof r);
    for (;;) {
        uint32_t newly = 0;
        uint32_t have = r.tokens | (r.upgrades >= 2 ? 8u : 0u);
        for (uint32_t l = 0; l < NLOC; l++)
            if (!(r.reached >> l & 1) && (need[l] & ~have) == 0) newly |= 1u << l;
        if (!newly) break;
        r.passes++;
        for (uint32_t l = 0; l < NLOC; l++)
            if (newly >> l & 1) {
                r.reached |= 1u << l; r.sphere[l] = r.passes;
                r.tokens |= grants(assign[l]);
                if (assign[l] == 3 || assign[l] == 4) r.upgrades++;
            }
    }
    return r;
}

typedef struct { int all_locations; uint32_t tokens; uint32_t upgrades; } Policy;
static int accepted(const Reach *r, const Policy *p)
{
    if (r->upgrades < p->upgrades) return 0;
    if ((p->tokens & ~r->tokens) != 0) return 0;
    return !p->all_locations || r->reached == (1u << NLOC) - 1;
}

static const char DOMAIN[] = "DELTA6:SYNTHETIC:PLACEMENT:V1";

static void run_seed(const char *seed, const Policy *p, const char *policy_name)
{
    uint32_t a[NLOC];
    for (uint32_t attempt = 0; attempt < 1000; attempt++) {
        candidate((const uint8_t *)DOMAIN, sizeof DOMAIN, seed, attempt, NLOC, a);  /* includes the NUL */
        Reach r = solve(a);
        if (!accepted(&r, p)) continue;
        /* Canonical table: "D6PL", attempt be32, then (location, item, sphere)
         * as be16 triples. Its digest identifies the placement anywhere. */
        uint8_t table[8 + NLOC * 6], d[32];
        table[0] = 'D'; table[1] = '6'; table[2] = 'P'; table[3] = 'L';
        for (int i = 0; i < 4; i++) table[4 + i] = (uint8_t)(attempt >> (24 - 8 * i));
        for (uint32_t l = 0; l < NLOC; l++) {
            uint8_t *t = table + 8 + l * 6;
            t[0] = 0; t[1] = (uint8_t)l; t[2] = 0; t[3] = (uint8_t)a[l]; t[4] = 0; t[5] = (uint8_t)r.sphere[l];
        }
        Sha s; sha_init(&s); sha_add(&s, table, sizeof table); sha_end(&s, d);
        out_s("place "); out_s(policy_name); out_sp(); out_hex(slen(seed), 2); out_sp();
        for (uint32_t i = 0; seed[i]; i++) out_hex((uint8_t)seed[i], 2);
        out_s(" attempt "); out_u64(attempt); out_s(" passes "); out_u64(r.passes); out_s(" items");
        for (uint32_t l = 0; l < NLOC; l++) { out_sp(); out_u64(a[l]); }
        out_s(" digest "); for (int i = 0; i < 8; i++) out_hex(d[i], 2);
        out_nl();
        return;
    }
    out_s("place "); out_s(policy_name); out_s(" none"); out_nl();
}

static void run_compat(void)
{
    /* The MKMSZR global generator's domain (with its NUL) and size, 85. */
    static const uint8_t domain[] = "MKMSZR:PICKUPS:GLOBAL:V2";
    static const char *const seeds[] = { "0123456789ABCDEF", "DEADBEEFCAFEF00D", "a", "" };
    uint32_t v[85];
    for (unsigned s = 0; s < 4; s++)
        for (uint32_t attempt = 0; attempt < 3; attempt++) {
            candidate(domain, sizeof domain, seeds[s], attempt == 2 ? 0xFFFFFFFFu : attempt, 85, v);
            out_s("compat "); out_u64(s); out_sp(); out_u64(attempt == 2 ? 0xFFFFFFFFu : attempt);
            for (int i = 0; i < 85; i++) { out_sp(); out_u64(v[i]); }
            out_nl();
        }
}

static int d6_main(void)
{
    static const char *const seeds[] = {
        "", "0", "0123456789ABCDEF", "FFFFFFFFFFFFFFFF", "seed with spaces",
        "\xc3\x91" "and\xc3\xba-7", "\xe6\xb0\xb7" "-Sub-Zero-like-but-original",
    };
    static const Policy all = { 1, 0, 0 }, beatable = { 0, 7, 2 };
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    uint8_t d[32]; Sha s; sha_init(&s); sha_add(&s, (const uint8_t *)"abc", 3); sha_end(&s, d);
    out_s("sha256 abc "); for (int i = 0; i < 32; i++) out_hex(d[i], 2); out_nl();
    for (unsigned i = 0; i < sizeof seeds / sizeof seeds[0]; i++) { run_seed(seeds[i], &all, "all"); run_seed(seeds[i], &beatable, "beatable"); }
    run_compat();
    return 0;
}
