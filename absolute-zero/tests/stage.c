#include "cartridge.h"
#include "stage.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 1;
    fclose(f);
    unsigned retry = argc > 2 ? (unsigned)atoi(argv[2]) : 0;
    Stage *s = stage_open(rom, ROM_SIZE, retry);
    for (unsigned i = 0; i < (retry ? 420 : TAPE_LENGTH); i++) {
        uint16_t pad = retry ? (i < 180 || i >= 360 ? 0 : i < 300 ? 0x8004 : 0x1010) : stage_pad(i);
        if (!stage_step(s, pad)) {
            fprintf(stderr, "%s\n", stage_error(s));
            return 1;
        }
        const StageState *v = stage_state(s);
        printf("%u %d %d %d %d %d %d %d %d %d %d", v->step, v->selector, v->lock, v->gates, v->finish,
               v->lives, v->stage, v->player.action, v->player.x, v->player.y, v->player.health);
        for (int k = 0; k < 4; k++)
            printf(" %d", v->columns[k]);
        for (int j = 0; j < v->enemy_count; j++) {
            FighterState e = v->enemies[j];
            printf(" %d %d %d %d %d %d", e.slot, e.kind, e.x, e.y, e.health, e.action);
        }
        puts("");
    }
    stage_close(s);
    free(rom);
    return 0;
}
