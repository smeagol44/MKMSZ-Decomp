/* Delta X: one output layer for checks that run on several host ABIs.
 *
 * DELTA10_HOSTED      stdio, for a hosted build (gcc -m64, clang)
 * DELTA10_I386        freestanding i386 Linux: write(2) and exit(2) by int 0x80,
 *                     for -m32 and -m32 -malign-double without a 32-bit C library
 * DELTA10_X32         freestanding x32 Linux (64-bit registers, 32-bit pointers), by syscall
 * DELTA10_WASM        WebAssembly without a C library: output through the imported
 *                     function env.delta10_write, entry exported as delta10_start
 *
 * A check defines `int delta10_main(void)` and prints "key value" lines. The
 * runner (tools/platform_foundations.py) compares the lines across ABIs and with
 * Python oracles. Synthetic only: nothing here is included by src/ or any N64 build.
 */
#ifndef DELTA10_RUN_H
#define DELTA10_RUN_H

#include <stddef.h>
#include <stdint.h>

#if defined(DELTA10_HOSTED)
#include <stdio.h>
static void delta10_write(const char *p, size_t n) { fwrite(p, 1, n, stdout); }
#else
/* Freestanding: the compiler may call these for aggregate copies. */
void *memcpy(void *d, const void *s, size_t n);
void *memset(void *d, int v, size_t n);
void *memmove(void *d, const void *s, size_t n);
int memcmp(const void *x, const void *y, size_t n);
#if defined(DELTA10_WASM)
__attribute__((import_module("env"), import_name("delta10_write"))) void delta10_write_import(const char *p, size_t n);
static void delta10_write(const char *p, size_t n) { delta10_write_import(p, n); }
#elif defined(DELTA10_I386)
static long delta10_sys(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
static void delta10_write(const char *p, size_t n)
{
    while (n) { long w = delta10_sys(4, 1, (long)p, (long)n); if (w <= 0) return; p += w; n -= (size_t)w; }
}
#elif defined(DELTA10_X32)
static long delta10_sys(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("syscall" : "=a"(r) : "a"(0x40000000L | n), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory");
    return r;
}
static void delta10_write(const char *p, size_t n)
{
    while (n) { long w = delta10_sys(1, 1, (long)p, (long)n); if (w <= 0) return; p += w; n -= (size_t)w; }
}
#else
#error "define DELTA10_HOSTED, DELTA10_I386, DELTA10_X32 or DELTA10_WASM"
#endif
#endif

static char delta10_buf[512];
static size_t delta10_len;
static void out_flush(void) { delta10_write(delta10_buf, delta10_len); delta10_len = 0; }
static void out_c(char c) { if (delta10_len == sizeof delta10_buf) out_flush(); delta10_buf[delta10_len++] = c; }
static void out_s(const char *s) { while (*s) out_c(*s++); }
static void out_u(uint64_t v) { char t[24]; int i = 0; do { t[i++] = (char)('0' + v % 10); v /= 10; } while (v); while (i) out_c(t[--i]); }
static void out_i(int64_t v) { if (v < 0) { out_c('-'); out_u(0 - (uint64_t)v); } else out_u((uint64_t)v); }
static void out_x(uint64_t v, int digits) { for (int i = digits - 1; i >= 0; i--) out_c("0123456789abcdef"[(v >> (i * 4)) & 15]); }
static void out_nl(void) { out_c('\n'); }
static void line_i(const char *k, int64_t v) { out_s(k); out_c(' '); out_i(v); out_nl(); }
static void line_x(const char *k, uint64_t v) { out_s(k); out_c(' '); out_x(v, 16); out_nl(); }
static void line_s(const char *k, const char *v) { out_s(k); out_c(' '); out_s(v); out_nl(); }

int delta10_main(void);

#if defined(DELTA10_HOSTED)
int main(void) { int r = delta10_main(); out_flush(); fflush(stdout); return r; }
#elif defined(DELTA10_WASM)
__attribute__((export_name("delta10_start"))) int delta10_start(void);
int delta10_start(void) { int r = delta10_main(); out_flush(); return r; }
#elif defined(DELTA10_I386) || defined(DELTA10_X32)
__attribute__((force_align_arg_pointer, used)) void _start(void);
__attribute__((force_align_arg_pointer, used)) void _start(void)
{
    int r = delta10_main();
    out_flush();
#if defined(DELTA10_I386)
    delta10_sys(1, r, 0, 0);
#else
    delta10_sys(60, r, 0, 0);
#endif
    for (;;) {}
}
#endif

#endif
