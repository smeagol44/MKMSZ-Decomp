/* Private. Run in a disposable directory. Feed the same logical controls
 * as live play, including the story lead-in that the stock tape omits. */
#include "play.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %d %s: %s\n", __LINE__, #x, SDL_GetError()); return 1; } } while (0)

static int capture(const char *rom)
{
    Play *game = campaign_open(rom, "./", false, true, 0, 0, 2, false);
    CHECK(game);
    Session session;
    session_open(&session);
    Frame f = {0};
    unsigned tape = 0, entered = 0, previous = 0;
    uint64_t start = SDL_GetTicksNS();
    for (unsigned i = 0; i < 6600; ++i) {
        unsigned mask = campaign_pad(tape);
        for (unsigned bit = 1; bit <= INVENTORY_BUTTON; bit *= 2) {
            unsigned button = play_buttons(bit);
            if (button & (previous ^ mask))
                CHECK(clock_input(&session.clock, (Input){clock_ns(&session.clock, i), PAD, bit, !!(mask & button)}));
        }
        previous = mask;
        CHECK(play_advance(game, &session, clock_ns(&session.clock, i + 1), true, &f));
        const StageState *v = f.stage->state;
        if (tape || v->selector) ++tape;
        /* The reference route and live randomness part ways. Here the
         * player runs out of lives. The game reports -1 at the continue
         * screen, which must not leak into the gallery's stage index. */
        if (v->stage == -1 && !entered) {
            entered = i + 1;
            printf("transition to %d at %u, tape %u\n", v->stage, entered, tape);
        }
        if (entered && i == entered + 120) {
            CHECK(clip_store(play_clip(game), "transition.azclip"));
            break;
        }
    }
    const Clip *c = play_clip(game);
    CHECK(entered && c && c->info.ticks == entered + 121);
    printf("%u live ticks, %.2f ms, %zu bytes allocated by recorder\n", c->info.ticks,
           (double)(SDL_GetTicksNS() - start) / 1e6, sizeof *c + c->capacity * sizeof *c->pad);
    /* A user restart begins a new entry even if the clock keeps running. */
    CHECK(clock_input(&session.clock, (Input){session.now, KEYS, RESTART_BUTTON, true}));
    CHECK(play_advance(game, &session, clock_ns(&session.clock, session.clock.tick + 1), true, &f));
    CHECK(play_clip(game)->info.ticks == 1);
    play_close(game);
    return 0;
}

static int review(const char *rom)
{
    Clip *c = clip_load("transition.azclip");
    CHECK(c);
    Play *p = watch_open(rom, NULL, NULL, c, false);
    CHECK(p);
    Frame frame = {0};
    uint64_t start = SDL_GetTicksNS();
    CHECK(watch_reach(p, clip_first(c), 1, &frame));
    printf("prepared %u hidden steps in %.2f ms\n", clip_first(c), (double)(SDL_GetTicksNS() - start) / 1e6);
    unsigned changes = 0;
    int stage = 0;
    for (unsigned i = clip_first(c) + 1; i <= c->info.ticks; ++i) {
        CHECK(watch_reach(p, i, 1, &frame));
        if (frame.stage->state->stage != stage) {
            ++changes;
            stage = frame.stage->state->stage;
        }
    }
    CHECK(changes == 1 && stage == -1 && c->info.stage == 0);
    play_close(p);
    clip_free(c);
    return 0;
}

int main(int argc, char **argv)
{
    CHECK(argc == 3 && (!strcmp(argv[2], "record") || !strcmp(argv[2], "watch")));
    return !strcmp(argv[2], "record") ? capture(argv[1]) : review(argv[1]);
}
