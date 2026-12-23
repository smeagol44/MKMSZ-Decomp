/* Private non-tape checks for the owner image. No media enters CI. */
#include "visual.h"
#include "sound.h"
#include <stdio.h>
#include <stdlib.h>

static void observer(void *context, const Sound *e)
{
    if (e->kind == SOUND_PLAY) ++*(unsigned *)context;
}

static bool route(const uint8_t *rom, unsigned run)
{
    unsigned selector = run % 6, random = run + 1, events = 0, losses = 0, returns = 0;
    uint16_t pad = 0;
    const uint16_t fixed[] = {0x2004, 0x8004, 0x2000, 0, 0x1004, 0x1004};
    Stage *s = stage_open(rom, ROM_SIZE, selector);
    if (!s || *stage_error(s)) {
        fprintf(stderr, "%s\n", stage_error(s));
        stage_close(s);
        return false;
    }
    Visual *z = visual_open(s);
    stage_listen(s, observer, &events);
    const StageState *v = stage_state(s);
    unsigned misses = 0;
    int prior = 2;
    bool ok = z != NULL;
    while (ok && !v->stage && v->step < (run == 3 ? 6500u : 4800u)) {
        random = random * 1664525u + 1013904223u;
        if (run < 6)
            pad = fixed[run];
        else if (v->step % 6 == 0)
            pad = random & 0xf0ff;
        if (!stage_step(s, pad) || !visual_sample(z, s)) {
            fprintf(stderr, "%s\n", stage_error(s));
            ok = false;
            break;
        }
        if (v->lives < prior) ++losses;
        if (losses > returns && v->player.health == 166 && !v->lock) ++returns;
        prior = v->lives;
        const StageView *view = visual_present(z, 0.5);
        misses = view->misses;
        if (v->player.action && !view->scene) ok = false;
    }
    if (run == 3 && (v->stage != -1 || losses != 2 || returns != 2)) ok = false;
    printf("path %u steps %u stage %d losses %u recovered %u plays %u misses %u\n", run, v->step, v->stage,
           losses, returns, events, misses);
    visual_close(z);
    stage_close(s);
    return ok && events && !misses;
}

int main(int argc, char **argv)
{
    FILE *input = argc == 2 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!input || !rom || fread(rom, 1, ROM_SIZE + 1, input) != ROM_SIZE) return 1;
    fclose(input);
    int failures = 0;
    for (unsigned i = 0; i < 12; i++)
        if (!route(rom, i)) ++failures;
    free(rom);
    return failures != 0;
}
