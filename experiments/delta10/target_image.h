/* Delta X: target addresses and records in a guest memory image, for any host width.
 *
 * A 64-bit host cannot compile the recovered units with the target's records
 * (tools/host_abi.py): 69 records move, 944 units are rejected by their layout
 * assertions. Code that needs target records there reads them through this
 * layer instead: a target address is a 32-bit value, never a host pointer, and
 * a record member is read at its o32 offset with an explicit byte order. The
 * accessors for every shared record are generated from Clang's o32 layout by
 * tools/target_records.py into the build tree (target_records.h).
 *
 * Out-of-range addresses never touch host memory: a read returns 0, a write is
 * dropped, and the fault counter of the image increases. Synthetic and isolated:
 * nothing in src/, byward/ or any N64 build includes it.
 */
#ifndef DELTA10_TARGET_IMAGE_H
#define DELTA10_TARGET_IMAGE_H

#include <stddef.h>
#include <stdint.h>

typedef uint32_t TargetAddr;

typedef struct {
    uint8_t *bytes;         /* host storage of the image */
    TargetAddr base;        /* target address of bytes[0], 0x80000000 for RDRAM */
    uint32_t size;
    int big_endian;         /* 1: bytes as the target stores them; 0: host order (little-endian) */
    uint32_t faults;        /* out-of-range accesses, which touched nothing */
} TargetImage;

static inline uint8_t *ti_span(TargetImage *img, TargetAddr a, uint32_t n)
{
    uint32_t off = a - img->base;
    if (a < img->base || off > img->size || n > img->size - off) {
        img->faults++;
        return 0;
    }
    return img->bytes + off;
}

static inline uint64_t ti_load(TargetImage *img, TargetAddr a, uint32_t n)
{
    const uint8_t *p = ti_span(img, a, n);
    uint64_t v = 0;
    uint32_t i;
    if (!p)
        return 0;
    for (i = 0; i < n; i++)
        v |= (uint64_t)p[img->big_endian ? n - 1 - i : i] << (8 * i);
    return v;
}

static inline void ti_store(TargetImage *img, TargetAddr a, uint32_t n, uint64_t v)
{
    uint8_t *p = ti_span(img, a, n);
    uint32_t i;
    if (!p)
        return;
    for (i = 0; i < n; i++)
        p[img->big_endian ? n - 1 - i : i] = (uint8_t)(v >> (8 * i));
}

static inline float ti_f32(uint32_t bits) { union { uint32_t u; float f; } x; x.u = bits; return x.f; }
static inline uint32_t ti_bits32(float f) { union { uint32_t u; float f; } x; x.f = f; return x.u; }
static inline double ti_f64(uint64_t bits) { union { uint64_t u; double f; } x; x.u = bits; return x.f; }
static inline uint64_t ti_bits64(double f) { union { uint64_t u; double f; } x; x.f = f; return x.u; }

#endif
