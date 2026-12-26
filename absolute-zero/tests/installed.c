/* Private, launched in a disposable preference folder by installation.py.
 * Run the actual shell, desk, game and picture sampling in a fresh process.
 * There is no window here. GPU presentation is checked by the app itself. */
#include "shell.h"
#include "resources.h"
#include "cartridge.h"
#include <byward/diagnostics.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s: %s\n", __LINE__, #x, SDL_GetError()); return 1; } } while (0)
void draw_frame(Canvas *canvas, const void *frame) { (void)canvas; (void)frame; }

static int play(Play *game, const char *what, Stage *network)
{
    CHECK(game);
    Session session;
    session_open(&session);
    Frame frame = {0};
    int first = 0;
    bool moved = false;
    for (uint64_t i = 0; i < 840; ++i) {
        const uint64_t time = clock_ns(&session.clock, i);
        if (network && i == 640) {
            uint8_t found[sizeof(((Progress *)0)->collected)] = {4};
            CHECK(randomizer_ready(network));
            randomizer_empty(network, found);
            randomizer_cleared(network, 2);
            randomizer_receive(network, HERBS, -1);
            randomizer_received(network, 1);
        }
        if (network && i == 800) randomizer_kill(network);
        if (i == 500 || i == 685) CHECK(clock_input(&session.clock, (Input){time, PAD, RIGHTWARD, i == 500}));
        if (i == 544 || i == 610) CHECK(clock_input(&session.clock, (Input){time, PAD, RUN_BUTTON, i == 544}));
        if (i == 695 || i == 701) CHECK(clock_input(&session.clock, (Input){time, KEYS, HIGH_PUNCH, i == 695}));
        CHECK(play_advance(game, &session, clock_ns(&session.clock, i + 1), true, &frame));
        CHECK(frame.stage && !frame.stage->misses);
        if (i == 499) first = frame.stage->state->player.x;
        if (i > 500 && frame.stage->state->player.x != first) moved = true;
    }
    CHECK(moved && session.clock.tick == 840);
    const Clip *clip = play_clip(game);
    CHECK(clip && clip->info.ticks == 840 && (!network || clip->count == 5));
    CHECK(clip->info.simulation == (*clip->info.hero.id ? 2u : 1u));
    char path[40];
    SDL_snprintf(path, sizeof path, "check%d.azclip", clip->info.start.mode);
    CHECK(clip_store(clip, path));
    CHECK(diagnostics_export());
    printf("%s: 840 live ticks, digest %08x\n", what, session.digest);
    play_close(game);
    return 0;
}

int main(int argc, char **argv)
{
    CHECK((argc == 2 || argc == 3) && SDL_Init(SDL_INIT_GAMEPAD));
    static Shell shell;
    Profile p;
    profile_open(&p, SDL_strdup("./"));
    Options o = {.prefs = p.prefs};
    shell_open(&shell, NULL, NULL, &o, &p);
    Desk *d = &shell.desk;
    Hub *h = &d->hub;
    CHECK(shell.front.screen == SCREEN_MAIN && shell.rom && strstr(shell.rom, "mythologies.azr"));
    const bool legacy = !strcmp(argv[1], "watch-v1");
    const bool watch = legacy || !strcmp(argv[1], "watch");
    if (argc == 3 && !watch) {
        CHECK(!strcmp(argv[1], "independent") && !h->installed && !d->donor);
        desk_enter(d, HUB_SOUL);
        desk_import(d, argv[2]);
        CHECK(h->good && h->installed && d->donor && d->roster && d->roster->ready >= 28);
        CHECK(desk_install(d, argv[2]));
    }
    CHECK(!shell.temporary && h->installed && d->donor && strstr(d->donor, "trilogy.azr"));
    CHECK(shell.chime.clip[CUE_PICK] && shell.chime.clip[CUE_BACK] &&
          (shell.chime.frames[CUE_PICK] != shell.chime.frames[CUE_BACK] ||
           memcmp(shell.chime.clip[CUE_PICK], shell.chime.clip[CUE_BACK], 4 * shell.chime.frames[CUE_PICK])));
    if (watch) {
        /* Optional presentation rate for cold exchange between test builds.
         * The default installation test still observes each completed tick. */
        const int hz = argc == 3 ? SDL_atoi(argv[2]) : STAGE_HZ;
        CHECK(hz >= STAGE_HZ && hz <= 1000);
        for (int i = 0; i < 4; ++i) {
            char path[40];
            SDL_snprintf(path, sizeof path, "check%d.azclip", i);
            Clip *clip = clip_load(path);
            CHECK(clip && clip->info.ticks == 840 && (int)clip->info.start.mode == i);
            if (i == PLAY_STOCK) CHECK(!watch_open("absent.azr", NULL, NULL, clip, true) &&
                                       strstr(SDL_GetError(), "Install the game"));
            if (*clip->info.hero.id) {
                CHECK(clip->info.simulation == (legacy ? 1u : 2u));
                CHECK(clip->rules.extras.original_pools == legacy);
            } else CHECK(clip->info.simulation == 1);
            if (i == PLAY_RANDOMIZER) CHECK(!watch_open(shell.rom, NULL, d->roster, clip, true));
            Play *game = watch_open(shell.rom, d->donor, d->roster, clip, true);
            CHECK(game);
            Frame frame = {0};
            for (unsigned n = 0; ; ++n) {
                unsigned time = n * STAGE_HZ;
                unsigned tick = clip_first(clip) + 1 + time / (unsigned)hz;
                if (tick > clip->info.ticks) break;
                double alpha = argc == 3 ? (double)(time % (unsigned)hz) / hz : 1;
                CHECK(watch_reach(game, tick, alpha, &frame));
                CHECK(frame.stage && !frame.stage->misses && frame.stage->state->step == tick);
            }
            printf("%s sim %u at %d Hz: %u checks matched, last %08x\n", path, clip->info.simulation, hz,
                   clip->info.ticks - clip_first(clip),
                   clip->check[(clip->info.ticks - 1) % CLIP_WINDOW]);
            play_close(game);
            clip_free(clip);
        }
    }
    if (!strcmp(argv[1], "play")) {
        CHECK(diagnostics_open("./", "private installation check"));
        desk_enter(d, HUB_TALE);
        CHECK(!play(desk_tell(d, shell.rom, true), "Story", NULL));
        desk_enter(d, HUB_SOUL);
        desk_import(d, d->donor);
        printf("SOUL %s\n", h->notice);
        CHECK(h->good && d->roster && d->roster->ready >= 28);
        int at = roster_find(d->roster, "cyrax");
        CHECK(at >= 0);
        h->tale.value[CHOICE_FIGHTER] = at + 1;
        CHECK(!play(desk_tell(d, shell.rom, true), "Cyrax", NULL));
        desk_return(d, NULL);
        desk_enter(d, HUB_HOME);
        h->draft.value[CHOICE_TOASTY] = h->draft.value[CHOICE_VOICE] = 1;
        SDL_strlcpy(h->draft.seed, "Atlas V", sizeof h->draft.seed);
        Play *game = NULL;
        desk_serve(d, HUB_BEGIN, shell.rom, true, &game);
        CHECK(h->have_run && desk_serve(d, HUB_ENTER, shell.rom, true, &game) && game);
        size_t bytes;
        const uint8_t *data = randomizer_image(d->engine, &bytes);
        CHECK(data && bytes >= ROM_SIZE && data[0x9798cb] == 0x44);
        CHECK(memcmp(data + 0xf6b5d0, d->rom + 0xf6b5d0, 0x820));
        CHECK(memcmp(data + 0xf6bdf0, d->rom + 0xf6bdf0, 0x1a20));
        CHECK(!play(game, "Randomizer with Trilogy sound events", NULL));
        desk_return(d, NULL);

        /* A disconnected seat. Server and generator tests run separately. */
        desk_enter(d, HUB_NET);
        Lobby *l = &d->lobby;
        Client *client = &l->link.client;
        client->slot = 1;
        client->rules = (ApRules){.seed = "0123456789ABCDEF", .required = 7, .difficulty = 2,
                                  .lives = 5, .continues = 3, .amnesty = 1};
        for (unsigned i = 0; i < POWERS; ++i) client->rules.order[i] = (uint8_t)i;
        seat_new(&l->seat, client, "localhost");
        RunOptions run;
        seat_options(&l->seat, &run);
        CHECK(plan_make(&run.plan, &h->plan));
        h->run = l->seat.run;
        seat_choices(&l->seat, &h->rules);
        h->stage = 0;
        CHECK(h->linked && desk_serve(d, HUB_ENTER, shell.rom, true, &game) && game);
        CHECK(!play(game, "Archipelago offline seat", d->live));
    }
    shell_close(&shell);
    diagnostics_close();
    SDL_Quit();
    return 0;
}
