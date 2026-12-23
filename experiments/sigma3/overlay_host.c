/* Run one overlay process on a 32-bit little-endian host.
 *
 * tools/overlay_host.py generates the stub table, links every N64 data
 * symbol at its own address and supplies the memory image. This file holds
 * the parts that do not depend on the stage. It models the resident
 * services named in the stub table, nothing else. Not a port. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "overlay_host.h"

#define BASE 0x80000000u
#define SIZE 0x00800000u
#define CURRENT (*(unsigned *)CURRENT_ADDRESS)
#define WORD(a) (*(unsigned *)(a))

typedef struct { unsigned address, size, last; } Watch;
typedef struct { unsigned tick, address, size, value; } Poke;
static Watch *watches;
static Poke *pokes;
static unsigned watch_count, poke_count, limit, tick, next_poke;
static unsigned rng = 1, clones, arena = ARENA_BASE;
static unsigned char *before;
static unsigned saved[8], stack_byte;

/* Machine state that the N64 process inherits. Each capture asks once. */
unsigned overlay_host_register(int i) { return saved[i]; }
void overlay_host_stack(void *p, unsigned size) { memset(p, stack_byte, size); }

static unsigned load(unsigned address, unsigned size)
{
    return size == 4 ? *(unsigned *)address : size == 2 ? *(unsigned short *)address : *(unsigned char *)address;
}

static void store(unsigned address, unsigned size, unsigned value)
{
    if (size == 4) *(unsigned *)address = value;
    else if (size == 2) *(unsigned short *)address = value;
    else *(unsigned char *)address = value;
}

/* Host code moves. Report the N64 entry that the pointer stands for. */
static unsigned guest(unsigned value)
{
    int i;
    for (i = 0; i < FUNCTION_COUNT; i++)
        if ((unsigned)functions[i].host == value) return functions[i].address;
    return value;
}

static void report(void)
{
    unsigned i;
    for (i = 0; i < watch_count; i++) {
        unsigned value = load(watches[i].address, watches[i].size);
        if (value != watches[i].last) {
            printf("w %08X %u %X\n", watches[i].address, watches[i].size, guest(value));
            watches[i].last = value;
        }
    }
}

static void finish(const char *why)
{
    unsigned i;
    report();
    puts(why);
    for (i = 0; i < watch_count; i++) memset(before + watches[i].address - BASE, 0, watches[i].size);
    for (i = 0; i < watch_count; i++) memset((char *)watches[i].address, 0, watches[i].size);
    for (i = 0; i < SIZE; i++)
        if (((unsigned char *)BASE)[i] != before[i]) printf("stray %08X\n", BASE + i);
    fflush(stdout);
    exit(0);
}

static void apply(void)
{
    for (; next_poke < poke_count && pokes[next_poke].tick == tick; next_poke++) {
        Poke *p = &pokes[next_poke];
        unsigned i;
        store(p->address, p->size, p->value);
        store((unsigned)before + p->address - BASE, p->size, p->value);
        for (i = 0; i < watch_count; i++)
            if (watches[i].address < p->address + p->size && p->address < watches[i].address + watches[i].size)
                watches[i].last = load(watches[i].address, watches[i].size);
    }
}

static unsigned draw(unsigned bound)
{
    rng = rng * 1103515245u + 12345u;
    return bound ? (rng >> 16 & 0x7FFF) % bound : 0;
}

int overlay_host_call(int id, unsigned a, unsigned b, unsigned c, unsigned d, unsigned e, unsigned f)
{
    unsigned v[6], i;
    const Service *s = &services[id];
    v[0] = a; v[1] = b; v[2] = c; v[3] = d; v[4] = e; v[5] = f;
    printf("c %08X", s->address);
    for (i = 0; s->shape[i]; i++) {
        unsigned value = v[i];
        if (s->shape[i] == 'h') value &= 0xFFFF;
        if (s->shape[i] == 'p') continue; /* caller's stack */
        printf(" %X", guest(value));
    }
    switch (s->kind) {
    case WAIT:
        printf("\n");
        report();
        if (++tick >= limit) finish("limit");
        apply();
        return 0;
    case EXIT:
        printf("\n");
        finish("exit");
    case RANDOM: printf("\n"); return draw(a);
    case SPREAD: printf("\n"); return (int)draw(2 * a + 1) - (int)a;
    case PAN: printf("\n"); return (int)a >> 4 & 127;
    case TOP: printf("\n"); return WORD(a + 0x30) - 0x6000;
    case BOTTOM: printf("\n"); return WORD(a + 0x30) + 0x100;
    case LEFT: printf("\n"); return WORD(a + 0x2C) - 0x1400;
    case RIGHT: printf("\n"); return WORD(a + 0x2C) + 0x1400;
    case CELL: printf("\n"); return WORD(s->argument);
    case ARENA: printf("\n"); arena += 0x4000; return arena - 0x4000;
    case CONSTANT: printf("\n"); return s->argument;
    case PLAY: /* flags, level and pan of the caller's record */
        printf("\n");
        WORD(d) = 11;
        ((unsigned char *)d)[4] = 100;
        ((unsigned char *)d)[5] = c;
        return 0;
    case UPDATE:
        printf(" : %X %X %X\n", WORD(b), ((unsigned char *)b)[4], ((unsigned char *)b)[5]);
        return 0;
    case DAMAGE: {
        unsigned short health = *(unsigned short *)(a + 0x654), amount = *(unsigned short *)b;
        printf(" : %X\n", amount);
        health = health > amount ? health - amount : 0;
        *(unsigned short *)(a + 0x654) = health;
        return health ? 0 : 0x8000;
    }
    case CLONE:
        for (i = 0; i < 10; i++) printf(" %X", guest(WORD(CURRENT + 0x6F4 + 4 * i)));
        printf("\n");
        return CLONE_BASE + 0x800 * clones++;
    }
    printf("\n");
    return 0;
}

static void *slurp(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    void *data;
    if (!f) exit(3);
    fseek(f, 0, SEEK_END); *size = ftell(f); rewind(f);
    data = malloc(*size + 1);
    if (fread(data, 1, *size, f) != *size) exit(3);
    fclose(f);
    return data;
}

int main(int argc, char **argv)
{
    size_t size;
    unsigned *header, i;
    void *image;
    if (argc != 3) return 2;
    if (mmap((void *)BASE, SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0)
        != (void *)BASE) return 3;
    image = slurp(argv[1], &size);
    if (size != SIZE) return 3;
    memcpy((void *)BASE, image, SIZE);
    /* entry, tick limit, watch count, poke count, s0 to s7, stack byte,
     * watches (address, size), pokes */
    header = slurp(argv[2], &size);
    limit = header[1]; watch_count = header[2]; poke_count = header[3];
    memcpy(saved, header + 4, sizeof(saved));
    stack_byte = header[12];
    watches = malloc((watch_count + 1) * sizeof(*watches));
    for (i = 0; i < watch_count; i++) {
        watches[i].address = header[13 + 2 * i];
        watches[i].size = header[14 + 2 * i];
        watches[i].last = load(watches[i].address, watches[i].size);
    }
    pokes = (Poke *)(header + 13 + 2 * watch_count);
    before = image;
    apply();
    for (i = 0; i < FUNCTION_COUNT; i++)
        if (functions[i].address == header[0]) {
            functions[i].host();
            finish("return");
        }
    return 4;
}
