/* The interpreter and its boundary with a host, on hand-written code. */
#include <byward/lift.h>
#include <stdio.h>
#include <stdlib.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

static bool trapped(Machine *s, Word entry)
{
    if (setjmp(s->trap)) return true;
    execute(s, entry);
    return false;
}

/* A stop at 0x3000 and a service at 0x3010 that doubles its argument. */
static MachineStop stops(Machine *s, Word pc)
{
    (void)s;
    return pc == 0x80003000u ? MACHINE_STOP : MACHINE_RUN;
}

static bool service(Machine *s, Word pc)
{
    if (pc != 0x80003010u || s->hooks[0x3010 / 4] != 7) return false;
    ++*(int *)s->state;
    s->cpu.r[2] = 2 * s->cpu.r[4];
    return true;
}

int main(void)
{
    static const MachineHost host = {.map = {.side_stack = 0x80700000u}, .stops = stops, .service = service};
    int served = 0;
    Machine *s = calloc(1, sizeof(*s));
    CHECK(s && machine_open(s, &host, &served, sizeof(served)));
    if (setjmp(s->trap)) {
        fprintf(stderr, "%s\n", s->error);
        return 1;
    }
    s->budget = 100;
    Word entry = 0x80002000;
    const Word code[] = {0x24020003,             /* v0 = 3 */
                         0x10420002,             /* taken */
                         0x24420001,             /* delay */
                         0x24420010,             /* skipped */
                         0x50020001,             /* beql zero,v0: annul */
                         0x24420010, 0x03e00008, /* jr ra */
                         0x24420002};
    for (unsigned i = 0; i < sizeof(code) / sizeof(code[0]); i++)
        put32(s, entry + 4 * i, code[i]);
    s->cpu.r[31] = 0x80000000u + RETURN_PC;
    CHECK(execute(s, entry) == RETURN_PC && s->cpu.r[2] == 6);
    CHECK(word_at(s, 0xa0002000) == code[0]);
    CHECK(trapped(s, entry + 1));
    put32(s, entry, 0xffffffff);
    CHECK(trapped(s, entry));
    s->budget = 0;
    CHECK(trapped(s, entry + 4));
    s->budget = 100;
    /* Execution ends at a stop, before any service. A service replaces the
     * call. Where none answers, the original instructions run. */
    s->hooks[0x3000 / 4] = 1;
    s->hooks[0x3010 / 4] = 7;
    CHECK(execute(s, 0x80003000u) == 0x3000);
    s->cpu.r[4] = 21;
    CHECK(machine_call(s, 0x80003010u, 0x80600000u) == 42 && served == 1 && s->cpu.r[4] == 21);
    const Word loads[] = {0x03e00008, 0x8fa20010}; /* jr ra; v0 = 16(sp), the fifth argument */
    put32(s, 0x80003010u, loads[0]);
    put32(s, 0x80003014u, loads[1]);
    s->hooks[0x3010 / 4] = 6;
    s->cpu.r[29] = 0x80600000u;
    put32(s, 0x80600010u, 1234);
    CHECK(machine_call_aside(s, 0x80003010u) == 1234 && word_at(s, 0x80700010u) == 1234);
    CHECK(served == 1 && s->cpu.r[29] == 0x80600000u && !s->side);
    /* A machine without recovered C binds none. */
    lift_bind(s);
    CHECK(!lift_stats(s).functions && !lift_service(s, 0x80003010u) && machine_effect(s, loads, 2));
    CHECK(trapped(s, 0xc0000000u) && strstr(s->error, "instruction address"));
    machine_close(s);
    free(s);
    puts("The interpreter, stops, services and calls passed");
    return 0;
}
