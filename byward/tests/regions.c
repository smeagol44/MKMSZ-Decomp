#include <byward/context.h>
#include <byward/lift.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d: %s\n", __LINE__, #x); return 1; } } while (0)

static bool rejects(Machine *s, Word at, Word n)
{
    if (setjmp(s->trap)) return strstr(s->error, "address") != NULL;
    span(s, at, n);
    return false;
}

static bool data_only(Machine *s, Word at)
{
    if (setjmp(s->trap)) return strstr(s->error, "instruction address") != NULL;
    s->budget = 2;
    execute(s, at);
    return false;
}

/* Each suspended stack retains its own record and counter across growth
 * of the index. No assumed ordering of host allocations. */
enum { ENTRY = 0x2000, DRIVER = 0x3000, WORKERS = 160 };
static bool service(Machine *s, Word pc)
{
    if (pc != 0x80000000u + ENTRY) return false;
    Word self = s->cpu.r[4];
    for (Word count = 1;; ++count) {
        put32(s, self + 48, count);
        context_switch(s, 0x80000000u + DRIVER, self);
    }
}

static int pressure(Machine *s)
{
    if (!context_available()) return 0;
    Region *records = region_stacks(&s->regions, 64 * WORKERS);
    CHECK(records && !region_resize(records, 32));
    CHECK(lift_aside(s, records->base + 32) == records->base + WORKERS * 64 + 32);
    s->hooks[ENTRY / 4] = 1;
    s->budget = 10000;
    for (Word i = 0; i < WORKERS; ++i) {
        Word at = records->base + 64 * i;
        put32(s, at, 0x80000000u + ENTRY);
        context_switch(s, at, 0x80000000u + DRIVER);
        CHECK(word_at(s, at + 48) == 1);
    }
    for (Word i = WORKERS; i-- > 0;) {
        Word at = records->base + 64 * i;
        context_switch(s, at, 0x80000000u + DRIVER);
        CHECK(word_at(s, at + 48) == 2);
    }
    CHECK(context_stats(s).stacks == WORKERS && context_stats(s).started == WORKERS);
    return 0;
}

int main(void)
{
    const MachineHost host = {.service = service};
    Machine *s = calloc(1, sizeof *s);
    CHECK(s && machine_open(s, &host, NULL, 0));
    if (setjmp(s->trap)) return fprintf(stderr, "%s\n", s->error), 1;
    Regions *m = &s->regions, saved = {0};
    CHECK(!region_new(m, 0) && !region_new(m, UINT32_MAX));
    Region *a = region_new(m, 4096), *b = region_new(m, 12 << 20);
    CHECK(a && b && b->base == a->base + 4096 && !b->expected && !s->lift.expected);
    Word first = a->base, last = b->base + b->size - 4;
    put32(s, first, 0x12345678);
    put32(s, last, 0xaabbccdd);
    CHECK(byte_at(s, first & 0x1fffffffu) == 0x12 && half_at(s, first | 0x20000000u) == 0x1234);
    CHECK(word_at(s, last | 0x20000000u) == 0xaabbccdd);
    CHECK(rejects(s, first - 1, 2) && rejects(s, b->base - 1, 2) && rejects(s, first, UINT32_MAX));
    CHECK(rejects(s, last + 4, 1) && rejects(s, first | 0x40000000u, 1) && rejects(s, first - 0x40000000u, 1));
    CHECK(rejects(s, 0x40000000u, 1) && data_only(s, first));
    CHECK(!region_resize(a, 0) && !region_resize(a, 4097) && !region_resize(b, UINT32_MAX));
    CHECK(word_at(s, first) == 0x12345678 && regions_copy(&saved, m));
    CHECK(!region_remove(&saved, a) && region_remove(m, a) && rejects(s, first, 1));
    CHECK(region_resize(b, 4) && rejects(s, last, 1) && region_resize(b, 12 << 20) && !word_at(s, last));
    for (int i = 0; i < 2000; ++i) {
        a = region_new(m, 3 + (unsigned)i);
        CHECK(a && a->base == first && !byte_at(s, first));
        put8(s, first, 255);
        CHECK(region_remove(m, a));
    }
    CHECK(regions_copy(m, &saved) && word_at(s, last) == 0xaabbccdd);
    put32(s, first, 0);
    CHECK(regions_copy(m, &saved) && word_at(s, first) == 0x12345678);
    regions_clear(&saved);
    CHECK(regions_copy(m, &saved) && !m->first);
    CHECK(!region_stacks(m, 3) && !region_stacks(m, 0x80000000u));
    CHECK(!pressure(s));
    CHECK(regions_copy(&saved, m));
    if (m->first) CHECK(saved.first->aside == m->first->aside);
    regions_clear(&saved);
    machine_close(s);
    free(s);
    return 0;
}
