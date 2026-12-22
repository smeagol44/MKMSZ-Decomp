#ifndef AURORA_CATALOG_H
#define AURORA_CATALOG_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { MAX_CHECKS = 92, TABLE_CAPACITY = 34 + 15 * MAX_CHECKS };
typedef struct { uint16_t id; uint32_t grants; bool power; } Item;
typedef struct {
    uint16_t count;                    /* ordered locations and item copies */
    uint32_t requires_tokens[MAX_CHECKS];
    Item items[MAX_CHECKS];
} Catalog;
typedef struct {
    uint32_t required_tokens;
    uint8_t required_powers;
    bool all, powers_as_pickups;
} Policy;
typedef struct {
    uint8_t sphere[MAX_CHECKS];        /* zero means unreachable */
    uint32_t tokens;
    unsigned powers, passes, reached;
} Reach;
typedef struct {
    uint32_t attempt;
    uint16_t index[MAX_CHECKS];        /* location -> item copy */
    Reach result;
} Placement;

bool catalog_valid(const Catalog *c, Policy policy);
bool solve(const Catalog *c, const uint16_t *index, Reach *out);
bool generate(const Catalog *c, Policy policy, const char *seed, uint32_t limit, Placement *out);
size_t encode_table(const Catalog *c, Policy policy, const char *seed, const Placement *p,
                    uint8_t *bytes, size_t capacity, uint8_t digest[32]);

typedef struct {
    uint8_t collected[(MAX_CHECKS+7)/8];
    uint32_t tokens, xp;
    unsigned powers;
} Run;
typedef bool (*Grant)(void *context, uint16_t item);
bool collect(Run *run, const Catalog *c, const Placement *p, unsigned location,
             Grant grant, void *context);
#endif
