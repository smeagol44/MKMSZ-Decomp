#include "catalog.h"
#include <byward/sha256.h>
#include <string.h>

static bool valid_size(const Catalog *c)
{
    return c && (c->count == 85 || c->count == 92);
}

bool catalog_valid(const Catalog *c, Policy policy)
{
    if (!valid_size(c) || policy.required_powers > 9) return false;
    unsigned powers = 0;
    uint32_t tokens = 0, needed = policy.required_tokens;
    for (unsigned i = 0; i < c->count; ++i) {
        Item item = c->items[i];
        powers += item.power;
        tokens |= item.grants;
        needed |= c->requires_tokens[i];
        for (unsigned j = 0; j < i; ++j)
            if (item.id == c->items[j].id &&
                (item.grants != c->items[j].grants || item.power != c->items[j].power))
                return false;
    }
    return !(needed & ~tokens) && powers == (policy.powers_as_pickups ? 9u : 0u) &&
           policy.required_powers <= powers;
}

static bool valid_seed(const char *s)
{
    return s && strlen(s) == 16 && strspn(s, "0123456789ABCDEF") == 16;
}

static void be32(uint8_t *b, uint32_t n)
{
    for (unsigned i = 0; i < 4; ++i) b[i] = (uint8_t)(n >> (24 - i*8));
}

static void shuffle(unsigned count, const char *seed, uint32_t attempt, uint16_t *order)
{
    static const char domain[] = "MKMSZR:PICKUPS:GLOBAL:V";
    Sha base;
    sha_init(&base);
    sha_add(&base, (const uint8_t *)domain, sizeof domain - 1);
    sha_add(&base, (const uint8_t *)(count == 85 ? "2" : "3"), 2);
    sha_add(&base, (const uint8_t *)seed, 17);
    for (unsigned i = 0; i < count; i++) order[i] = (uint16_t)i;
    for (unsigned i = count - 1; i; --i) {
        Sha s = base;
        uint8_t pair[8], digest[32];
        be32(pair, attempt);
        be32(pair+4, count-1-i);
        sha_add(&s, pair, 8);
        sha_end(&s, digest);
        uint64_t n = 0;
        for (int b = 0; b < 8; ++b) n = (n << 8) | digest[b];
        unsigned j = (unsigned)(n % (i+1));
        uint16_t temp = order[i];
        order[i] = order[j];
        order[j] = temp;
    }
}

bool solve(const Catalog *c, const uint16_t *index, Reach *out)
{
    if (!valid_size(c) || !index || !out) return false;
    bool used[MAX_CHECKS] = {false};
    for (unsigned i = 0; i < c->count; ++i) {
        if (index[i] >= c->count || used[index[i]]) return false;
        used[index[i]] = true;
    }
    Reach r = {0};
    for (;;) {
        // All destinations in a sphere see the same starting inventory.
        uint32_t have = r.tokens;
        unsigned before = r.reached;
        for (unsigned i = 0; i < c->count; ++i) {
            if (r.sphere[i] || (c->requires_tokens[i] & ~have)) continue;
            Item item = c->items[index[i]];
            r.sphere[i] = (uint8_t)(r.passes+1);
            ++r.reached;
            r.tokens |= item.grants;
            r.powers += item.power;
        }
        if (before == r.reached) break;
        ++r.passes;
    }
    *out = r;
    return true;
}

static bool accepted(const Catalog *c, Policy policy, const Reach *r)
{
    return (!policy.all || r->reached == c->count) &&
           (policy.required_tokens & ~r->tokens) == 0 && r->powers >= policy.required_powers;
}

bool generate(const Catalog *c, Policy policy, const char *seed, uint32_t limit, Placement *out)
{
    if (!out || !valid_seed(seed) || !catalog_valid(c, policy)) return false;
    Placement p = {0};
    for (p.attempt = 0; p.attempt < limit; ++p.attempt) {
        shuffle(c->count, seed, p.attempt, p.index);
        if (solve(c, p.index, &p.result) && accepted(c, policy, &p.result)) {
            *out = p;
            return true;
        }
    }
    return false;
}

static void be16(uint8_t *b, uint16_t n)
{
    b[0] = (uint8_t)(n >> 8);
    b[1] = (uint8_t)n;
}

size_t encode_table(const Catalog *c, Policy policy, const char *seed, const Placement *p,
                    uint8_t *b, size_t capacity, uint8_t digest[32])
{
    Reach r;
    if (!b || !digest || !p || !valid_seed(seed) || !catalog_valid(c, policy) ||
        capacity < 34u + 15u*c->count || !solve(c, p->index, &r) || !accepted(c, policy, &r))
        return 0;
    uint16_t order[MAX_CHECKS];
    shuffle(c->count, seed, p->attempt, order);
    if (memcmp(order, p->index, c->count * sizeof *order)) return 0;
    memcpy(b, "AZP1", 4);
    b[4] = c->count == 85 ? 2 : 3;
    b[5] = (uint8_t)(policy.all | (policy.powers_as_pickups << 1));
    b[6] = policy.required_powers;
    b[7] = 0;
    be32(b+8, policy.required_tokens);
    be32(b+12, p->attempt);
    memcpy(b+16, seed, 16);
    be16(b+32, c->count);
    uint32_t pos = 34;
    for (uint16_t i = 0; i < c->count; ++i, pos += 15) {
        Item item = c->items[order[i]];
        be16(b+pos, i);
        be32(b+pos+2, c->requires_tokens[i]);
        be16(b+pos+6, order[i]);
        be16(b+pos+8, item.id);
        be32(b+pos+10, item.grants);
        b[pos+14] = item.power;
    }
    Sha s;
    sha_init(&s);
    sha_add(&s, b, pos);
    sha_end(&s, digest);
    return pos;
}

bool collect(Run *run, const Catalog *c, const Placement *p, unsigned location,
             Grant grant, void *context)
{
    if (!run || !valid_size(c) || !p || !grant || location >= c->count ||
        p->index[location] >= c->count || (c->requires_tokens[location] & ~run->tokens))
        return false;
    uint8_t *bits = run->collected + location/8;
    uint8_t mask = (uint8_t)(1u << (location%8));
    Item item = c->items[p->index[location]];
    if ((*bits & mask) || !grant(context, item.id)) return false;
    *bits |= mask;
    run->tokens |= item.grants;
    run->powers += item.power;
    return true;
}
