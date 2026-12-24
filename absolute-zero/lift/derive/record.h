/* What the two programs beside this file write and derive.py reads: host
 * words. For each function
 *
 *   MAGIC, its index, runs that follow, runs that agreed, runs that did not,
 *   instructions of the original that ran at least once
 *
 * and for each run its number, the length of the original's log and of the
 * native one, how each ended, and the two logs:
 *
 *   START          the 32 registers on entry
 *   UNDER | n      n words of the frame that the function is about to take
 *   VALUE | i      instruction or point i left this value
 *   CALL           callee, sp, a0-a3, s0-s7, fp, ra, then v0 and v1 from it,
 *                  then the number of words from sp to the entry's sp + 16,
 *                  and those words. Callee RETURN stands for the end. */
#ifndef LIFT_RECORD_H
#define LIFT_RECORD_H
#include "cartridge.h"
#include "guest.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    MAGIC = 0x46554e43,
    VALUE = 1u << 24,
    CALL = 2u << 24,
    START = 3u << 24,
    UNDER = 4u << 24,
    RETURN = 1,
    CALL_WORDS = 20, /* before the frame's words */
    FRAME_WORDS = 400,
    FUNCTIONS = 4096,
    THREAD_AREA = 0xeed80, /* as in mkmsz_host */
    THREAD_AREA_END = 0x10bc20,
    HOST_AREA = 0x7a0000
};

/* How a run ended. */
enum { ENDED = 0, FAULTED = 1, STOPPED = 4, TOO_LONG = 5, STUCK = 9 };

/* A parameter or result: a plain word, a pointer or one of the types that
 * travel differently. */
enum { NOTHING, WORD, POINTER, FLOAT, DOUBLE, WIDE, SIGNED16, UNSIGNED16, SIGNED8, UNSIGNED8 };

typedef struct {
    Word start, end;
    unsigned bank;
    int result;
    unsigned count, kind[12], pointee[12];
    unsigned native_frame, frame;
    bool waits;
    bool quiet; /* touches neither the stack nor a saved register and calls nothing */
    bool idle;  /* writes nothing outside its frame */
    unsigned calls, *call_point; /* the traced points right before a call */
    Word *call_target;           /* and what each calls, 0 if unknown */
} Function;

static Function function[FUNCTIONS];
static unsigned functions;

/* derive.py lists the functions in the order of lift_module. */
static bool read_functions(const char *path)
{
    FILE *f = fopen(path, "r");
    if (!f) return false;
    int waits, quiet;
    while (functions < FUNCTIONS && fscanf(f, "%d %d", &waits, &quiet) == 2) {
        Function *e = &function[functions++];
        e->waits = waits;
        e->quiet = quiet & 1;
        e->idle = quiet & 2;
        if (fscanf(f, "%x %x %x %d %u %u %u", &e->start, &e->end, &e->bank, &e->result, &e->frame, &e->native_frame,
                   &e->count) != 7 || e->count > 12)
            return false;
        for (unsigned i = 0; i < e->count; i++)
            if (fscanf(f, "%u %u", &e->kind[i], &e->pointee[i]) != 2) return false;
        if (fscanf(f, "%u", &e->calls) != 1) return false;
        e->call_point = calloc(e->calls + 1, sizeof(unsigned));
        e->call_target = calloc(e->calls + 1, sizeof(Word));
        for (unsigned i = 0; i < e->calls; i++)
            if (fscanf(f, "%u %x", &e->call_point[i], &e->call_target[i]) != 2) return false;
    }
    fclose(f);
    return functions == lift_module.entries;
}

static Word instruction(const Machine *s, Word pc)
{
    return big32(s->ram + (pc & 0xffffff));
}

static bool is_call(Word op)
{
    return op >> 26 == 3 || (op >> 26 == 0 && (op & 63) == 9);
}

/* The register that an instruction sets. Loads of $f registers count too. */
static Word result_of(const Machine *s, Word op)
{
    const unsigned kind = op >> 26, d = kind ? op >> 16 & 31 : op >> 11 & 31;
    return kind == 49 || kind == 57 ? s->cpu.f[d] : s->cpu.r[d];
}

static void write_header(FILE *out, const uint32_t words[6])
{
    fwrite(words, 4, 6, out);
}
#endif
