/* Delta IV synthetic portability fixture. Not game code, not game data.
 *
 * Input: a synthetic big-endian image written by tools/portability_experiments.py.
 * It holds a list of 24-byte records at 32-bit target addresses, one integer
 * word that stores a target pointer, one that stores a target function
 * address, a packed flag word and an odd-aligned byte stream. Each scenario
 * prints `key value` lines. The runner decodes the same image independently
 * in Python and compares every line. See docs/campaigns/delta/delta4.md. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "target_model.h"

enum { RECORD = 0x18, HEAD = 0x00, STREAM = 0x301, MAX_RECORDS = 16 };

/* Approach A: a native overlay, as matching source declares target records. */
typedef struct NativeRecord {
    struct NativeRecord *next;
    uint16_t kind;
    int16_t wait;
    uint32_t args[2];
    int32_t value;
    uint32_t flags;
} NativeRecord;

/* An explicit-width mirror: stable offsets on every host, but host byte order. */
typedef struct {
    uint32_t next;
    uint16_t kind;
    int16_t wait;
    uint32_t args[2];
    int32_t value;
    uint32_t flags;
} MirrorRecord;
_Static_assert(sizeof(MirrorRecord) == RECORD && offsetof(MirrorRecord, args) == 8 &&
               offsetof(MirrorRecord, flags) == 0x14, "explicit-width mirror is host independent");

/* Big-endian GCC allocates the first bit field at the most significant end. */
typedef struct {
    unsigned mode : 4;
    unsigned count : 12;
    unsigned id : 16;
} TargetFlags;

/* Approach C: decode into host-native records joined by host pointers. */
typedef struct HostRecord {
    struct HostRecord *next, *partner;
    TargetAddr address, partner_address, handler;
    unsigned kind;
    int wait, value;
    uint32_t flags;
} HostRecord;

static int32_t handler_add(int32_t a, int32_t b) { return a + b; }
static int32_t handler_xor(int32_t a, int32_t b) { return a ^ b; }

/* Stored function words keep their target value. Map them, never widen them. */
static const struct {
    TargetAddr address;
    int32_t (*run)(int32_t, int32_t);
} handlers[] = {{0x8002B574u, handler_add}, {0x8002B5A0u, handler_xor}};

static int32_t (*lookup(TargetAddr a))(int32_t, int32_t) {
    for (size_t i = 0; i < sizeof handlers / sizeof *handlers; i++)
        if (handlers[i].address == a)
            return handlers[i].run;
    return NULL;
}

static uint32_t fnv(const uint8_t *p, size_t n) {
    uint32_t h = 2166136261u;
    while (n--)
        h = (h ^ *p++) * 16777619u;
    return h;
}

/* Approach B: read every field through the explicit model. */
static void explicit_model(TargetImage *m) {
    unsigned n = 0;
    for (TargetAddr a = tgt_u32(m, m->base + HEAD); a && n < MAX_RECORDS; a = tgt_u32(m, a), n++) {
        TargetAddr partner = tgt_u32(m, a + 8), word = tgt_u32(m, a + 12);
        int32_t value = (int32_t)tgt_u32(m, a + 16);
        int32_t partner_value = partner ? (int32_t)tgt_u32(m, partner + 16) : 0;
        int32_t (*run)(int32_t, int32_t) = lookup(word);
        printf("explicit %08X %u %d %d %d %s %d\n", a, tgt_u16(m, a + 4), tgt_s16(m, a + 6), value,
               partner_value, run ? "mapped" : "unmapped", run ? run(value, partner_value) : 0);
    }
    printf("explicit_records %u\nexplicit_faults %u\nexplicit_last_fault %08X\n", n, m->faults,
           m->last_fault);
}

static void native_overlay(TargetImage *m) {
    TargetAddr first = tgt_u32(m, m->base + HEAD);
    const uint8_t *p = tgt_span(m, first, RECORD);
    NativeRecord r = {0};
    memcpy(&r, p, sizeof r < RECORD ? sizeof r : RECORD);
    printf("overlay_size %zu\noverlay_args_offset %zu\n", sizeof(NativeRecord), offsetof(NativeRecord, args));
    printf("overlay_kind_matches %d\n", r.kind == tgt_u16(m, first + 4));
}

static void decoded(TargetImage *m) {
    HostRecord pool[MAX_RECORDS] = {0}, *head = NULL, *tail = NULL;
    unsigned n = 0;
    for (TargetAddr a = tgt_u32(m, m->base + HEAD); a && n < MAX_RECORDS; a = tgt_u32(m, a)) {
        HostRecord *r = &pool[n++];
        *r = (HostRecord){.address = a, .kind = tgt_u16(m, a + 4), .wait = tgt_s16(m, a + 6),
                          .partner_address = tgt_u32(m, a + 8), .handler = tgt_u32(m, a + 12),
                          .value = (int32_t)tgt_u32(m, a + 16), .flags = tgt_u32(m, a + 20)};
        if (tail)
            tail->next = r;
        else
            head = r;
        tail = r;
    }
    for (unsigned i = 0; i < n; i++)
        for (unsigned j = 0; j < n; j++)
            if (pool[i].partner_address == pool[j].address)
                pool[i].partner = &pool[j];
    unsigned unresolved = 0;
    for (HostRecord *r = head; r; r = r->next) {
        unresolved += r->partner_address && !r->partner;
        int32_t pv = r->partner ? r->partner->value : 0;
        int32_t (*run)(int32_t, int32_t) = lookup(r->handler);
        printf("decoded %08X %u %d %d %d %s %d\n", r->address, r->kind, r->wait, r->value, pv,
               run ? "mapped" : "unmapped", run ? run(r->value, pv) : 0);
        r->wait -= 1;
    }
    printf("decoded_unresolved %u\n", unresolved);
    /* Encode back only the field that changed. Other bytes stay as loaded. */
    for (HostRecord *r = head; r; r = r->next) {
        uint32_t word = tgt_u32(m, r->address + 4);
        tgt_put32(m, r->address + 4, (word & 0xFFFF0000u) | (uint16_t)r->wait);
    }
    printf("encoded_fnv %08X\n", fnv(m->bytes, m->size));
}

static void streams(TargetImage *m) {
    const uint8_t *p = m->bytes + STREAM;
    for (int i = 0; i < 4; i++) {
        uint32_t a = tgt_u32(m, m->base + STREAM + 4 * i), b = be32_memcpy(p + 4 * i);
        printf("stream %d %08X %d\n", i, a, a == b);
    }
#ifdef NAIVE_STREAM
    /* Production stream code reads words through casts like this. */
    printf("naive_stream %08X\n", *(const uint32_t *)(const void *)p);
#endif
    uint16_t host_lane;
    memcpy(&host_lane, p + 2, 2);
    uint32_t word = tgt_u32(m, m->base + STREAM);
    printf("lane_target %d\nlane_host %d\n", tgt_u16(m, m->base + STREAM + 2) == (word & 0xFFFF),
           host_lane == (word & 0xFFFF));
}

static void bitfields(TargetImage *m) {
    TargetAddr first = tgt_u32(m, m->base + HEAD);
    uint32_t word = tgt_u32(m, first + 20);
    TargetFlags overlay;
    memcpy(&overlay, &word, sizeof overlay);
    unsigned mode = word >> 28, count = word >> 16 & 0xFFF, id = word & 0xFFFF;
    printf("flags %u %u %u\n", mode, count, id);
    printf("bitfield_overlay_matches %d\n", overlay.mode == mode && overlay.count == count && overlay.id == id);
}

static void shifts(void) {
    static const uint32_t amounts[] = {0, 5, 31, 32, 33, 37};
    for (size_t i = 0; i < sizeof amounts / sizeof *amounts; i++) {
        volatile uint32_t n = amounts[i];
        printf("shift %u %08X %d\n", n, tgt_sllv(0x12345679u, n), tgt_srav(-0x12345, n));
#ifdef NAIVE_SHIFT
        printf("naive_shift %u %08X\n", n, 0x12345679u << n);
#endif
    }
}

int main(int argc, char **argv) {
    if (argc != 2)
        return 2;
    FILE *f = fopen(argv[1], "rb");
    static uint8_t bytes[0x400];
    if (!f || fread(bytes, 1, sizeof bytes, f) != sizeof bytes)
        return 2;
    fclose(f);
    TargetImage m = {bytes, sizeof bytes, 0x80100000u, 0, 0};
    printf("host_pointer_bits %zu\n", sizeof(void *) * 8);
    explicit_model(&m);
    native_overlay(&m);
    m.faults = 0;
    m.last_fault = 0;
    decoded(&m);
    streams(&m);
    bitfields(&m);
    shifts();
    return 0;
}
