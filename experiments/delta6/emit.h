/* Delta VI: a tiny output layer shared by every fixture.
 *
 * Hosted builds write through stdio. The freestanding i386 profile has no C
 * library on this host, so it writes with the Linux int 0x80 system call and
 * supplies the few runtime helpers the compiler may call. Fixture code uses
 * only this header for output, so the same logic runs in both profiles.
 * Synthetic only: nothing here is included by src/ or any N64 build.
 */
#ifndef DELTA6_EMIT_H
#define DELTA6_EMIT_H

#include <stdint.h>
#include <stddef.h>

#ifdef DELTA6_FREESTANDING
void *memcpy(void *d, const void *s, size_t n);
void *memset(void *d, int v, size_t n);
void *memmove(void *d, const void *s, size_t n);
int memcmp(const void *x, const void *y, size_t n);
static inline long d6_sys(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("int $0x80" : "=a"(r) : "a"(n), "b"(a), "c"(b), "d"(c) : "memory");
    return r;
}
static inline void d6_write(const char *p, size_t n) { while (n) { long w = d6_sys(4, 1, (long)p, (long)n); if (w <= 0) return; p += w; n -= (size_t)w; } }
static inline void d6_exit(int status) { d6_sys(1, status, 0, 0); for (;;) {} }

/* Compiler support the freestanding link needs. Byte loops, no tricks. */
void *memcpy(void *d, const void *s, size_t n) { unsigned char *a = d; const unsigned char *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int v, size_t n) { unsigned char *a = d; while (n--) *a++ = (unsigned char)v; return d; }
void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *a = d; const unsigned char *b = s;
    if (a < b) while (n--) *a++ = *b++; else { a += n; b += n; while (n--) *--a = *--b; }
    return d;
}
int memcmp(const void *x, const void *y, size_t n) { const unsigned char *a = x, *b = y; for (; n; n--, a++, b++) if (*a != *b) return *a - *b; return 0; }
static inline uint64_t d6_udivmod(uint64_t n, uint64_t d, uint64_t *rem)
{
    uint64_t q = 0, r = 0;
    for (int i = 63; i >= 0; i--) { r = (r << 1) | ((n >> i) & 1); if (r >= d) { r -= d; q |= (uint64_t)1 << i; } }
    if (rem) *rem = r;
    return q;
}
uint64_t __udivmoddi4(uint64_t n, uint64_t d, uint64_t *rem);
uint64_t __udivmoddi4(uint64_t n, uint64_t d, uint64_t *rem) { return d6_udivmod(n, d, rem); }
uint64_t __udivdi3(uint64_t n, uint64_t d) { return d6_udivmod(n, d, 0); }
uint64_t __umoddi3(uint64_t n, uint64_t d) { uint64_t r; d6_udivmod(n, d, &r); return r; }
int64_t __divdi3(int64_t n, int64_t d)
{
    int neg = (n < 0) != (d < 0);
    uint64_t q = d6_udivmod(n < 0 ? 0 - (uint64_t)n : (uint64_t)n, d < 0 ? 0 - (uint64_t)d : (uint64_t)d, 0);
    return neg ? (int64_t)(0 - q) : (int64_t)q;
}
int64_t __moddi3(int64_t n, int64_t d)
{
    uint64_t r;
    d6_udivmod(n < 0 ? 0 - (uint64_t)n : (uint64_t)n, d < 0 ? 0 - (uint64_t)d : (uint64_t)d, &r);
    return n < 0 ? (int64_t)(0 - r) : (int64_t)r;
}
#else
#include <stdio.h>
#include <string.h>
static inline void d6_write(const char *p, size_t n) { fwrite(p, 1, n, stdout); }
#endif

static char d6_buf[256];
static size_t d6_len;

static inline void d6_flush(void) { d6_write(d6_buf, d6_len); d6_len = 0; }
static inline void out_c(char c) { if (d6_len == sizeof d6_buf) d6_flush(); d6_buf[d6_len++] = c; }
static inline void out_s(const char *s) { while (*s) out_c(*s++); }
static inline void out_u64(uint64_t v) { char t[24]; int i = 0; do { t[i++] = (char)('0' + v % 10); v /= 10; } while (v); while (i) out_c(t[--i]); }
static inline void out_i64(int64_t v) { if (v < 0) { out_c('-'); out_u64(0 - (uint64_t)v); } else out_u64((uint64_t)v); }
static inline void out_hex(uint64_t v, int digits) { for (int i = digits - 1; i >= 0; i--) out_c("0123456789abcdef"[(v >> (i * 4)) & 15]); }
static inline void out_sp(void) { out_c(' '); }
static inline void out_nl(void) { out_c('\n'); }

/* One "key value" line, the format every runner parses. */
static inline void line_i(const char *key, int64_t v) { out_s(key); out_sp(); out_i64(v); out_nl(); }
static inline void line_x(const char *key, uint64_t v, int digits) { out_s(key); out_sp(); out_hex(v, digits); out_nl(); }

static int d6_main(void);

#ifdef DELTA6_FREESTANDING
/* The kernel enters with a 16-byte aligned stack but no return address;
 * realign so SSE spills in the fixture stay aligned. */
__attribute__((force_align_arg_pointer, used)) void _start(void);
__attribute__((force_align_arg_pointer, used)) void _start(void) { int r = d6_main(); d6_flush(); d6_exit(r); }
#else
int main(void) { int r = d6_main(); d6_flush(); fflush(stdout); return r; }
#endif

#endif
