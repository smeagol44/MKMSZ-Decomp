#ifndef BYWARD_REGIONS_H
#define BYWARD_REGIONS_H
/* Private, writable data beyond the machine's instruction window. A stable
 * address is valid until removal. Only the owner may change the layout, at
 * a quiescent boundary with no outstanding views or comparison in progress.
 * Views can move on resize. Never persist a descriptor or host pointer. */
#include <stdbool.h>
#include <stdint.h>

typedef struct Region {
    uint32_t base, size; /* cached guest address and exact accessible length */
    uint32_t aside; /* for stack regions, offset to the parallel native locals */
    uint8_t *bytes;
    struct Region *next;
    uint16_t *expected; /* private to strict comparison, lazy */
} Region;

typedef struct {
    Region *first; /* ascending addresses, initially empty */
} Regions;

/* Lowest fitting page-aligned gap. No padding is accessible. On failure
 * leave the original set intact. Growth and reuse zero the new bytes. */
Region *region_new(Regions *set, uint32_t size);
/* The first half holds guest records and stacks. The same offset in
 * the second holds native spills. Fixed until release, like live frames. */
Region *region_stacks(Regions *set, uint32_t size);
bool region_resize(Region *region, uint32_t size);
bool region_remove(Regions *set, Region *region);
void regions_clear(Regions *set);
/* Exact independent copy of topology and data. Reuse matching storage. */
bool regions_copy(Regions *to, const Regions *from);
/* Lookup uses the canonical cached address, including for comparison. */
Region *region_find(const Regions *set, uint32_t address);
#endif
