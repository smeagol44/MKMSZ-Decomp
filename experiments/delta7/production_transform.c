/* Delta VII production probe: the resident fixed-point transform helpers.
 *
 * Compiled with host compilers exactly as they are in src/n64/resident/math:
 *   transform_scale.c       transform_copy_current, transform_scale_columns
 *   split_vector.c          transform_split_words
 *   segment_wp_800710f0.c   transform_install_rotation
 *   matrix_ops.c            transform_multiply_rotation, transform_set_translation,
 *                           transform_rotation_xyz, transform_rotation_yxz
 *   math_80089FA0.c         matrix_pack_fixed
 *   math_8008A038.c         matrix_unpack_fixed
 *   math_8008A0E0.c         matrix_identity_f32
 *   math_8008A130.c         matrix_pack_identity
 *   scale_triples.c         scale_single_byte_triple, func_8005DA5C, func_8005DC10
 *   byte_fill.c             fill_bytes (an IDO unit on the target)
 * The oracles in tools/delta7_oracles.py follow the stated contracts: Q12
 * coefficients, signed 16.16 packing with integer words first, wrap-around
 * where the source says so, truncating division, IEEE binary32 per
 * operation for the float paths. Lines starting with "fp" depend on binary32
 * evaluation and are compared strictly only where the runner knows the
 * configuration evaluates binary32 without contraction or x87 excess
 * precision. Lines starting with "hazard" record host behavior outside the
 * stated domain and are never compared.
 *
 * The angle helpers matrix_ops.c calls are harness inputs that return fixed
 * Q12 values: the test covers the composition order, not trigonometry. The
 * three functions that need unexercised helpers (premultiply_z and
 * view_project_packed_point, plus the frustum builders in other units) are
 * linked or left out and are not counted.
 */
#include "emit.h"
#include "transform.h"

/* Externals of the units under test. */
Transform field_802C1768;
float field_801114F8[3][3];
float field_8011151C, field_80111520, field_80111524;
float field_802C1A08;
int field_80111DBC;

static const short angle_table[8][2] = {   /* {cos, sin} in Q12, harness inputs */
    {4096, 0}, {0, 4096}, {2896, 2896}, {-4096, 0}, {3547, 2048}, {-2048, 3547}, {4095, 1}, {1, -4095}};
int angle_cosine_q12(int a);
int angle_sine_q12_alt(int a);
int angle_cosine_q12(int a) { return angle_table[a & 7][0]; }
int angle_sine_q12_alt(int a) { return angle_table[a & 7][1]; }
/* Called only by functions this probe does not exercise. */
short (*transform_premultiply_rotation(short src[][3], short out[][3]))[3];
short (*transform_premultiply_rotation(short src[][3], short out[][3]))[3] { (void)src; return out; }
void transform_current_point(short *in, int *out, int *unused);
void transform_current_point(short *in, int *out, int *unused) { (void)in; (void)unused; out[0] = out[1] = 0; out[2] = 1; }

void transform_copy_current(Transform *out);
Transform *transform_scale_columns(Transform *matrix, int *scale);
void transform_split_words(Transform *t, int *input, int *output);
void transform_install_rotation(void *coefficients);
Transform *transform_multiply_rotation(short left[][3], short right[][3], Transform *out);
Transform *transform_set_translation(Transform *out, int *v);
Transform *transform_rotation_xyz(short *angles, Transform *out);
Transform *transform_rotation_yxz(short *angles, Transform *out);
void matrix_pack_fixed(float (*matrix)[4], unsigned *out);
void matrix_unpack_fixed(float (*matrix)[4], unsigned *words);
void matrix_identity_f32(float (*matrix)[4]);
void matrix_pack_identity(unsigned *out);
void scale_single_byte_triple(unsigned char *bytes, int factor);
void func_8005DA5C(unsigned char *bytes, int factor);
void func_8005DC10(unsigned char *bytes, int factor);
void fill_bytes(unsigned char *dst, unsigned char value, unsigned int length);

static uint32_t xs = 0x2545F491u;
static uint32_t rnd(void) { xs ^= xs << 13; xs ^= xs >> 17; xs ^= xs << 5; return xs; }
static uint32_t fbits(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
static float bitsf(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }

static void print_transform(const char *key, const Transform *t)
{
    out_s(key);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { out_sp(); out_i64(t->m[i][j]); }
    out_sp(); out_i64(t->x); out_sp(); out_i64(t->y); out_sp(); out_i64(t->z); out_nl();
}

static short coef(uint32_t r, int big)
{
    /* Mostly Q12 rotation-sized values, some full-range halfwords. */
    int v = big ? (int)(int16_t)(r & 0xFFFF) : (int)(r % 8193) - 4096;
    return (short)v;
}

static void random_transform(Transform *t, int big)
{
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) t->m[i][j] = coef(rnd(), big);
    t->x = (int)rnd(); t->y = (int)rnd(); t->z = (int)rnd();
}

/* Big-endian codec for the 32-byte target record: nine halfwords, two pad
 * bytes, three words. The layout comes from the target, not the host. */
static void decode_transform(const unsigned char *b, Transform *t)
{
    for (int k = 0; k < 9; k++) t->m[k / 3][k % 3] = (short)(int16_t)(uint16_t)((b[2 * k] << 8) | b[2 * k + 1]);
    int *w[3] = {&t->x, &t->y, &t->z};
    for (int k = 0; k < 3; k++) {
        const unsigned char *p = b + 0x14 + 4 * k;
        *w[k] = (int)(((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]);
    }
}

static void encode_transform(const Transform *t, unsigned char *b)
{
    for (int k = 0; k < 9; k++) { uint16_t h = (uint16_t)t->m[k / 3][k % 3]; b[2 * k] = (unsigned char)(h >> 8); b[2 * k + 1] = (unsigned char)h; }
    const int *w[3] = {&t->x, &t->y, &t->z};
    for (int k = 0; k < 3; k++) {
        uint32_t u = (uint32_t)*w[k];
        unsigned char *p = b + 0x14 + 4 * k;
        p[0] = (unsigned char)(u >> 24); p[1] = (unsigned char)(u >> 16); p[2] = (unsigned char)(u >> 8); p[3] = (unsigned char)u;
    }
}

static int d6_main(void)
{
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    out_s("layout transform "); out_u64(sizeof(Transform)); out_sp(); out_u64(offsetof(Transform, x)); out_sp();
    out_u64(offsetof(Transform, z)); out_nl();

    /* Column scale: Q12 factors, translation untouched, halfword stores. */
    static const int scales[][3] = {{4096, 4096, 4096}, {2048, 8192, 1}, {0, -4096, 65535}, {-65535, 12288, 4095}, {40000, -1, 3}};
    for (unsigned c = 0; c < 40; c++) {
        Transform t; int s[3];
        random_transform(&t, c >= 20);
        if (c < 5) { s[0] = scales[c][0]; s[1] = scales[c][1]; s[2] = scales[c][2]; }
        else for (int k = 0; k < 3; k++) s[k] = (int)(rnd() % 131071) - 65535;
        print_transform("xf in", &t);
        Transform *r = transform_scale_columns(&t, s);
        out_s("xf scale "); out_i64(s[0]); out_sp(); out_i64(s[1]); out_sp(); out_i64(s[2]); out_sp(); out_u64(r == &t); out_nl();
        print_transform("xf out", &t);
    }

    /* Split-word transform: high and low halves through the same rows. */
    static const int inputs[][3] = {{0, 0, 0}, {65536, -65536, 1}, {0x7FFFFFFF, (int)0x80000000u, -1},
                                    {-65535, 65535, 32768}, {1 << 30, -(1 << 30), 123456789}};
    for (unsigned c = 0; c < 60; c++) {
        Transform t; int in[3], out[3];
        random_transform(&t, c >= 30);
        if (c < 5) { in[0] = inputs[c][0]; in[1] = inputs[c][1]; in[2] = inputs[c][2]; }
        else { in[0] = (int)rnd(); in[1] = (int)rnd(); in[2] = (int)rnd(); }
        if (c == 5 || c == 6) {   /* the low-half dot product exceeds 2^31 and must wrap */
            for (int k = 0; k < 9; k++) t.m[k / 3][k % 3] = (short)(c == 5 ? -32768 : 32767);
            for (int k = 0; k < 3; k++) in[k] = c == 5 ? (int)0xFFFF8000u : 0x7FFF;
        }
        print_transform("split t", &t);
        transform_split_words(&t, in, out);
        out_s("split io"); for (int k = 0; k < 3; k++) { out_sp(); out_i64(in[k]); }
        for (int k = 0; k < 3; k++) { out_sp(); out_i64(out[k]); }
        out_nl();
    }

    /* Rotation installer: halfword copy, float copy and shortcut flags. */
    for (unsigned c = 0; c < 24; c++) {
        unsigned short in[3][3];
        for (int k = 0; k < 9; k++) {
            uint32_t r = rnd();
            static const unsigned short special[] = {0x1000, 0, 0xF000, 0x0FFF, 0x1001, 0x8000, 0x7FFF, 0xFFFF};
            in[k / 3][k % 3] = (c < 8 || (r & 3)) ? special[(r >> 3) & 7] : (unsigned short)(r >> 8);
        }
        field_80111DBC = 0x5A5A5A5A;
        transform_install_rotation(in);
        out_s("install");
        for (int k = 0; k < 9; k++) { out_sp(); out_hex(in[k / 3][k % 3], 4); }
        out_s(" m");
        for (int k = 0; k < 9; k++) { out_sp(); out_i64(field_802C1768.m[k / 3][k % 3]); }
        out_s(" f");
        for (int k = 0; k < 9; k++) { out_sp(); out_hex(fbits(field_801114F8[k / 3][k % 3]), 8); }
        out_s(" flags "); out_hex((uint32_t)field_80111DBC, 8); out_nl();
        Transform copy;
        field_802C1768.x = (int)rnd(); field_802C1768.y = (int)rnd(); field_802C1768.z = (int)rnd();
        transform_copy_current(&copy);
        print_transform("copy", &copy);
    }

    /* Float rotation product, in place and out of place. */
    for (unsigned c = 0; c < 40; c++) {
        Transform a, b, out;
        random_transform(&a, 0); random_transform(&b, 0);
        if (c >= 20) for (int k = 0; k < 9; k++) { a.m[k / 3][k % 3] = (short)((int)(rnd() % 32769) - 16384); b.m[k / 3][k % 3] = (short)((int)(rnd() % 32769) - 16384); }
        if (c >= 20 && c < 23) {  /* binary32 rounding crosses a Q12 step: exact arithmetic differs */
            static const short rows[3][2][3] = {{{-2682, 11904, -15020}, {-1614, -15214, 9654}},
                                                {{8519, 2481, 12199}, {-13116, -1370, 5480}},
                                                {{3570, -13668, 11426}, {12890, 15909, -12907}}};
            for (int k = 0; k < 3; k++) { a.m[0][k] = rows[c - 20][0][k]; b.m[k][0] = rows[c - 20][1][k]; }
        }
        out = a;
        print_transform("fp mul a", &a); print_transform("fp mul b", &b);
        Transform *r = transform_multiply_rotation(a.m, b.m, &out);
        out_s("fp mul ret "); out_u64(r == &out); out_nl();
        print_transform("fp mul out", &out);
        transform_multiply_rotation(a.m, b.m, &a);       /* output aliases the left input */
        print_transform("fp mul alias", &a);
    }
    for (unsigned c = 0; c < 16; c++) {
        short ang[3] = {(short)c, (short)(c * 3 + 1), (short)(c * 5 + 2)};
        Transform t; int v[3];
        v[0] = (int)rnd(); v[1] = (int)rnd(); v[2] = (int)rnd();   /* sequenced: rnd() order matters */
        random_transform(&t, 0);
        transform_rotation_xyz(ang, &t);
        print_transform("fp rot xyz", &t);
        transform_rotation_yxz(ang, &t);
        transform_set_translation(&t, v);
        print_transform("fp rot yxz", &t);
    }

    /* 16.16 matrices: identity, pack, unpack. */
    {
        float m[4][4]; unsigned w[16];
        matrix_identity_f32(m);
        out_s("ident"); for (int k = 0; k < 16; k++) { out_sp(); out_hex(fbits(m[k / 4][k % 4]), 8); } out_nl();
        for (int k = 0; k < 16; k++) w[k] = 0xDEADBEEFu;
        matrix_pack_identity(w);
        out_s("pack ident"); for (int k = 0; k < 16; k++) { out_sp(); out_hex(w[k], 8); } out_nl();
    }
    for (unsigned c = 0; c < 40; c++) {
        float m[4][4], back[4][4]; unsigned w[16];
        for (int k = 0; k < 16; k++) {
            uint32_t r = rnd();
            float f;
            if (c < 10) f = (float)((int)(r % 2001) - 1000) / 8.0f;           /* exact in 16.16 */
            else if (c < 30) f = (float)((int32_t)r) / 65536.0f;             /* full 16.16 range */
            else f = bitsf((r & 0x807FFFFFu) | ((110u + r % 30u) << 23));    /* |f| < 2^15 */
            m[k / 4][k % 4] = f;
        }
        matrix_pack_fixed(m, w);
        out_s("pack in"); for (int k = 0; k < 16; k++) { out_sp(); out_hex(fbits(m[k / 4][k % 4]), 8); } out_nl();
        out_s("pack out"); for (int k = 0; k < 16; k++) { out_sp(); out_hex(w[k], 8); } out_nl();
        matrix_unpack_fixed(back, w);
        out_s("unpack"); for (int k = 0; k < 16; k++) { out_sp(); out_hex(fbits(back[k / 4][k % 4]), 8); } out_nl();
    }
#ifdef DELTA7_OUT_OF_RANGE
    {
        /* Outside the contract (|f| >= 2^15, NaN). The float-to-int conversion
         * is undefined in C here, so the runner enables this block only in
         * builds without sanitizers, and once on purpose under UBSan. */
        float m[4][4] = {{40000.0f, -40000.0f, 1e30f, -1e30f}, {0, 0, 0, 0}, {0, 0, 0, 0}, {0, 0, 0, 0}};
        unsigned w[16];
        m[1][0] = bitsf(0x7FC00000u);
        matrix_pack_fixed(m, w);
        out_s("hazard pack_out_of_range"); for (int k = 0; k < 2; k++) { out_sp(); out_hex(w[k], 8); } out_sp(); out_hex(w[8], 8); out_sp(); out_hex(w[9], 8); out_sp(); out_hex(w[2], 8); out_nl();
    }
#endif

    /* Byte triples: low product word as a signed dividend, truncation. */
    static const int factors[] = {0, 1, 127, 128, 129, 255, 256, -1, -128, 0x00FFFFFF, 0x01000001, 0x7FFFFFFF, (int)0x80000000u, 0x40000000, -0x40000000};
    for (unsigned c = 0; c < 45; c++) {
        unsigned char buf[56];
        for (int k = 0; k < 56; k++) buf[k] = (unsigned char)(c < 15 ? (k * 37 + 11) : (int)(rnd() >> 24));
        int f = c < 15 ? factors[c] : (int)rnd();
        int which = (int)(c % 3);
        if (which == 0) scale_single_byte_triple(buf, f);
        else if (which == 1) func_8005DA5C(buf, f);
        else func_8005DC10(buf, f);
        out_s("triple "); out_i64(which); out_sp(); out_i64(f);
        for (int k = 0; k < 56; k++) { out_sp(); out_hex(buf[k], 2); }
        out_nl();
    }

    /* Byte fill, including length zero and the bytes around the span. */
    for (unsigned c = 0; c < 12; c++) {
        unsigned char buf[40];
        for (int k = 0; k < 40; k++) buf[k] = (unsigned char)(0x80 + k);
        unsigned len = c < 4 ? c : (unsigned)(rnd() % 33);
        unsigned char v = (unsigned char)(c == 5 ? 0 : c == 6 ? 0xFF : rnd() >> 24);
        fill_bytes(buf + 4, v, len);
        out_s("fill "); out_u64(len); out_sp(); out_hex(v, 2);
        for (int k = 0; k < 40; k++) { out_sp(); out_hex(buf[k], 2); }
        out_nl();
    }

    /* Codec: a target-order record decoded on the host, scaled by the
     * production helper and encoded again. */
    for (unsigned c = 0; c < 12; c++) {
        unsigned char img[32], img2[32];
        for (int k = 0; k < 32; k++) img[k] = (unsigned char)(rnd() >> 24);
        img[18] = img[19] = 0;    /* target padding */
        Transform t; int s[3];
        s[0] = (int)(rnd() % 8192); s[1] = 4096; s[2] = -(int)(rnd() % 8192);
        decode_transform(img, &t);
        transform_scale_columns(&t, s);
        memcpy(img2, img, 32);
        encode_transform(&t, img2);
        out_s("codec "); out_i64(s[0]); out_sp(); out_i64(s[2]);
        out_sp(); for (int k = 0; k < 32; k++) out_hex(img[k], 2);
        out_sp(); for (int k = 0; k < 32; k++) out_hex(img2[k], 2);
        out_nl();
        Transform raw;
        memcpy(&raw, img, sizeof raw);    /* host-order reinterpretation: wrong on little-endian hosts */
        out_s("hazard codec_raw_m00 "); out_i64(raw.m[0][0]); out_sp(); out_i64(t.m[0][0]); out_nl();
    }
    return 0;
}
