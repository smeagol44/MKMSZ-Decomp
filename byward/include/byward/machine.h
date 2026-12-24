#ifndef AURORA_MACHINE_H
#define AURORA_MACHINE_H
#include "stage.h"
#include "sound.h"
#include <setjmp.h>
#include <string.h>

typedef uint32_t Word;
typedef int32_t Signed;
enum { RAM_SIZE = 8 << 20, RETURN_PC = 0x7ff000, FRAME = 0x12f70, SPIN = 0x14280, TITLE = 0x144e8 };
/* Private stack for the original sound constructors (sound.c). */
#define SOUND_STACK 0x807b0000u
typedef struct {
    Word r[32], f[32], hi, lo, condition;
} Registers;
/* Lifted recovered C (native/lift). The journal exists only while a call is
 * compared with the interpreter. */
typedef struct {
    Word addr;
    uint8_t old;
} LiftWrite;
typedef struct {
    uint8_t *live;
    unsigned long long *calls, *verified;
    LiftWrite *journal;
    uint16_t *expected;
    size_t journal_len, journal_cap;
    bool journal_on, verify, strict, stop, shadow, mute, interpret, original;
    /* Only for native/lift/derive: also run functions natively whose
     * registers and frame nothing vouches for. */
    bool every;
    /* What the original instructions do, found on first use (1 no, 2 yes):
     * per function and depth, write a leftover word of the thread (3: only by
     * saving registers); per function, change a saved register. */
    uint8_t *reach, *keeps;
    unsigned long long *used; /* per leftover: reads that nothing had assigned */
    unsigned long long *declined; /* per function: times the interpreter had to run it */
    jmp_buf retreat;
    Word min_sp, sound_sp;
    Word saved[4]; /* thread records that the compared call saved */
    unsigned saves;
    unsigned long long compared, mismatches, switched;
    uint32_t sound_hash, sound_events;
    char first_mismatch[192], leftover[8][64];
    unsigned long long leftovers;
    /* Test access to leftover reads: change `n` words in place. */
    void (*incoming)(void *context, unsigned index, Word *words, unsigned n);
    void (*observe)(void *context, Stage *s, Word pc);
    void *incoming_context;
    bool asked; /* the next service request will be repeated if declined */
} LiftState;
/* A process record keeps its saved registers this far below its stack's end. */
enum { PROCESS_STACK = 0x620 };

/* Memory that the game never touches. Native frames keep locals there that
 * the original keeps in registers, each frame at its own distance: one part
 * mirrors the thread records, the other the host's stacks. */
enum {
    THREAD_AREA = 0xeed80,
    THREAD_AREA_END = 0x10bc20,
    HOST_AREA = 0x7a0000,
    THREAD_ASIDE = 0x500000,
    HOST_ASIDE = 0xe0000
};
static inline bool aside(unsigned at)
{
    return (at >= THREAD_AREA + THREAD_ASIDE && at < THREAD_AREA_END + THREAD_ASIDE) ||
           (at >= HOST_AREA - HOST_ASIDE && at < RAM_SIZE - HOST_ASIDE);
}
typedef struct Contexts Contexts;
struct Stage {
    Registers cpu;
    uint8_t hooks[0x300000 / 4];
    const uint8_t *rom;
    uint8_t *ram;
    StageState state;
    Word file_address[256];
    Word sound_seed[3];
    SoundSink sink;
    void *context;
    bool in_sound;
    Word pad, budget, pc;
    bool live, armed;
    StageMode mode;
    CampaignSave *save;
    Word restore_slot;
    Word overlay;
    jmp_buf trap;
    /* Set before a jump to trap that ends the step without an error. */
    Word leave;
    Contexts *contexts;
    /* A guest thread runs, and its stack ends here. */
    bool process;
    Word process_end;
    bool threads, loop; /* loop: the recovered frame loop owns a host stack */
    char error[144];
    LiftState lift;
};
/* Hook values. 1: a host service at this PC. 2 and up: the typed bridge.
 * BOUNDARY_HOOK covers whole ranges of functions with a host service that is
 * consulted at every PC but replaces only complete calls. OBSERVE_HOOK is
 * for tests. */
enum { OBSERVE_HOOK = 253, BOUNDARY_HOOK = 254, LIFT_HOOK = 255 };

void fail(Stage *s, const char *reason, Word detail);
Word execute(Stage *s, Word start);
Word execute_until(Stage *s, Word start, Word stop);
#ifdef AURORA_WATCH /* native/lift/derive sees every interpreted instruction */
void aurora_watch(Stage *s, Word pc);
#endif
void bind_projections(Stage *s);
bool project_call(Stage *s, unsigned id);
bool bridge_claims(unsigned hook, unsigned overlay);
bool sound_service(Stage *s, Word pc, Word *value);
bool service(Stage *s, Word pc);
void lift_bind(Stage *s);
bool lift_service(Stage *s, Word pc);
bool lift_bound(Stage *s, Word pc);
void lift_abandon(Stage *s);
void lift_saved(Stage *s, Word record);
void lift_release(Stage *s);
void lift_journal(Stage *s, Word a, Word n);
void lift_sound(Stage *s, const Sound *e);

static inline uint8_t *span(Stage *s, Word a, Word n)
{
    Word offset = a & 0x1fffffffu;
    if ((a && a < 0x80000000u && a >= RAM_SIZE) || a >= 0xc0000000u || offset >= RAM_SIZE ||
        n > RAM_SIZE - offset)
        fail(s, "address", a);
    return s->ram + offset;
}
static inline Word byte_at(Stage *s, Word a)
{
    return *span(s, a, 1);
}
static inline Word half_at(Stage *s, Word a)
{
    const uint8_t *p = span(s, a, 2);
    return ((Word)p[0] << 8) | p[1];
}
static inline Word big32(const uint8_t *p)
{
    return ((Word)p[0] << 24) | ((Word)p[1] << 16) | ((Word)p[2] << 8) | p[3];
}
static inline Word word_at(Stage *s, Word a)
{
    return big32(span(s, a, 4));
}
static inline void put8(Stage *s, Word a, Word w)
{
    uint8_t *p = span(s, a, 1);
    if (s->lift.journal_on) lift_journal(s, a, 1);
    p[0] = (uint8_t)w;
}
static inline void put16(Stage *s, Word a, Word w)
{
    uint8_t *p = span(s, a, 2);
    if (s->lift.journal_on) lift_journal(s, a, 2);
    p[0] = (uint8_t)(w >> 8);
    p[1] = (uint8_t)w;
}
static inline void put32(Stage *s, Word a, Word w)
{
    uint8_t *p = span(s, a, 4);
    if (s->lift.journal_on) lift_journal(s, a, 4);
    p[0] = (uint8_t)(w >> 24);
    p[1] = (uint8_t)(w >> 16);
    p[2] = (uint8_t)(w >> 8);
    p[3] = (uint8_t)w;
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
