/* Private comparison of lifted recovered C with the original instructions
 * over the Sigma V Temple tape. Requires the owner's image; prints counts. */
#include "sound.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void discard(void *context, const Sound *event)
{
    (void)context;
    (void)event;
}

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 2;
    fclose(f);
    unsigned retry = argc > 2 ? (unsigned)atoi(argv[2]) : 0;
    bool campaign = argc > 2 && !strcmp(argv[2], "--campaign");
    Stage *s = campaign ? campaign_start(rom, ROM_SIZE, 0, 0, 2, CAMPAIGN_REFERENCE)
                        : stage_open(rom, ROM_SIZE, retry);
    if (*stage_error(s)) return 1;
    /* Sound runs the original constructors; their effects are compared too. */
    stage_listen(s, discard, NULL);
    unsigned steps = retry ? 420 : campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
    for (unsigned i = 0; i < steps; i++) {
        uint16_t pad = retry ? (i < 180 || i >= 360 ? 0 : i < 300 ? 0x8004 : 0x1010) : campaign_pad(i);
        if (!stage_step(s, pad)) {
            fprintf(stderr, "step %u %s %s\n", i + 1, stage_error(s), stage_lift(s).first_mismatch);
            return 1;
        }
    }
    StageLift v = stage_lift(s);
    printf("functions %u live %u calls %llu compared %llu mismatches %llu\n", v.functions, v.live, v.calls,
           v.compared, v.mismatches);
    if (v.mismatches) printf("first %s\n", v.first_mismatch);
    StageLiftFunction fn;
    for (unsigned k = 0; stage_lift_function(s, k, &fn); k++)
        if (fn.calls) printf("%08x %s %llu %llu\n", fn.start, fn.name, fn.calls, fn.compared);
    stage_close(s);
    free(rom);
    return v.mismatches ? 1 : 0;
}
