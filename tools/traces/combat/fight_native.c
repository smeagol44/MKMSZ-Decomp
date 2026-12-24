/* Drive the native practice core and print one line per fighter and tick, for
 * trace_native_cadence.py. Private ROM input. Never installed or run in CI.
 *
 *   fight_native ROM solo|duel < pads    pads are hexadecimal KEY_* words
 */
#include "cartridge.h"
#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned pads[100000], count;

/* Side, tick, action, pose, x, health. */
static bool exchange(void *ctx, const PlayerPose *p, PlayerInput *next)
{
    const OpponentPose *q = &p->opponent;
    (void)ctx;
    printf("p %u %u %u %d %d\ne %u %u %u %d %d\n", p->tick, p->action, (unsigned)p->image, p->x, p->hp[0],
           p->tick, q->action, (unsigned)q->image, q->x, p->hp[1]);
    if (p->tick >= count) return false;
    next->buttons = (uint16_t)pads[p->tick];
    next->pressed = next->buttons & ~(p->tick ? pads[p->tick - 1] : 0);
    return true;
}

int main(int argc, char **argv)
{
    FighterMedia m = {0};
    FILE *f = argc == 3 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE);
    const char *error;

    if (!f || !rom || fread(rom, 1, ROM_SIZE, f) != ROM_SIZE || !media_open(&m, rom, ROM_SIZE)) return 1;
    fclose(f);
    while (count < 100000 && scanf("%x", &pads[count]) == 1) ++count;
    error = strcmp(argv[2], "solo") ? encounter_run(&m, exchange, NULL, NULL)
                                    : player_run(&m, exchange, NULL, NULL);
    if (error) fprintf(stderr, "%s\n", error);
    media_close(&m);
    free(rom);
    return error != NULL;
}
