/* Private comparison of lifted recovered C with the original instructions
 * over the Sigma V Temple tape. Requires the owner's image; prints counts.
 * --campaign runs the Sigma VI tape. --assembly compares the C equivalents
 * of hand-written routines over generated operands. */
#include "cartridge.h"
#include "stage.h"
#include "sound.h"
#include <byward/lift.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void discard(void *context, const Sound *event)
{
    (void)context;
    (void)event;
}

/* Operands of every magnitude, powers of two and their neighbours. */
static uint64_t operand(uint64_t *state)
{
    *state = *state * 6364136223846793005u + 1442695040888963407u;
    uint64_t x = *state ^ *state >> 29, bit = 1ull << (x >> 58);
    switch (x >> 4 & 7) {
    case 0:
        return bit;
    case 1:
        return bit - 1;
    case 2:
        return 0 - bit;
    case 3:
        return (x >> 7 & 15) + 1;
    default:
        return x * 0x9e3779b97f4a7c15u >> (x >> 58);
    }
}

static int assembly(Stage *stage)
{
    Machine *s = stage_machine(stage);
    static const Word routines[] = {0x80089bc0, 0x800980a0, 0x80098150, 0x80098210, 0x80098230};
    static uint64_t state = 1;
    unsigned long long before = lift_stats(s).compared;
    if (setjmp(s->trap)) {
        fprintf(stderr, "%s %s\n", s->error, lift_stats(s).first_mismatch);
        return 1;
    }
    for (unsigned k = 0; k < sizeof(routines) / sizeof(routines[0]); k++)
        for (unsigned i = 0; i < 400000; i++) {
            uint64_t a = operand(&state), b = operand(&state);
            /* Now and then an exact multiple, which the long loop gets wrong. */
            if (!(i & 7)) a = b << (a & 31);
            if (!b) continue;
            s->budget = 10000;
            s->cpu.r[29] = 0x807c0000u;
            s->cpu.r[31] = 0x80000000u + RETURN_PC;
            s->cpu.r[4] = (Word)(a >> 32);
            s->cpu.r[5] = (Word)a;
            s->cpu.r[6] = (Word)(b >> 32);
            s->cpu.r[7] = (Word)b;
            s->cpu.f[12] = (Word)a & 0x7fffffffu;
            if (!k && real32(s->cpu.f[12]) != real32(s->cpu.f[12])) continue;
            if (!lift_service(s, routines[k])) return 1;
        }
    LiftStats v = lift_stats(s);
    printf("assembly compared %llu mismatches %llu\n", v.compared - before, v.mismatches);
    if (v.mismatches) printf("first %s\n", v.first_mismatch);
    return v.mismatches != 0;
}

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 2;
    fclose(f);
    unsigned retry = argc > 2 ? (unsigned)atoi(argv[2]) : 0;
    bool campaign = argc > 2 && !strcmp(argv[2], "--campaign");
    Stage *stage = campaign ? campaign_start(rom, ROM_SIZE, 0, 0, 2, CAMPAIGN_REFERENCE)
                            : stage_open(rom, ROM_SIZE, retry);
    if (!stage) return 1;
    Machine *s = stage_machine(stage);
    if (*stage_error(stage)) {
        fprintf(stderr, "%s %s\n", stage_error(stage), lift_stats(s).first_mismatch);
        return 1;
    }
    if (argc > 2 && !strcmp(argv[2], "--assembly")) return assembly(stage);
    /* Sound runs the original constructors; their effects are compared too. */
    stage_listen(stage, discard, NULL);
    unsigned steps = retry ? 420 : campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
    for (unsigned i = 0; i < steps; i++) {
        uint16_t pad = retry ? (i < 180 || i >= 360 ? 0 : i < 300 ? 0x8004 : 0x1010) : campaign_pad(i);
        if (!stage_step(stage, pad)) {
            fprintf(stderr, "step %u %s %s\n", i + 1, stage_error(stage), lift_stats(s).first_mismatch);
            return 1;
        }
    }
    LiftStats v = lift_stats(s);
    printf("functions %u live %u calls %llu compared %llu mismatches %llu switching %llu\n", v.functions, v.live,
           v.calls, v.compared, v.mismatches, v.switched);
    if (v.mismatches) printf("first %s\n", v.first_mismatch);
    LiftFunction fn;
    for (unsigned k = 0; lift_function(s, k, &fn); k++)
        if (fn.calls) printf("%08x %s %llu %llu\n", fn.start, fn.name, fn.calls, fn.compared);
    stage_close(stage);
    free(rom);
    return v.mismatches ? 1 : 0;
}
