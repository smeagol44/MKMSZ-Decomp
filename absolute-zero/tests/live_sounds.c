/* Private check of the sounds of live play. Every placement of the campaign
 * runs for a while on random input, including pauses and the inventory, and a
 * sequencer hears what the mixer would. Reports how many sounds play at once
 * and how many copies of one, so a loop that never stops shows up as a number
 * that grows with time. Then it charges Polar Blast some times, which random
 * input hardly does. Usage: live_sounds ROM [steps] [placement] */
#include "cartridge.h"
#include "sound.h"
#include "stage.h"
#include <byward/machine.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    WessSequencer seq;
    unsigned peak, requests;
    /* The most copies at once of a sound that ends by itself, and of one
     * that has to be stopped. */
    struct { unsigned copies; int event; } most[2];
} Ear;
static signed char endless[1024]; /* 0 not known yet, 1 yes, -1 no */

static const struct { unsigned number, last; } route[] = {{0, 5}, {1, 9}, {3, 8}, {2, 6}, {5, 5}, {4, 10}, {8, 10}, {9, 9}};

static void hear(void *context, const Sound *s)
{
    Ear *e = context;
    ++e->requests;
    sound_apply(&e->seq, s);
}

/* Alone, a sound that never stops still plays after two minutes. */
static bool loops(const WessBank *bank, int event)
{
    static WessSequencer alone;
    if (event < 0 || event >= 1024) return false;
    if (!endless[event]) {
        wess_sequencer_init(&alone, bank, NULL, NULL);
        wess_play(&alone, event, 0);
        for (int i = 0; i < 120 * 120 && alone.activeSlots; ++i) wess_tick(&alone);
        endless[event] = alone.activeSlots ? 1 : -1;
    }
    return endless[event] > 0;
}

static unsigned looping(const Ear *e)
{
    unsigned found = 0;
    for (int i = 0; i < WESS_SLOTS; ++i) found += e->seq.slots[i].active && loops(e->seq.bank, e->seq.slots[i].event);
    return found;
}

static void listen(Ear *e, unsigned step)
{
    for (unsigned t = sound_tick(step, STAGE_HZ); t < sound_tick(step + 1, STAGE_HZ); ++t) wess_tick(&e->seq);
    if ((unsigned)e->seq.activeSlots > e->peak) e->peak = (unsigned)e->seq.activeSlots;
    for (int i = 0; i < WESS_SLOTS; ++i) {
        const WessSlot *a = &e->seq.slots[i];
        unsigned same = 0;
        for (int j = 0; a->active && j < WESS_SLOTS; ++j)
            same += e->seq.slots[j].active && e->seq.slots[j].event == a->event;
        if (!same) continue;
        const bool kind = loops(e->seq.bank, a->event);
        if (same > e->most[kind].copies) {
            e->most[kind].copies = same;
            e->most[kind].event = a->event;
        }
    }
}

/* Mostly walking and fighting, sometimes the menus. Held for a while each. */
static uint16_t input(unsigned *seed, unsigned step, uint16_t *held, unsigned *until)
{
    static const uint16_t pads[] = {0x2000, 0x2000, 0x2004, 0x2004, 0x8000, 0x1000, 0x4000, 0x3000, 0x2080, 0x2010,
                                    0x0080, 0x0010, 0x0020, 0x0040, 0x0008, 0, 0, 0x0800, 0x0100};
    if (step >= *until) {
        *seed = *seed * 1664525u + 1013904223u;
        *held = pads[(*seed >> 16) % (sizeof(pads) / sizeof(*pads))];
        *until = step + 2 + (*seed >> 24) % (*held & 0x900 ? 2 : 30);
    }
    return *held;
}

/* The charge plays a loop for as long as the button is held. Letting go stops
 * it by its event. Every round holds longer. */
static bool charge(const uint8_t *rom, const WessBank *bank, Ear *e)
{
    enum { UP_PUNCH = 0x10, LEFT = 0x8000, RIGHT = 0x2000 };
    static const uint16_t motion[] = {LEFT, 0, RIGHT, 0, LEFT, 0, LEFT}; /* the first only wakes the record of presses */
    Stage *stage = campaign_start(rom, ROM_SIZE, 9, 0, 2, CAMPAIGN_LIVE);
    bool ok = stage != NULL;
    memset(e, 0, sizeof(*e));
    wess_sequencer_init(&e->seq, bank, NULL, NULL);
    if (stage) stage_listen(stage, hear, e);
    unsigned step = 0;
    for (; ok && step < 600 && !(stage_state(stage)->player.action == 0x303 && !stage_state(stage)->lock); ++step) {
        ok = stage_step(stage, 0);
        listen(e, step);
    }
    for (unsigned round = 1; ok && round <= 6; ++round) {
        Machine *s = stage_machine(stage);
        const unsigned hold = 60 * round;
        unsigned before = looping(e), charging = 0, during = 0;
        put32(s, 0x8011200c, 0x7000);                              /* experience, which the stage limits */
        put16(s, word_at(s, 0x802c1ac0) + 0x656, 0xa6);            /* all of the ice */
        for (unsigned i = 0; ok && i < 26 + hold + 90; ++i, ++step) {
            const uint16_t pad = i < 21 ? motion[i / 3] : i < 26 + hold ? UP_PUNCH : 0;
            ok = stage_step(stage, pad);
            listen(e, step);
            const bool charged = stage_state(stage)->player.action == 0x1f;
            charging += charged;
            if (charged && looping(e) > during) during = looping(e);
        }
        printf("Polar Blast %u: %3u steps, loops %u, %u while charging, %u after\n", round, charging, before, during, looping(e));
        ok = ok && charging > hold && during == before + 1 && looping(e) == before;
    }
    stage_close(stage);
    return ok;
}

int main(int argc, char **argv)
{
    FILE *f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) return 2;
    fclose(f);
    const unsigned steps = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 2700;
    const int only = argc > 3 ? atoi(argv[3]) : -1;
    char error[128];
    WessBank bank;
    if (!wess_bank_load(&bank, rom, ROM_SIZE, &mkmsz_sounds, error, sizeof(error))) return 2;
    unsigned failures = 0, tested = 0;
    Ear *e = malloc(sizeof(*e));
    for (unsigned i = 0; e && i < sizeof(route) / sizeof(*route); ++i) {
        for (unsigned retry = 0; retry <= route[i].last; ++retry) {
            if (only >= 0 && (int)(route[i].number * 100 + retry) != only) continue;
            Stage *s = campaign_start(rom, ROM_SIZE, route[i].number, retry, 2, CAMPAIGN_LIVE);
            memset(e, 0, sizeof(*e));
            wess_sequencer_init(&e->seq, &bank, NULL, NULL);
            unsigned seed = route[i].number * 100 + retry, until = 0, step = 0;
            uint16_t held = 0;
            if (s) stage_listen(s, hear, e);
            for (; s && step < steps && !stage_state(s)->ended; ++step) {
                if (!stage_step(s, input(&seed, step, &held, &until))) break;
                listen(e, step);
            }
            const bool ran = s && !*stage_error(s);
            /* The game runs at most four copies of a loop, by separate tags. */
            const bool ok = ran && e->most[1].copies <= 4 && !e->seq.lost;
            printf("%u %2u steps %5u requests %4u peak %2u, %2u of event %3d, %2u of loop %3d, end %2d%s%s\n", route[i].number, retry,
                   step, e->requests, e->peak, e->most[0].copies, e->most[0].event, e->most[1].copies, e->most[1].event, e->seq.activeSlots, ok ? "" : " FAILED ",
                   s ? stage_error(s) : "");
            failures += !ok;
            ++tested;
            stage_close(s);
            fflush(stdout);
        }
    }
    if (e && only < 0 && !charge(rom, &bank, e)) ++failures;
    wess_bank_free(&bank);
    free(e);
    free(rom);
    printf("%u placements, %u failures\n", tested, failures);
    return failures != 0;
}
