/* Private non-tape checks for the owner image. No media enters CI. */
#include "cartridge.h"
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
    bool prefix = run >= 12;
    Stage *s = prefix ? stage_start(rom, ROM_SIZE, 0, run - 12) : stage_open(rom, ROM_SIZE, selector);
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
    while (ok && !v->stage && v->step < (prefix ? 1800u : run == 3 ? 6500u : 4800u)) {
        random = random * 1664525u + 1013904223u;
        if (prefix)
            pad = stage_pad(v->step);
        else if (run < 6)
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

/* At step 2308 the reference player has earned the first power and
 * faces left. Branch using only ordinary input, no writes to game state. */
static bool branch(const uint8_t *rom, unsigned which)
{
    Stage *s = stage_open(rom, ROM_SIZE, 0);
    if (!s || *stage_error(s)) {
        stage_close(s);
        return false;
    }
    Visual *z = visual_open(s);
    unsigned events = 0;
    stage_listen(s, observer, &events);
    const StageState *v = stage_state(s);
    bool ok = z != NULL, observed = false;
    while (ok && v->step < 2460) {
        int n = (int)v->step - 2308;
        uint16_t pad = n < 0 ? stage_pad(v->step) : 0;
        if (n == 0) ok = v->xp == 110 && v->tier == 1 && v->player.health == 102 && v->mana == 166;
        if (n >= 10) {
            if (which == 0)
                pad = n < 13 ? 0x4000 : n < 16 ? 0x8000 : n < 19 ? 128 : 0;
            else if (n < 14 || (n >= 100 && n < 104))
                pad = 0x100;
            else if (n >= 38 && n < 41)
                pad = which == 1 ? 4 : 0x4000;
            else if (n >= 58 && n < 61 && which == 2)
                pad = 2;
        }
        if (!stage_step(s, pad) || !visual_sample(z, s)) {
            ok = false;
            break;
        }
        if (n >= 0 && visual_present(z, .5)->misses) ok = false;
        if (which == 0 && v->player.action == 0x1a && v->mana == 134) observed = true;
        if (which == 1 && v->inventory && v->power_page && v->description[0][0]) observed = true;
        if (which == 2 && v->inventory && v->player.health == 166 && !v->items[1][0]) observed = true;
    }
    printf("branch %u steps %u observed %d closed %d %s\n", which, v->step, observed, !v->inventory,
           stage_error(s));
    ok = ok && observed && !v->inventory;
    visual_close(z);
    stage_close(s);
    return ok;
}

int main(int argc, char **argv)
{
    FILE *input = argc == 2 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!input || !rom || fread(rom, 1, ROM_SIZE + 1, input) != ROM_SIZE) return 1;
    fclose(input);
    int failures = 0;
    for (unsigned i = 0; i < 3; i++)
        if (!branch(rom, i)) ++failures;
    for (unsigned i = 0; i < 17; i++)
        if (!route(rom, i)) ++failures;
    free(rom);
    return failures != 0;
}
