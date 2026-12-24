#include "catalog.h"
#include <stdio.h>
#include <string.h>
#include <inttypes.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s\n", __LINE__, #x); return 1; } } while (0)
static bool award(void *context, uint16_t id)
{
    int *room = context;
    if (!*room) return false;
    *room = -(int)id;
    return true;
}

int main(void)
{
    /* Test transport only. The library itself never opens a file. */
    Catalog c = {0};
    unsigned count, flags, required;
    uint32_t tokens;
    char seed[17];
    CHECK(scanf("%u%u%u%" SCNu32 "%16s", &count, &flags, &required, &tokens, seed) == 5);
    CHECK(count <= MAX_CHECKS && required <= 9 && flags < 4);
    c.count = (uint16_t)count;
    Policy policy = {tokens, (uint8_t)required, (flags & 1) != 0, (flags & 2) != 0};
    for (unsigned i = 0; i < count; ++i) {
        unsigned power;
        CHECK(scanf("%" SCNu32 "%" SCNu16 "%" SCNu32 "%u", &c.requires_tokens[i],
                    &c.items[i].id, &c.items[i].grants, &power) == 4 && power <= 1);
        c.items[i].power = power != 0;
    }
    Placement p;
    CHECK(catalog_valid(&c, policy));
    CHECK(!generate(&c, policy, "wrong", 1, &p));
    CHECK(generate(&c, policy, seed, 10000, &p));
    Placement scratch;
    CHECK(!generate(&c, policy, seed, p.attempt, &scratch));
    uint8_t bytes[TABLE_CAPACITY], digest[32];
    CHECK(!encode_table(&c, policy, seed, &p, bytes, 1, digest));
    CHECK(encode_table(&c, policy, seed, &p, bytes, sizeof bytes, digest) == 34 + 15*count);
    for (unsigned i = 0; i < 32; ++i) printf("%02x", (unsigned)digest[i]);
    printf(" %" PRIu32 " %u %u %u %" PRIu32 "\n", p.attempt, p.result.passes,
           p.result.reached, p.result.powers, p.result.tokens);
    for (unsigned i = 0; i < count; ++i) printf("%u ", (unsigned)p.index[i]);
    puts("");

    Run run = {0};
    int space = 0;
    unsigned loc = 0;
    while (loc < count && c.requires_tokens[loc]) ++loc;
    CHECK(loc < count && !collect(&run, &c, &p, loc, award, &space));
    CHECK(!run.collected[loc/8] && !run.powers && !run.tokens);
    space = 1;
    CHECK(collect(&run, &c, &p, loc, award, &space));
    CHECK(space == -(int)c.items[p.index[loc]].id);
    CHECK(!collect(&run, &c, &p, loc, award, &space));
    CHECK(!collect(&run, &c, &p, count, award, &space));
    ++p.attempt;
    CHECK(!encode_table(&c, policy, seed, &p, bytes, sizeof bytes, digest));
    p.index[0] = p.index[1];
    CHECK(!solve(&c, p.index, &p.result));
    p.index[0] = c.count;
    CHECK(!solve(&c, p.index, &p.result));
    c.count = MAX_CHECKS+1;
    CHECK(!catalog_valid(&c, policy));
    return 0;
}
