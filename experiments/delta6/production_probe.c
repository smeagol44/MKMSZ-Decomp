/* Delta VI production probe: host execution of unmodified matching source.
 *
 * The runner compiles five translation units from src/ exactly as they are
 * (engine_math.c, segment_wp_80015ea4.c, segment_wp_80015f80.c,
 * random_threshold.c, vector_root.c) with host compilers, links them with this
 * harness, and compares the output with the same oracles as the synthetic
 * components: Sigma's RandomModel and Omega's vector-root contract.
 *
 * The harness supplies every external the units name. Target RAM words are
 * ordinary host variables here; their addresses are irrelevant to these
 * routines. The resident 64-bit division helper is provided as the
 * truncating signed division that Omega documents. Nothing in src/ or any
 * N64 build changes, and this is not evidence about the N64 build itself.
 */
#include "emit.h"

/* Externals of engine_math.c and the random units. */
short field_802E823A, field_800B7574, field_800B7576;
int field_800C11A4;
int field_8009A5A0, view_focal_length;
float field_802C1A08;
volatile int field_802C177C, field_802C1780, field_802C1784;
float installed_translation_x, installed_translation_y, installed_translation_z;
float __sinf(float x);
float __cosf(float x);
float __sinf(float x) { return x; }      /* not exercised */
float __cosf(float x) { return x; }    /* not exercised */

/* The production units' own declarations. */
void random_seed(short a, short b);
int random_word(void);
int random_spread(int limit);
short random_step(void);
int random_uniform(unsigned int n);
int random_permille(int n);
int vector_length_estimate(int square);

/* Omega: the helper takes both magnitudes, divides and negates the result
 * for opposite signs, which is division truncated toward zero. */
long long func_800980A0(long long n, long long d);
long long func_800980A0(long long n, long long d)
{
    unsigned long long un = n < 0 ? 0 - (unsigned long long)n : (unsigned long long)n;
    unsigned long long ud = d < 0 ? 0 - (unsigned long long)d : (unsigned long long)d;
    unsigned long long q = ud ? un / ud : 0;
    return ((n < 0) != (d < 0)) ? (long long)(0 - q) : (long long)q;
}

static uint32_t xs = 0x1B873593u;
static uint32_t rnd(void) { xs ^= xs << 13; xs ^= xs >> 17; xs ^= xs << 5; return xs; }

static int d6_main(void)
{
    static const uint32_t seeds[][2] = { {0, 0}, {1, 1}, {0x7FFF, 0x7FFF}, {0x8000, 0x8000}, {0xFFFF, 1}, {0x1234, 0xFEDC}, {3, 0xFFFD} };
    static const uint32_t ns[] = { 0, 1, 2, 3, 7, 100, 1000, 0x7FFFFFFFu, 0xFFFFFFFFu };
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    for (unsigned s = 0; s < 7 + 9; s++) {
        uint32_t a, b;
        if (s < 7) { a = seeds[s][0]; b = seeds[s][1]; } else { a = rnd(); b = rnd(); }
        /* The low halfwords, as the target's short arguments carry them. */
        random_seed((short)((int32_t)((a & 0xFFFF) ^ 0x8000) - 0x8000), (short)((int32_t)((b & 0xFFFF) ^ 0x8000) - 0x8000));
        out_s("rng seed "); out_hex(a & 0xFFFF, 4); out_sp(); out_hex(b & 0xFFFF, 4); out_sp(); out_hex((uint16_t)field_800B7576, 4); out_nl();
        out_s("rng words");
        for (int i = 0; i < 24; i++) { out_sp(); out_i64(random_word()); }
        out_nl();
        out_s("rng uniform");
        for (unsigned i = 0; i < sizeof ns / sizeof ns[0]; i++) { out_sp(); out_u64((uint32_t)random_uniform(ns[i])); }
        out_nl();
        out_s("rng spread");
        out_sp(); out_i64(random_spread(0)); out_sp(); out_i64(random_spread(5)); out_sp(); out_i64(random_spread(0x40000000));
        out_s(" permille");
        out_sp(); out_u64((uint32_t)random_permille(0)); out_sp(); out_u64((uint32_t)random_permille(500));
        out_sp(); out_u64((uint32_t)random_permille(1000)); out_sp(); out_u64((uint32_t)random_permille(0x103E8));
        out_s(" product "); out_i64(field_800C11A4);
        out_nl();
    }
    for (uint32_t i = 0; i < 400; i++) {
        uint32_t v = i < 200 ? i + 1 : (rnd() & 0x7FFFFFFFu) | 1;
        out_s("root "); out_u64(v); out_sp(); out_i64(vector_length_estimate((int)v)); out_nl();
    }
    return 0;
}
