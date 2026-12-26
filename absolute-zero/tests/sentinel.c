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

static unsigned input(unsigned tick, int string)
{
    if (tick >= 180 && tick < 357) return LEFTWARD;
    static const unsigned combo[][7] = {
        {HIGH_PUNCH, HIGH_PUNCH, LOW_PUNCH, LOW_PUNCH, RIGHTWARD | HIGH_PUNCH},
        {HIGH_KICK, HIGH_KICK, RIGHTWARD | HIGH_KICK},
        {HIGH_KICK, HIGH_KICK, DOWNWARD | HIGH_PUNCH, HIGH_PUNCH, LOW_PUNCH, LOW_PUNCH, RIGHTWARD | HIGH_PUNCH}};
    unsigned at = tick - 361;
    return at / 5 < SDL_arraysize(combo[0]) && at % 5 < 2 ? combo[string][at / 5] : 0;
}

static int review(const char *rom, const char *path)
{
    RosterMember member = {0};
    SDL_strlcpy(member.file.id, "jax", SOUL_ID);
    SDL_strlcpy(member.file.path, path, sizeof member.file.path);
    Roster roster = {&member, 1, 1};
    static const unsigned rates[] = {60, 144, 240};
    for (unsigned r = 0; r < SDL_arraysize(rates); ++r) {
        Clip *c = clip_load(r == 0 ? "early.azclip" : "long.azclip");
        CHECK(c && c->info.ticks == (r == 0 ? 402u : 680u));
        CHECK(clip_first(c) == (r == 0 ? 0u : 230u));
        CHECK(!watch_open(rom, NULL, NULL, c, true));
        c->rules.hero.digest ^= 1;
        CHECK(!watch_open(rom, NULL, &roster, c, true));
        c->rules.hero.digest ^= 1;
        Play *p = watch_open(rom, NULL, &roster, c, r != 1);
        CHECK(p && !play_clip(p));
        Frame frame = {0};
        uint64_t begin = SDL_GetTicksNS();
        CHECK(watch_reach(p, clip_first(c), 1, &frame));
        printf("prefix %u %.2f ms\n", clip_first(c), (double)(SDL_GetTicksNS() - begin) / 1e6);
        const unsigned hz = rates[r];
        for (unsigned n = 0; ; ++n) {
            const unsigned tick = clip_first(c) + 1 + 30 * n / hz;
            if (tick > c->info.ticks) break;
            CHECK(watch_reach(p, tick, (double)(30 * n % hz) / hz, &frame));
            CHECK(frame.stage && frame.stage->state->step == tick);
        }
        play_close(p);
        c->check[clip_first(c) % CLIP_WINDOW] ^= 1;
        p = watch_open(rom, NULL, &roster, c, true);
        CHECK(p && !watch_reach(p, clip_first(c) + 1, 1, &frame) && strstr(SDL_GetError(), "out of sync"));
        play_close(p);
        clip_free(c);
    }
    return 0;
}

int main(int argc, char **argv)
{
    CHECK(argc == 4);
    if (!strcmp(argv[3], "review")) return review(argv[1], argv[2]);
    CHECK(diagnostics_open("./", "Sentinel private fixture"));
    int string = !strcmp(argv[3], "kicks") ? 1 : !strcmp(argv[3], "extended") ? 2 : 0;
    Fixture f = {.rom = resources_load(argv[1], MYTHOLOGIES)};
    char error[SOUL_REASON];
    Character *jax = character_open(argv[2], error);
    CHECK(f.rom && jax);
    Extras extras = {.character = jax, .outfit = {0, 60}};
    f.engine = randomizer_open(f.rom, NULL, &extras, error, sizeof error);
    CHECK(f.engine);
    ClipRules rules = {.extras = extras};
    SoulEntry entry = {0};
    SDL_strlcpy(entry.path, argv[2], sizeof entry.path);
    CHECK(clip_actor(&rules.hero, &entry));
    PlaySource source = {.context = &f, .open = checkpoint, .rules = &rules,
                         .start = {PLAY_STORY, 0, 2, 2, false, extract_find("jax") + 1, 0}};
    Play *game = play_from(argv[1], NULL, &source, true);
    CHECK(game);
    bool corrupt = !strcmp(argv[3], "error"), stopped = false;
    bool overflow = !strcmp(argv[3], "overflow");
    Session run;
    session_open(&run);
    ClipWriter *writers[2] = {0};
    unsigned held = 0;
    Frame frame = {0};
    for (unsigned i = 0; i < (overflow ? 1560u : 840u); ++i) {
        const unsigned now = overflow ? (i & 1 ? BLOCK_BUTTON : 0) : input(i, string);
        for (unsigned bit = 1; bit <= INVENTORY_BUTTON; bit *= 2) {
            if ((now ^ held) & bit)
                CHECK(clock_input(&run.clock, (Input){clock_ns(&run.clock, i), PAD, bit, (now & bit) != 0}));
        }
        held = now;
        if (!corrupt && !overflow && (i == 402 || i == 680))
            CHECK(clip_store(play_clip(game), i == 402 ? "early.azclip" : "long.azclip"));
        if (!corrupt && !overflow && i == 390) {
            CHECK(clock_input(&run.clock, (Input){clock_ns(&run.clock, i), KEYS, SAVE_REPLAY_BUTTON, true}));
        }
        if (corrupt && i == 379) put32(stage_machine(f.stage), 0x8021b988, 0x10000000);
        if (!play_advance(game, &run, clock_ns(&run.clock, i + 1), true, &frame)) {
            CHECK(corrupt && i == 385 && strstr(SDL_GetError(), "address 9021b910"));
            stopped = true;
            break;
        }
        if (!overflow && i >= 361 && i < 396) {
            const Clip *clip = play_clip(game);
            CHECK(clip && clip->info.ticks == i + 1 && clip->pad[i] == play_buttons(now));
        }
        bool request = play_requested_clip(game);
        CHECK(request == (!overflow && i == 390));
        if (request) {
            for (unsigned n = 0; n < 2; ++n) {
                uint64_t start = SDL_GetTicksNS();
                writers[n] = clip_write(play_clip(game), "replays/", frame.stage->queue);
                CHECK(writers[n]);
                printf("save snapshot %.2f ms\n", (double)(SDL_GetTicksNS() - start) / 1e6);
            }
        }
    }
    CHECK(stopped == corrupt);
    if (!stopped) CHECK(diagnostics_export());
    SDL_SetError("private-token");
    play_close(game);
    if (!overflow && !corrupt) for (unsigned i = 0; i < 2; ++i) {
        bool ok;
        CHECK(clip_finished(writers[i], true, &ok) && ok);
    }
    randomizer_close(f.engine);
    character_close(jax);
    SDL_free(f.rom);
    diagnostics_close();
    return 0;
}
