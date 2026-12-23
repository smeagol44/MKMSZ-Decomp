/* Media-free check of native/lift/lift.py on synthetic recovered C
 * (tests/lift_fixture): O32 layout, bit fields, conversions, shifts, guest
 * frames, inlined helpers, structure copies, traps, indices beyond 32,
 * overlay gating and the comparison mode, including negative controls
 * against hand-written original instructions run by the real interpreter.
 * Also threads on host stacks, calls that pause for the host, evaluation
 * order, jumps through label tables and reads of words nobody set. */
#include "lifted.c"
#include "context.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

enum { PLAY = 0x80000400u };

bool bridge_claims(unsigned hook, unsigned overlay)
{
    (void)hook;
    (void)overlay;
    return true;
}

/* The stage's service boundary, reduced to lifted entries and one sound
 * service at PLAY that reports (event a0, level a1) like sound.c. */
bool service(Stage *s, Word pc)
{
    if (s->hooks[(pc - 0x80000000u) / 4] == LIFT_HOOK) return lift_service(s, pc);
    switch (pc - 0x80000000u) {
    case CONTEXT_SAVE:
        context_save(s, s->cpu.r[4]);
        return true;
    case CONTEXT_SWITCH:
        if (s->lift.shadow) lift_abandon(s);
        context_switch(s, s->cpu.r[4], s->cpu.r[5]);
        return true;
    case CONTEXT_RESTART:
        if (s->lift.shadow) lift_abandon(s);
        context_restart(s, s->cpu.r[4]);
        break;
    }
    if (pc != PLAY) return false;
    Sound e = {0};
    e.kind = SOUND_PLAY;
    e.event = (int)s->cpu.r[4];
    e.params.level = (uint8_t)s->cpu.r[5];
    /* Like sound.c's constructors: run on the private stack. */
    Registers saved = s->cpu;
    s->in_sound = true;
    s->cpu.r[29] = SOUND_STACK - 16;
    put32(s, SOUND_STACK - 8, s->cpu.r[5]);
    s->in_sound = false;
    s->cpu = saved;
    lift_sound(s, &e);
    return true;
}

static unsigned events;
static void listen(void *context, const Sound *e)
{
    (void)context;
    events += e->kind == SOUND_PLAY && e->event == 6;
}

static void code(Stage *s, Word at, const Word *words, unsigned n)
{
    for (unsigned i = 0; i < n; i++)
        put32(s, at + 4 * i, words[i]);
}

/* One compared call from the interpreter; returns its mismatch count. */
static unsigned long long compared(Stage *s, Word pc)
{
    s->lift.mismatches = 0;
    s->lift.first_mismatch[0] = 0;
    if (setjmp(s->trap)) return ~0ull;
    s->cpu.r[29] = 0x807c0000u;
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    if (!lift_service(s, pc)) return ~0ull;
    return s->lift.mismatches;
}

static bool traps(Stage *s, void (*entry)(Stage *))
{
    if (setjmp(s->trap)) return true;
    entry(s);
    return false;
}

static Word call(Stage *s, Word pc)
{
    if (setjmp(s->trap)) return 0xdeadbeefu;
    return lift_service(s, pc) ? s->cpu.r[2] : 0xbadu;
}

/* The words that one compared machine would feed the other. */
static unsigned reads;
static void feed(void *context, unsigned k, Word *words, unsigned n)
{
    (void)context;
    (void)k;
    ++reads;
    for (unsigned i = 0; i < n; i++)
        words[i] += 1000;
}

enum { DRIVER = 0x80001200u, WORKER = 0x80001300u, COUNTER = 0x80000f00u };

static void worker(Stage *s, Word entry)
{
    put32(s, WORKER, entry);
    put32(s, WORKER + 4, 0x80110000u);
    put32(s, COUNTER, 0);
}

static int threads(Stage *s)
{
    /* Locals of both sides survive each other's turns. */
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 4;
    CHECK(call(s, 0x80000680u) == 16 && word_at(s, COUNTER) == 5 + 6 + 7 + 8);
    ContextStats c = context_stats(s);
    CHECK(c.stacks == 1 && c.started == 1 && c.switches == 8 && !c.replaced);
    /* The untouched record resumes, a rewritten one starts again. */
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2 && word_at(s, COUNTER) == 26 + 9);
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 2 && word_at(s, COUNTER) == 5);
    c = context_stats(s);
    CHECK(c.stacks == 1 && c.started == 2 && c.replaced == 1);
    /* A restart drops the thread's frames and takes the record's entry. */
    worker(s, 0x80000700u);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000680u) == 4 && word_at(s, COUNTER) == 1000 + 5 + 6);
    CHECK(context_stats(s).restarted == 1 && s->cpu.r[29] == 0x80100000u);
    /* A thread can be interpreted: v0 = 7, count it, switch, repeat. */
    const Word code_worker[] = {0x3c108000u, 0x24110007u, 0xae110f00u, 0x26041200u, 0x0c01f2beu,
                                0x26051300u, 0x1000fffbu, 0x26310001u};
    code(s, 0x80002800u, code_worker, 8);
    worker(s, 0x80002800u);
    s->cpu.r[4] = 3;
    CHECK(call(s, 0x80000680u) == 8 && word_at(s, COUNTER) == 9);
    /* Compared calls that reach a switch are undone and run once, natively. */
    s->lift.verify = true;
    worker(s, 0x800006c0u);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000680u) == 4 && word_at(s, COUNTER) == 5 + 6 && s->lift.switched == 2);
    CHECK(s->lift.mismatches == 0 && !s->lift.shadow && !s->lift.journal_on);
    s->lift.verify = false;
    /* An error on a guest thread ends the step on the host's stack. */
    worker(s, 0x80002900u);
    put32(s, 0x80002900u, 0xffffffffu);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000680u) == 0xdeadbeefu && strstr(s->error, "unsupported instruction"));
    return 0;
}

static int paused(Stage *s)
{
    if (setjmp(s->trap)) return 0;
    put32(s, 0x80000e00u, 2);
    CHECK(context_run(s, 0x800009c0u) == 0x800009c8u && word_at(s, COUNTER) == 0);
    CHECK(context_continue(s) == 0x800009c8u && word_at(s, COUNTER) == 1);
    CHECK(context_continue(s) == 0x800009d0u && word_at(s, COUNTER) == 2);
    CHECK(context_continue(s) == 0x800009d0u); /* still nobody */
    put32(s, 0x80000e00u, 2);
    CHECK(context_continue(s) == 0x800009c8u && word_at(s, COUNTER) == 2);
    return 0;
}

int main(void)
{
    Stage *s = calloc(1, sizeof(*s));
    CHECK(s && (s->ram = calloc(1, RAM_SIZE)) != NULL);
    for (unsigned k = 1; k < lift_count_total; k++)
        CHECK(lift_table[k - 1].start <= lift_table[k].start);
    CHECK(lift_count_total == 52);
    s->hooks[(PLAY - 0x80000000u) / 4] = 1;
    s->hooks[CONTEXT_SAVE / 4] = s->hooks[CONTEXT_SWITCH / 4] = s->hooks[CONTEXT_RESTART / 4] = 1;
    s->hooks[0x9c8 / 4] = s->hooks[0x9d0 / 4] = 1; /* pause points do not block a function */
    s->threads = context_available();
    s->budget = 1000000;
    s->sink = listen;
    lift_bind(s);
    StageLift summary = stage_lift(s);
    /* Without host stacks, functions that can wait stay interpreted. */
    unsigned waiting = 0;
    for (unsigned k = 0; k < lift_count_total; k++)
        waiting += lift_table[k].waits;
    CHECK(waiting == 4);
    CHECK(summary.live == (s->threads ? 52 : 48) && s->hooks[0x100 / 4] == LIFT_HOOK);
    s->cpu.r[29] = 0x80100000u;

    /* Bit fields and a signed char in a big-endian record at 80003000. */
    Word r = 0x80003000u;
    put8(s, r, 0xfb);
    put16(s, r + 2, 300);
    put32(s, r + 8, 0x40060000u); /* 2.75 */
    put32(s, r + 12, 0);
    put32(s, r + 20, (5u << 29) | 0x0001ffffu);
    s->cpu.r[4] = r;
    CHECK(call(s, 0x80000140u) == 294);
    CHECK(word_at(s, r + 20) == ((5u << 29) | (6u << 22) | (0x1du << 17) | 0x0001ffffu));

    /* Variable shift counts use the low five bits, like sllv and srav. */
    s->cpu.r[4] = 0x80000001u;
    s->cpu.r[5] = 33;
    s->cpu.r[6] = 33;
    CHECK(call(s, 0x80000180u) == 0xc0000002u);

    /* GCC's float to unsigned conversion; out of range traps. */
    s->cpu.f[12] = bits32(3e9f);
    CHECK(call(s, 0x800001c0u) == 3000000000u);
    s->cpu.f[12] = bits32(-2.0f);
    CHECK(call(s, 0x800001c0u) == 0xfffffffeu);
    s->cpu.f[12] = bits32(5e9f);
    CHECK(call(s, 0x800001c0u) == 0xdeadbeefu);

    /* Pointer difference, a byte through a guest pointer, a global. */
    put32(s, 0x80001000u + 24 + 16, 0x80002000u);
    put8(s, 0x80002002u, 0x7f);
    put32(s, 0x80000f00u, 40);
    CHECK(call(s, 0x80000200u) == 42 && byte_at(s, 0x80002002u) == 0x80);

    /* Address-taken locals in a guest frame, a structure copy and the
     * inlined helper inside a native call. The stack pointer is restored. */
    for (Word i = 0; i < 24; i++)
        put8(s, 0x80001000u + i, i * 7 + 1);
    CHECK(call(s, 0x80000240u) == (Word)-2 && s->cpu.r[29] == 0x80100000u);
    for (Word i = 0; i < 24; i++)
        CHECK(byte_at(s, 0x80001000u + 48 + i) == ((i * 7 + 1) & 0xff));

    s->cpu.r[4] = 0;
    CHECK(call(s, 0x80000280u) == 10);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000280u) == 21);
    s->cpu.r[4] = 7;
    CHECK(call(s, 0x80000280u) == 21);

    s->cpu.r[4] = 7;
    s->cpu.r[5] = (Word)-2;
    CHECK(call(s, 0x800002c0u) == (Word)-3);
    s->cpu.r[5] = 0;
    CHECK(call(s, 0x800002c0u) == 0xdeadbeefu); /* GCC's break 7 */

    put32(s, 0x80000e00u, 1234);
    CHECK(call(s, 0x80000340u) == 1234);
    CHECK(!traps(s, e_global_uses_global));
    CHECK(stage_lift(s).calls >= 13);

    /* A resident binding beyond index 32 dispatches; the Temple-overlay
     * entry declines while the overlay is not loaded. */
    StageLiftFunction fn;
    CHECK(stage_lift_function(s, 34, &fn) && fn.live && fn.start == 0x80000670u);
    CHECK(call(s, 0x80000670u) == 23);
    CHECK(stage_lift_function(s, 50, &fn) && fn.live && fn.start == 0x802f0000u);
    s->overlay = 0;
    CHECK(!lift_live(s, 50) && call(s, 0x802f0000u) == 0xbadu);
    s->overlay = 0xa0;
    CHECK(lift_live(s, 50) && call(s, 0x802f0000u) == 77);

    s->overlay = 0xa2;
    CHECK(!lift_live(s, 50) && lift_live(s, 51) && call(s, 0x802f0000u) == 88);
    s->overlay = 0x9c;
    CHECK(call(s, 0x802f0000u) == 0xbadu);
    s->overlay = 0xa0;
    CHECK(call(s, 0x802f0000u) == 77);

    /* Words that nothing assigned: the register or stack word itself, a
     * recorded value, or a counted zero where the table says nothing. */
    s->cpu.r[16] = 70;
    s->cpu.r[17] = 80;
    s->cpu.r[4] = 0;
    put32(s, 0x80100000u - 24, 90);
    CHECK(call(s, 0x80000300u) == 70 && call(s, 0x80000780u) == 81);
    CHECK(call(s, 0x800007c0u) == 92 && call(s, 0x80000800u) == 43);
    CHECK(s->lift.leftovers == 0 && call(s, 0x80000840u) == 4 && s->lift.leftovers == 1);
    s->lift.strict = true;
    CHECK(call(s, 0x80000840u) == 0xdeadbeefu);
    s->lift.strict = false;
    s->lift.incoming = feed;
    CHECK(call(s, 0x80000780u) == 1081 && call(s, 0x800007c0u) == 1092 && call(s, 0x80000800u) == 1043);
    CHECK(reads == 3);
    s->lift.incoming = NULL;
    s->cpu.r[4] = 5; /* an assigned local is not a leftover */
    CHECK(call(s, 0x80000780u) == 6 && call(s, 0x800007c0u) == 7);
    s->cpu.r[4] = 3; /* the callee sees the counter that lives in s0 */
    CHECK(call(s, 0x80000880u) == 3 && s->cpu.r[16] == 70);

    put32(s, COUNTER, 0);
    CHECK(call(s, 0x80000940u) == (1 + 4 + 9 + 36 + 50) * 100 + 6 - 14);
    s->cpu.r[4] = 1;
    CHECK(call(s, 0x80000980u) == 22);
    s->cpu.r[4] = 2;
    CHECK(call(s, 0x80000980u) == 0xdeadbeefu);
    s->cpu.r[4] = 0;
    CHECK(call(s, 0x80000980u) == 11);
    put32(s, 0x80000e00u, 0);
    CHECK(call(s, 0x80000a00u) == 0xdeadbeefu && strstr(s->error, "endless wait"));
    if (s->threads && (threads(s) || paused(s))) return 1;
    put32(s, 0x80000e00u, 1234);

    /* A native call into the interpreter: cue calls the sound service. */
    events = 0;
    CHECK(call(s, 0x80000380u) != 0xdeadbeefu && events == 1);

    /* Comparison mode against hand-written originals. */
    s->lift.verify = true;
    const Word load[] = {0x3c088000u, 0x8d020e00u, 0x03e00008u, 0};             /* v0 = named_global */
    const Word extra[] = {0x3c088000u, 0x8d020e00u, 0xad020e04u, 0x03e00008u, 0}; /* also stores it */
    const Word dead[] = {0x3c088000u, 0xafa0fff8u, 0x8d020e00u, 0x03e00008u, 0}; /* stores below sp */
    code(s, 0x80000340u, load, 4);
    CHECK(compared(s, 0x80000340u) == 0 && s->cpu.r[2] == 1234 && s->lift.compared == 1);
    code(s, 0x80000340u, dead, 5);
    CHECK(compared(s, 0x80000340u) == 0);
    code(s, 0x80000340u, extra, 5);
    CHECK(compared(s, 0x80000340u) == 1 && strstr(s->lift.first_mismatch, "byte 80000e06")); /* 1234 */
    const Word cue_as_written[] = {0x27bdffe8u, 0xafbf0014u, 0x24040006u, 0x0c000100u, 0x2405005au,
                                   0x8fbf0014u, 0x03e00008u, 0x27bd0018u};
    events = 0;
    code(s, 0x80000380u, cue_as_written, 8);
    CHECK(compared(s, 0x80000380u) == 0 && events == 1); /* the native run is muted */
    Word louder[8];
    memcpy(louder, cue_as_written, sizeof(louder));
    louder[4] = 0x2405005bu; /* level 91: only the sound parameters differ */
    code(s, 0x80000380u, louder, 8);
    CHECK(compared(s, 0x80000380u) == 1 && strstr(s->lift.first_mismatch, "sound events"));
    /* After the sound stack was used, a write between it and the caller's
     * stack (807b8000) is still compared. */
    const Word far[] = {0x27bdffe8u, 0xafbf0014u, 0x24040006u, 0x0c000100u, 0x2405005au,
                        0x3c08807cu, 0xad008000u, 0x8fbf0014u, 0x03e00008u, 0x27bd0018u};
    code(s, 0x80000380u, far, 10);
    put32(s, 0x807b8000u, 5);
    CHECK(compared(s, 0x80000380u) == 1 && strstr(s->lift.first_mismatch, "byte 807b8003"));
    /* A saved context holds the frame of whoever saved it. */
    const Word saves[] = {0x3c048000u, 0x27bdffe0u, 0xafbf0010u, 0x0c01f299u, 0x24841200u,
                          0x8fbf0010u, 0x03e00008u, 0x27bd0020u};
    code(s, 0x80000740u, saves, 8);
    CHECK(compared(s, 0x80000740u) == 0 && word_at(s, 0x80001204u) == 0x807bffe0u);
    context_release(s);
    lift_release(s);
    free(s->ram);
    free(s);
    return 0;
}
