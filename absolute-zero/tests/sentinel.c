/* Private. Play the Jax approach through Session, Play and SOUL. A test
 * can corrupt ONE animation entry to exercise the controlled error path.
 * No fault injection or cartridge modifications in the shipped program. */
#include "play.h"
#include "resources.h"
#include "cartridge.h"
#include "character.h"
#include "extension.h"
#include "extract.h"
#include "run.h"
#include <byward/diagnostics.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s: %s\n", __LINE__, #x, SDL_GetError()); return 1; } } while (0)

typedef struct {
    uint8_t *rom;
    Randomizer *engine;
    Stage *stage;
} Fixture;

static Stage *checkpoint(void *context, CampaignSave *save)
{
    (void)save;
    Fixture *f = context;
    Stage *s = randomizer_tell(f->engine, 2, NULL, false);
    if (!s || *stage_error(s)) return s;
    const Extension *story = stage_extension(stage_machine(s));
    stage_close(s);
    f->stage = campaign_extend(f->rom, ROM_SIZE, 0, 2, 2, NULL, false, story);
    return f->stage;
}

static unsigned input(unsigned tick)
{
    if (tick >= 180 && tick < 357) return LEFTWARD;
    static const unsigned combo[] = {HIGH_PUNCH, HIGH_PUNCH, LOW_PUNCH, LOW_PUNCH, RIGHTWARD | HIGH_PUNCH};
    unsigned at = tick - 361;
    return at / 5 < SDL_arraysize(combo) && at % 5 < 2 ? combo[at / 5] : 0;
}

int main(int argc, char **argv)
{
    CHECK(argc == 4 && diagnostics_open("./", "Sentinel private fixture"));
    Fixture f = {.rom = resources_load(argv[1], MYTHOLOGIES)};
    char error[SOUL_REASON];
    Character *jax = character_open(argv[2], error);
    CHECK(f.rom && jax);
    Extras extras = {.character = jax, .outfit = {0, 60}};
    f.engine = randomizer_open(f.rom, NULL, &extras, error, sizeof error);
    CHECK(f.engine);
    PlaySource source = {.context = &f, .open = checkpoint,
                         .start = {PLAY_STORY, 0, 2, 2, false, extract_find("jax") + 1, 0}};
    Play *game = play_from(argv[1], NULL, &source, true);
    CHECK(game);
    bool corrupt = !strcmp(argv[3], "error"), stopped = false;
    bool overflow = !strcmp(argv[3], "overflow");
    Session run;
    session_open(&run);
    unsigned held = 0;
    Frame frame = {0};
    for (unsigned i = 0; i < (overflow ? 1560u : 840u); ++i) {
        const unsigned now = overflow ? (i & 1 ? BLOCK_BUTTON : 0) : input(i);
        for (unsigned bit = 1; bit <= LOW_PUNCH; bit *= 2) {
            if ((now ^ held) & bit)
                CHECK(clock_input(&run.clock, (Input){clock_ns(&run.clock, i), PAD, bit, (now & bit) != 0}));
        }
        held = now;
        if (corrupt && i == 379) put32(stage_machine(f.stage), 0x8021b988, 0x10000000);
        if (!play_advance(game, &run, clock_ns(&run.clock, i + 1), true, &frame)) {
            CHECK(corrupt && i == 385 && strstr(SDL_GetError(), "address 9021b910"));
            stopped = true;
            break;
        }
    }
    CHECK(stopped == corrupt);
    if (!stopped) CHECK(diagnostics_export());
    SDL_SetError("private-token");
    play_close(game);
    randomizer_close(f.engine);
    character_close(jax);
    SDL_free(f.rom);
    diagnostics_close();
    return 0;
}
