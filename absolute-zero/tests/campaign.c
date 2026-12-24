#include "cartridge.h"
#include "stage.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 1;
    fclose(f);
    bool shared = argc == 3 && !strcmp(argv[2], "--shared");
    Stage *s = campaign_start(rom, ROM_SIZE, 0, 0, 2, shared ? CAMPAIGN_LIVE : CAMPAIGN_REFERENCE);
    /* Live play begins with a story page. Neither the tape nor the laboratory
     * has it, so the count of steps starts after it. */
    unsigned story = 0;
    for (unsigned i = 0; i < (shared ? 1300 : CAMPAIGN_LENGTH);) {
        if (!stage_step(s, campaign_pad(i))) {
            fprintf(stderr, "step %u %s\n", i + 1, stage_error(s));
            return 1;
        }
        const StageState *v = stage_state(s);
        if (shared && !i && !v->selector) {
            ++story;
            continue;
        }
        printf("%u %d %d %d %d %d %u %d", v->step - story, v->selector, v->lock, v->finish, v->lives, v->stage,
               v->awards, v->xp);
        for (int k = 0; k < 10; k++)
            printf(" %d", v->slots[k]);
        printf(" %d %d %d %d", v->player.action, v->player.x, v->player.y, v->player.health);
        for (int j = 0; j < v->enemy_count; j++) {
            FighterState e = v->enemies[j];
            printf(" %d %d %d %d %d %d", e.slot, e.kind, e.x, e.y, e.health, e.action);
        }
        puts("");
        ++i;
    }
    stage_close(s);
    free(rom);
    return 0;
}
