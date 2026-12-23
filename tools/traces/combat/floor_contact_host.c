/* Host side of trace_floor_contact.py: one 32-bit process, many cases.
 *
 * The production source runs unchanged on records at their N64 addresses.
 * Python supplies every byte already in host order. Each case is
 *
 *   4 argument words, a count, count * 7 service words, the regions
 *
 * and each answer is the result, the number of services used, whether each
 * service saw the recorded arguments, then the regions. A service entry is
 * its number, three argument words and three result words. */
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>

#include "floor_contact_layout.h"               /* REGIONS, generated */

extern int actor_resolve_floor_contact(void *, void *, void *, int);

static const struct { unsigned address, size; } regions[] = REGIONS;
#define REGION_COUNT (sizeof(regions) / sizeof(regions[0]))

static unsigned script[64][7], total, used, agreed;

static unsigned *service(unsigned number, unsigned a, unsigned b, unsigned c)
{
    static unsigned none[7];
    unsigned *entry = used < total ? script[used] : none;

    agreed &= used < total && entry[0] == number && entry[1] == a && entry[2] == b && entry[3] == c;
    used++;
    return entry + 4;
}

int sqrt_unsigned_via_float(unsigned value) { return (int)service(0, value, 0, 0)[0]; }

void vector_normalize_q12_word(int *in, int *out)
{
    unsigned *result = service(1, in[0], in[1], in[2]);

    if (!in[0] && !in[1] && !in[2]) return;     /* stock leaves the output unwritten */
    out[0] = result[0];
    out[1] = result[1];
    out[2] = result[2];
}

signed char sfx_pan_from_view(void) { return (signed char)service(2, 0, 0, 0)[0]; }
void sfx_play_panned(int slot, int arg, int value) { service(3, slot, arg, value); }
void install_action(void *controller, void (*entry)(void)) { service(4, (unsigned)controller, (unsigned)entry, 0); }

static void need(size_t got, size_t want) { if (got != want) exit(3); }

int main(void)
{
    unsigned head[5], answer[3], i;

    if (mmap((void *)0x80000000u, 0x800000, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) != (void *)0x80000000u)
        return 2;
    while (fread(head, 4, 5, stdin) == 5) {
        total = head[4];
        if (total > 64) return 3;
        need(fread(script, 28, total, stdin), total);
        for (i = 0; i < REGION_COUNT; i++)
            need(fread((void *)regions[i].address, 1, regions[i].size, stdin), regions[i].size);
        used = 0;
        agreed = 1;
        answer[0] = actor_resolve_floor_contact((void *)head[0], (void *)head[1], (void *)head[2], (int)head[3]);
        answer[1] = used;
        answer[2] = agreed;
        fwrite(answer, 4, 3, stdout);
        for (i = 0; i < REGION_COUNT; i++)
            fwrite((void *)regions[i].address, 1, regions[i].size, stdout);
    }
    return 0;
}
