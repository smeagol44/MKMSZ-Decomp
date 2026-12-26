#include <byward/machine.h>
#include <stdlib.h>

/* The two direct segments alias the same 29-bit space. Only live bytes
 * have backing. A hole is implicit between the end and the next base. */
#define END_ADDRESS UINT32_C(0xa0000000)
#define FIRST_ADDRESS (UINT32_C(0x80000000) + RAM_SIZE)

static Region *insert(Region **link, uint32_t base, uint32_t size)
{
    Region *r = calloc(1, sizeof *r);
    if (!r) return NULL;
    r->bytes = calloc(1, size);
    if (!r->bytes) {
        free(r);
        return NULL;
    }
    r->base = base;
    r->size = size;
    r->next = *link;
    *link = r;
    return r;
}

Region *region_new(Regions *set, uint32_t size)
{
    if (!size) return NULL;
    uint32_t base = FIRST_ADDRESS;
    Region **link = &set->first;
    while (*link) {
        Region *r = *link;
        if (size <= r->base - base) break;
        base = (r->base + r->size + 4095u) & ~4095u;
        link = &r->next;
    }
    const uint32_t end = *link ? (*link)->base : END_ADDRESS;
    return size <= end - base ? insert(link, base, size) : NULL;
}

Region *region_stacks(Regions *set, uint32_t size)
{
    if (size > UINT32_MAX / 2 || (size & 15)) return NULL;
    Region *r = region_new(set, 2 * size);
    if (r) r->aside = size;
    return r;
}

bool region_resize(Region *r, uint32_t size)
{
    const uint32_t end = r->next ? r->next->base : END_ADDRESS;
    if (r->aside || !size || size > end - r->base) return false;
    if (size == r->size) return true;
    uint8_t *p = realloc(r->bytes, size);
    if (!p) return false;
    if (size > r->size) memset(p + r->size, 0, size - r->size);
    free(r->expected);
    r->expected = NULL;
    r->bytes = p;
    r->size = size;
    return true;
}

bool region_remove(Regions *set, Region *r)
{
    Region **link = &set->first;
    while (*link && *link != r) link = &(*link)->next;
    if (!*link) return false;
    *link = r->next;
    free(r->expected);
    free(r->bytes);
    free(r);
    return true;
}

void regions_clear(Regions *set)
{
    while (set->first) region_remove(set, set->first);
}

Region *region_find(const Regions *set, uint32_t address)
{
    for (Region *r = set->first; r && address >= r->base; r = r->next)
        if (address - r->base < r->size) return r;
    return NULL;
}

bool regions_copy(Regions *to, const Regions *from)
{
    if (to == from) return true;
    Region *a = to->first, *b = from->first;
    while (a && b && a->base == b->base && a->size == b->size && a->aside == b->aside) {
        a = a->next;
        b = b->next;
    }
    if (a || b) {
        Regions fresh = {0};
        Region **link = &fresh.first;
        for (b = from->first; b; b = b->next) {
            a = insert(link, b->base, b->size);
            if (!a) {
                regions_clear(&fresh);
                return false;
            }
            a->aside = b->aside;
            link = &a->next;
        }
        regions_clear(to);
        *to = fresh;
    }
    for (a = to->first, b = from->first; a; a = a->next, b = b->next)
        memcpy(a->bytes, b->bytes, a->size);
    return true;
}

uint8_t *machine_data(Machine *s, Word address, Word n)
{
    const Word cached = (address & 0x1fffffffu) | 0x80000000u;
    Region *r = region_find(&s->regions, cached);
    if ((address >= 0x20000000u && address < 0x80000000u) || address >= 0xc0000000u ||
        !r || n > r->size - (cached - r->base)) {
        machine_fail(s, "address", address);
        return NULL;
    }
    return r->bytes + (cached - r->base);
}
