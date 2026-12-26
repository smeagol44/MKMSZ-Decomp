#ifndef BYWARD_MACHINE_H
#define BYWARD_MACHINE_H
/* The guest machine: registers, big-endian memory and the interpreter.
 *
 * A game embeds a Machine at the start of its own state and describes itself
 * with a MachineHost. Guest addresses stay what they were on the console, so
 * recovered C, original instructions, saved data and outside tools all name
 * the same byte by the same address. One host thread runs a machine at a
 * time. Two machines share nothing, which is what paired runs rely on. */
#include <byward/regions.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint32_t Word;
typedef int32_t Signed;
/* 8 MiB of core memory. Data regions have separate backing. A call that the host makes returns to RETURN_PC, an offset
 * where no game code lies. */
enum { RAM_SIZE = 8 << 20, RETURN_PC = 0x7ff000 };
typedef struct {
    Word r[32], f[32], hi, lo, condition;
} Registers;
typedef struct Machine Machine;
typedef struct Contexts Contexts;
typedef struct LiftModule LiftModule;

/* Hook values, one per instruction word. Those from 1 to 251 belong to the
 * game: a service at this PC, told apart as the game likes. CONTEXT_HOOK marks
 * the switch routines of MachineMap. BOUNDARY_HOOK covers whole ranges of
 * functions with a service that is consulted at every PC but replaces only
 * complete calls. OBSERVE_HOOK is for tests. LIFT_HOOK is recovered C. */
enum { CONTEXT_HOOK = 252, OBSERVE_HOOK = 253, BOUNDARY_HOOK = 254, LIFT_HOOK = 255 };

/* Whether execution ends at a hooked PC, before any service there.
 * MACHINE_STOP returns to whoever called execute(). MACHINE_LEAVE also ends
 * the step when it is reached below recovered C (Machine.leave). */
typedef enum { MACHINE_RUN, MACHINE_STOP, MACHINE_LEAVE } MachineStop;

/* Where a game keeps its threads and stacks. Offsets in RAM. */
typedef struct {
    /* The assembly that saves, resumes, switches and restarts a thread. */
    Word save, resume, change, restart;
    /* Thread records with their stacks, and how far above its record a
     * thread's stack ends. */
    Word threads, threads_end, stack_size;
    /* From here to the end of RAM: stacks that the host runs calls on. */
    Word host_stacks;
    /* Memory that the game never touches. Native frames keep locals there that
     * the original keeps in registers, each frame at its own distance: this
     * far above the thread records and this far below the host's stacks. */
    Word threads_aside, host_aside;
    /* The end of a private stack for machine_call_aside. */
    Word side_stack;
} MachineMap;

typedef struct {
    MachineMap map;
    MachineStop (*stops)(Machine *s, Word pc); /* optional */
    /* A service at a hooked PC. False leaves the call to the game's code. */
    bool (*service)(Machine *s, Word pc);
    /* Whether a game hook applies in this bank (0: always loaded), so that no
     * recovered function may take its place. NULL: every hook does. */
    bool (*claims)(unsigned hook, unsigned bank);
    /* Whether the machine holds other instructions at [start, end) of this
     * bank than the ones recovered C stands for, because the game loads code
     * of its own there. Such a function stays with the interpreter. NULL:
     * none does. */
    bool (*replaced)(Machine *s, Word start, Word end, unsigned bank);
    const LiftModule *lifted; /* recovered C from byward/lift, or NULL */
} MachineHost;

/* Recovered C (byward/lift.h). The journal exists only while a call is
 * compared with the interpreter. */
typedef struct {
    Word addr;
    uint8_t old;
} LiftWrite;
typedef struct {
    const LiftModule *module;
    uint8_t *live;
    unsigned long long *calls, *verified;
    LiftWrite *journal;
    uint16_t *expected;
    size_t journal_len, journal_cap;
    bool journal_on, verify, strict, stop, shadow, mute, interpret, original;
    /* Only for the layout tools: also run functions natively whose
     * registers and frame nothing vouches for. */
    bool every;
    /* What the original instructions do, found on first use (1 no, 2 yes):
     * per function and depth, write a leftover word of the thread (3: only by
     * saving registers); per function, change a saved register. */
    uint8_t *reach, *keeps;
    unsigned long long *used; /* per leftover: reads that nothing had assigned */
    unsigned long long *declined; /* per function: times the interpreter had to run it */
    void *snapshots; /* of the game's host state */
    jmp_buf retreat;
    Word min_sp, side_sp;
    Word saved[4]; /* thread records that the compared call saved */
    unsigned saves;
    unsigned long long compared, mismatches, switched;
    uint32_t effect_hash, effects;
    char first_mismatch[192], leftover[8][64];
    unsigned long long leftovers;
    /* Test access to leftover reads: change `n` words in place. */
    void (*incoming)(void *context, unsigned index, Word *words, unsigned n);
    void (*observe)(void *context, Machine *s, Word pc);
    void *incoming_context;
    bool asked; /* the next service request will be repeated if declined */
} LiftState;

struct Machine {
    Registers cpu;
    const MachineHost *host;
    uint8_t *ram;
    Regions regions;
    uint8_t hooks[RAM_SIZE / 4];
    /* The code that an overlay area holds now, by the game's own number. */
    Word bank;
    /* What the game keeps outside guest memory and guest code can change.
     * Comparison puts it back and compares it like memory, so it holds no
     * pointers that a call can change. */
    void *state;
    size_t state_size;
    Word budget, pc; /* instructions left in this step */
    unsigned step;   /* for messages: the step that runs, from 1 */
    jmp_buf trap;    /* where errors and exits end the step (context_leave) */
    /* Set before a jump to trap that ends the step without an error. */
    Word leave;
    char error[144];
    Contexts *contexts;
    bool threads; /* guest threads run on host stacks */
    /* A guest thread runs, and its stack ends here. */
    bool process;
    Word process_end;
    bool side; /* inside machine_call_aside */
    LiftState lift;
};

/* The machine must be zeroed. False: out of memory. */
bool machine_open(Machine *s, const MachineHost *host, void *state, size_t state_size);
void machine_close(Machine *s);
/* End the step with an error. Never returns. */
void machine_fail(Machine *s, const char *reason, Word detail);

/* Run from `start` until a stop, whose offset is returned, or until the call
 * returns, which gives RETURN_PC. */
Word execute(Machine *s, Word start);
/* The same for a call that returns to `stop` in its caller's frame. */
Word execute_until(Machine *s, Word start, Word stop);
/* Everything that can happen at a hooked PC. True: the call is done. */
bool machine_service(Machine *s, Word pc);
/* A complete call from the host, on the stack that ends at `stack`. Arguments
 * are in the registers, which are put back. Returns v0. */
Word machine_call(Machine *s, Word entry, Word stack);
/* A call from a service on the map's private stack, with the caller's first
 * eight argument words. Comparison keeps that stack apart from the caller's. */
Word machine_call_aside(Machine *s, Word entry);
/* Everything that leaves the machine (a sound, a saved file) is reported here
 * as plain words. While a call is compared, both runs are summarised and the
 * native one stays silent. True: go on and do it. */
bool machine_effect(Machine *s, const uint32_t *words, unsigned count);

#ifdef BYWARD_WATCH /* the layout tools see every interpreted instruction */
void byward_watch(Machine *s, Word pc);
#endif
void lift_journal(Machine *s, Word a, Word n);

/* Memory that native frames use beside the original's (MachineMap). */
static inline bool machine_aside(const MachineMap *map, unsigned at)
{
    return (at >= map->threads + map->threads_aside && at < map->threads_end + map->threads_aside) ||
           (at >= map->host_stacks - map->host_aside && at < RAM_SIZE - map->host_aside);
}

/* Keep the common path inline. Only physical offsets and the two
 * direct segments may address memory. Never straddle allocations. */
uint8_t *machine_data(Machine *s, Word address, Word n);
static inline uint8_t *span(Machine *s, Word a, Word n)
{
    Word offset = a & 0x1fffffffu;
    if ((a < RAM_SIZE || a - 0x80000000u < 0x40000000u) && offset < RAM_SIZE && n <= RAM_SIZE - offset)
        return s->ram + offset;
    return machine_data(s, a, n);
}
static inline Word byte_at(Machine *s, Word a)
{
    return *span(s, a, 1);
}
static inline Word half_at(Machine *s, Word a)
{
    const uint8_t *p = span(s, a, 2);
    return ((Word)p[0] << 8) | p[1];
}
static inline Word big32(const uint8_t *p)
{
    return ((Word)p[0] << 24) | ((Word)p[1] << 16) | ((Word)p[2] << 8) | p[3];
}
static inline Word word_at(Machine *s, Word a)
{
    return big32(span(s, a, 4));
}
static inline void put8(Machine *s, Word a, Word w)
{
    uint8_t *p = span(s, a, 1);
    if (s->lift.journal_on) lift_journal(s, a, 1);
    p[0] = (uint8_t)w;
}
static inline void put16(Machine *s, Word a, Word w)
{
    uint8_t *p = span(s, a, 2);
    if (s->lift.journal_on) lift_journal(s, a, 2);
    p[0] = (uint8_t)(w >> 8);
    p[1] = (uint8_t)w;
}
static inline void put32(Machine *s, Word a, Word w)
{
    uint8_t *p = span(s, a, 4);
    if (s->lift.journal_on) lift_journal(s, a, 4);
    p[0] = (uint8_t)(w >> 24);
    p[1] = (uint8_t)(w >> 16);
    p[2] = (uint8_t)(w >> 8);
    p[3] = (uint8_t)w;
}
/* n bytes that the host is about to replace as a whole. */
static inline uint8_t *span_out(Machine *s, Word a, Word n)
{
    uint8_t *p = span(s, a, n);
    if (s->lift.journal_on) lift_journal(s, a, n);
    return p;
}
static inline float real32(Word w)
{
    float f;
    memcpy(&f, &w, 4);
    return f;
}
static inline Word bits32(float f)
{
    Word w;
    memcpy(&w, &f, 4);
    return w;
}
#endif
