/* Delta VI floating-point evaluation probe (synthetic).
 *
 * Normalizes integer vectors to length 4096 in single precision and sums a
 * chain of products, the kind of arithmetic Omega's vector helpers do with
 * float. The oracle assumes IEEE binary32 with every operation rounded. A
 * build that evaluates in wider precision (x87) or contracts a*b+c into a
 * fused multiply-add can print different results. The runner reports how
 * many lines differ per configuration; it does not treat that as a defect of
 * the fixture. Floating-point equivalence with the N64 is not measured here.
 */
#include "emit.h"

#ifdef DELTA6_FREESTANDING
/* No libm here: the x87 square root, rounded to float on return, which is
 * what an i386 libm does. */
float sqrtf(float x);
float sqrtf(float x) { long double r = x; __asm__("fsqrt" : "+t"(r)); return (float)r; }
#endif

static uint32_t xs = 0x6D2B79F5u;
static uint32_t rnd(void) { xs ^= xs << 13; xs ^= xs >> 17; xs ^= xs << 5; return xs; }
static int32_t small(void) { return (int32_t)(rnd() % 20001u) - 10000; }

static int d6_main(void)
{
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    uint32_t differ_from_zero = 0;
    for (int i = 0; i < 300; i++) {
        int32_t x = small(), y = small(), z = small();
        float fx = (float)x, fy = (float)y, fz = (float)z;
        float sq = fx * fx + fy * fy + fz * fz;
        float len = __builtin_sqrtf(sq);
        int32_t nx = 0, ny = 0, nz = 0;
        if (len != 0.0f) { nx = (int32_t)(fx * 4096.0f / len); ny = (int32_t)(fy * 4096.0f / len); nz = (int32_t)(fz * 4096.0f / len); differ_from_zero++; }
        out_s("norm "); out_i64(x); out_sp(); out_i64(y); out_sp(); out_i64(z); out_sp();
        out_i64(nx); out_sp(); out_i64(ny); out_sp(); out_i64(nz); out_nl();
    }
    float acc = 0.0f;
    for (int i = 0; i < 2000; i++) {
        float a = (float)small() / 7.0f, b = (float)small() / 13.0f;
        acc = acc + a * b;
    }
    union { float f; uint32_t u; } bits = { acc };
    line_x("chain", bits.u, 8);
    line_i("nonzero", differ_from_zero);
    return 0;
}
