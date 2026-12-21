/* Delta IV experiment only. Never include this from src/.
 *
 * An explicit model of target storage for host tests: a big-endian byte image
 * addressed by 32-bit target addresses. A target address is a number, never
 * a host pointer, so a stored word keeps its exact value on 32- and 64-bit
 * hosts. Every access is bounds-checked. An address outside the modeled
 * segment is reported, never dereferenced, because no host behavior can stand
 * in for an unestablished target outcome. See docs/campaigns/delta/delta4.md. */
#ifndef DELTA4_TARGET_MODEL_H
#define DELTA4_TARGET_MODEL_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint32_t TargetAddr;

typedef struct {
    uint8_t *bytes;
    size_t size;
    TargetAddr base;   /* target address of bytes[0] */
    unsigned faults;   /* accesses outside the modeled segment */
    TargetAddr last_fault;
} TargetImage;

static inline const uint8_t *tgt_span(TargetImage *m, TargetAddr a, size_t n) {
    uint64_t off = (uint64_t)a - m->base;
    if (a < m->base || off + n > m->size) {
        m->faults++;
        m->last_fault = a;
        return NULL;
    }
    return m->bytes + off;
}

/* Byte assembly: alignment- and host-order-independent. */
static inline uint32_t tgt_u32(TargetImage *m, TargetAddr a) {
    const uint8_t *p = tgt_span(m, a, 4);
#ifdef DELTA4_MUTATE_ORDER
    /* Negative control only: host order must make the runner report mismatches. */
    return p ? (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0] : 0;
#endif
    return p ? (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3] : 0;
}

static inline uint16_t tgt_u16(TargetImage *m, TargetAddr a) {
    const uint8_t *p = tgt_span(m, a, 2);
    return p ? (uint16_t)(p[0] << 8 | p[1]) : 0;
}

static inline int16_t tgt_s16(TargetImage *m, TargetAddr a) {
    return (int16_t)tgt_u16(m, a);
}

static inline void tgt_put32(TargetImage *m, TargetAddr a, uint32_t v) {
    uint8_t *p = (uint8_t *)tgt_span(m, a, 4);
    if (p) {
        p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v;
    }
}

/* memcpy then swap: the compiler can emit one load. Same result. */
static inline uint32_t be32_memcpy(const void *p) {
    uint32_t v;
    memcpy(&v, p, 4);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    v = __builtin_bswap32(v);
#endif
    return v;
}

/* MIPS sllv/srlv/srav use the low five bits of the amount. C leaves larger
 * amounts undefined, so a host must state the target rule explicitly. */
static inline uint32_t tgt_sllv(uint32_t v, uint32_t n) { return v << (n & 31); }
static inline int32_t tgt_srav(int32_t v, uint32_t n) {
    return (int32_t)(v < 0 ? ~(~(uint32_t)v >> (n & 31)) : (uint32_t)v >> (n & 31));
}

#endif
