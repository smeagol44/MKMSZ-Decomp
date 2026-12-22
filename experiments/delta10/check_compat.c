/* Delta X: checks of the compatibility layer, run on every host ABI that can execute.
 *
 * Output is "key value" lines. tools/platform_foundations.py compares them across
 * ABIs, with Python oracles (tools/target_arith.py for the division helpers) and,
 * for sprintf, with the host C library: the same cases compiled with
 * -DDELTA10_REFERENCE call snprintf instead of the layer. arith_vectors.h is
 * generated into the build tree from tools/target_arith.py's input list.
 */
#include "run.h"
#ifndef DELTA10_REFERENCE
#include "compat/compat.h"
#include "arith_vectors.h"
#else
#include <stdio.h>
#define sprintf_case(buf, ...) snprintf(buf, sizeof buf, __VA_ARGS__)
#endif

#ifndef DELTA10_REFERENCE
#define sprintf_case(buf, ...) compat_sprintf(buf, __VA_ARGS__)
static int trapped;
static void on_trap(int code) { trapped = code; }

static uint64_t fnv(uint64_t h, uint64_t v)
{
    for (int k = 0; k < 8; k++) {
        h ^= (v >> (8 * k)) & 0xFF;
        h *= 0x100000001B3ull;
    }
    return h;
}

static void check_arith(void)
{
    uint64_t hs = 0xCBF29CE484222325ull, hu = hs;
    unsigned traps = 0;
    compat_trap_handler = on_trap;
    for (unsigned i = 0; i < ARITH_COUNT; i++) {
        uint64_t n = arith_vectors[i][0], d = arith_vectors[i][1], r;
        trapped = 0;
        r = (uint64_t)func_800980A0((int64_t)n, (int64_t)d);
        hs = fnv(hs, trapped ? 0xDEAD0000u | (unsigned)trapped : r);
        traps += trapped != 0;
        trapped = 0;
        r = func_80098210(n, d);
        hu = fnv(hu, trapped ? 0xDEAD0000u | (unsigned)trapped : r);
    }
    compat_trap_handler = 0;
    line_i("arith inputs", ARITH_COUNT);
    line_i("arith traps", traps);
    line_x("arith signed", hs);
    line_x("arith unsigned", hu);
    line_x("arith int64_min_by_minus_one", (uint64_t)func_800980A0(INT64_MIN, -1));
    line_x("arith wide_exact_multiple", func_80098210(0x8000000000000000ull, 0x100000000ull));
}

static void check_messages(void)
{
    OSMesg slots[3], m = 0;
    OSMesgQueue q;
    int32_t r[8];
    compat_reset();
    osCreateMesgQueue(&q, slots, 3);
    r[0] = osSendMesg(&q, (OSMesg)(uintptr_t)1, OS_MESG_NOBLOCK);
    r[1] = osSendMesg(&q, (OSMesg)(uintptr_t)2, OS_MESG_NOBLOCK);
    r[2] = osJamMesg(&q, (OSMesg)(uintptr_t)9, OS_MESG_NOBLOCK);
    r[3] = osSendMesg(&q, (OSMesg)(uintptr_t)4, OS_MESG_NOBLOCK);   /* full */
    out_s("mesg order");
    for (int i = 0; i < 3; i++) { osRecvMesg(&q, &m, OS_MESG_NOBLOCK); out_c(' '); out_u((uintptr_t)m); }
    out_nl();
    r[4] = osRecvMesg(&q, &m, OS_MESG_NOBLOCK);                     /* empty, no block */
    r[5] = osRecvMesg(&q, &m, OS_MESG_BLOCK);                       /* empty, would block */
    out_s("mesg results");
    for (int i = 0; i < 6; i++) { out_c(' '); out_i(r[i]); }
    out_nl();
    line_i("mesg would_block", compat.would_block);
}

static void check_time(void)
{
    OSMesg slots[16], m;
    OSMesgQueue q;
    OSTimer t;
    compat_reset();
    osCreateMesgQueue(&q, slots, 16);
    osViSetEvent(&q, (OSMesg)(uintptr_t)100, 2);                     /* every second field */
    osSetTimer(&t, 1000000, 500000, &q, (OSMesg)(uintptr_t)200);    /* 1,000,000 then every 500,000 */
    compat_advance(3200000);
    out_s("time order");
    while (osRecvMesg(&q, &m, OS_MESG_NOBLOCK) == 0) { out_c(' '); out_u((uintptr_t)m); }
    out_nl();
    line_i("time count", osGetCount());
    line_i("time frames", compat.vi_frames);
    line_i("time ai_frequency_32000", osAiSetFrequency(32000));
    line_i("time ai_frequency_22050", osAiSetFrequency(22050));
}

/* Events that fall on one count: two one-shot timers and a periodic timer due on a
 * VI field, with a retrace message every field. Delivered all at once, in the
 * model's order, however the advance is split. */
static OSTimer co_timers[3];
static OSMesg co_slots[32];
static OSMesgQueue co_q;

static void co_setup(void)
{
    compat_reset();
    osCreateMesgQueue(&co_q, co_slots, 32);
    osViSetEvent(&co_q, (OSMesg)(uintptr_t)100, 1);
    osSetTimer(&co_timers[0], 781250, 0, &co_q, (OSMesg)(uintptr_t)201);
    osSetTimer(&co_timers[1], 781250, 0, &co_q, (OSMesg)(uintptr_t)202);
    osSetTimer(&co_timers[2], 781250, 781250, &co_q, (OSMesg)(uintptr_t)203);
}

/* "messages | frames | count" after the advance, as one comparable value. */
static uint64_t co_receipt(int print, const char *key)
{
    OSMesg m;
    uint64_t h = 0xCBF29CE484222325ull;
    if (print) out_s(key);
    while (osRecvMesg(&co_q, &m, OS_MESG_NOBLOCK) == 0) {
        if (print) { out_c(' '); out_u((uintptr_t)m); }
        h = (h ^ (uintptr_t)m) * 0x100000001B3ull;
    }
    if (print) { out_s(" | "); out_u(compat.vi_frames); out_s(" | "); out_u(compat.count); out_nl(); }
    h = (h ^ compat.vi_frames) * 0x100000001B3ull;
    return (h ^ compat.count) * 0x100000001B3ull;
}

static void check_coincident(void)
{
    static const uint32_t pieces[] = {0, 1, 781249, 0, 390625, 390625, 781250, 5};
    uint64_t combined;
    int equal;
    co_setup();
    compat_advance(781250);
    line_i("coincident queued_at_boundary", co_q.validCount);
    co_receipt(1, "coincident first_boundary");
    compat_advance(1);
    line_i("coincident queued_after_one_more", co_q.validCount);

    co_setup();
    compat_advance(2343755);
    combined = co_receipt(1, "coincident combined");
    co_setup();
    for (unsigned i = 0; i < sizeof pieces / sizeof pieces[0]; i++)
        compat_advance(pieces[i]);
    equal = co_receipt(0, 0) == combined;
    co_setup();
    for (unsigned i = 0; i < 24; i++)
        compat_advance(97657);
    compat_advance(2343755 - 24ull * 97657);
    equal = equal && co_receipt(0, 0) == combined;
    co_setup();
    for (unsigned i = 0; i < 2343755u; i++)
        compat_advance(1);
    line_i("coincident split_equal", equal && co_receipt(0, 0) == combined);

    /* A timer set to expire now fires on the next advance, even of zero counts. */
    compat_reset();
    osCreateMesgQueue(&co_q, co_slots, 32);
    compat_advance(781250);
    osSetTimer(&co_timers[0], 0, 0, &co_q, (OSMesg)(uintptr_t)204);
    compat_advance(0);
    line_i("coincident due_now", co_q.validCount);
}

static void check_devices(void)
{
    static uint8_t image[256], dst[16];
    OSMesg slots[4], m;
    OSMesgQueue q;
    OSIoMesg io;
    OSContPad pad[4];
    uint32_t saved, sum = 0;
    compat_reset();
    for (int i = 0; i < 256; i++) image[i] = (uint8_t)(i * 7 + 3);
    compat_set_cart(image, sizeof image);
    osCreateMesgQueue(&q, slots, 4);
    line_i("pi dma", osPiStartDma(&io, 0, 0, 0x10000010u, dst, 16, &q));
    for (int i = 0; i < 16; i++) sum += dst[i];
    line_i("pi sum", sum);
    line_i("pi message", osRecvMesg(&q, &m, OS_MESG_NOBLOCK) == 0 && m == (OSMesg)&io);
    line_i("pi out_of_range", osPiStartDma(&io, 0, 0, 0x100000F8u, dst, 16, &q));
    compat_set_pad(0, 0x8000, 12, -34);
    compat_set_pad(1, 0x0010, -80, 80);
    osContSetCh(2);
    osContStartQuery(&q);
    osRecvMesg(&q, &m, OS_MESG_NOBLOCK);
    for (int i = 0; i < 4; i++) { pad[i].button = 0xFFFF; pad[i].stick_x = pad[i].stick_y = 0; }
    osContGetReadData(pad);
    out_s("cont pads");
    for (int i = 0; i < 4; i++) { out_c(' '); out_x(pad[i].button, 4); out_c('/'); out_i(pad[i].stick_x); out_c('/'); out_i(pad[i].stick_y); }
    out_nl();
    compat_map(image, 0x80200000u, sizeof image);
    line_x("addr mapped", osVirtualToPhysical(image + 4));
    line_x("addr unmapped", osVirtualToPhysical(dst));
    saved = __osDisableInt();
    line_i("int nested", (int64_t)__osDisableInt() * 10 + saved);
    __osRestoreInt(saved);
    line_i("int restored", compat.int_enabled);
    line_x("int mask", osSetIntMask(0x401));
    line_x("int mask_now", osGetIntMask());
    line_i("layout boundary_records_wrong", compat_check_layout());
}
#endif

static void check_format(void)
{
    char b[96];
    const char *names[] = {"a", "abc", ""};
    int n;
#define CASE(...) do { n = sprintf_case(b, __VA_ARGS__); out_s("fmt "); out_i(n); out_c(' '); out_s(b); out_c('|'); out_nl(); } while (0)
    CASE("%d|%i|%u", -42, 7, 3000000000u);
    CASE("%5d|%-5d|%05d|%+d|% d", 42, 42, 42, 42, 42);
    CASE("%x|%X|%#x|%#X|%o|%#o", 0xBEEFu, 0xBEEFu, 255u, 255u, 8u, 8u);
    CASE("%08x|%.3d|%.0d|%3.2d", 0x1234u, 7, 0, 5);
    CASE("%c%c|%s|%.2s|%5s|%-5s|", 'M', 'K', names[1], names[1], names[0], names[2]);
    CASE("%ld|%lu|%lld|%llx", -1L, 4000000000UL, -9000000000LL, 0x123456789ULL);
    CASE("%hd|%hu|%hhd|%hhu", 70000, 70000, 300, 300);
    CASE("%*d|%-*d|%.*d", 6, 9, 6, 9, 4, 9);
    CASE("%d%%|%s/%02d", 99, "STAGE", 3);
    CASE("%u", 0u);
#undef CASE
#ifndef DELTA10_REFERENCE
    line_i("fmt errors_before", compat.format_errors);
    n = compat_sprintf(b, "x%fy", 1.5);
    line_s("fmt failclosed", b);
    line_i("fmt errors_after", compat.format_errors);
#endif
}

int delta10_main(void)
{
#ifndef DELTA10_REFERENCE
    compat_reset();
    line_i("pointer_bits", (int64_t)sizeof(void *) * 8);
    check_arith();
    check_messages();
    check_time();
    check_coincident();
    check_devices();
    compat_reset();
#endif
    check_format();
    return 0;
}
