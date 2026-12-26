/* Private, launched in a disposable preference folder by installation.py.
 * Run the actual shell, desk, game and picture sampling in a fresh process.
 * There is no window here. GPU presentation is checked by the app itself. */
#include "shell.h"
#include "sound.h"
#include "resources.h"
#include "cartridge.h"
#include <byward/diagnostics.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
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

static void settle(Front *f)
{
    for (int i = 0; i < 40; ++i) front_tick(f, 1.f / 60);
}

static void button(Shell *s, SDL_GamepadButton which)
{
    SDL_Event e = {.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN};
    e.gbutton.button = (uint8_t)which;
    e.gbutton.down = true;
    shell_event(s, &e);
    e.type = SDL_EVENT_GAMEPAD_BUTTON_UP;
    e.gbutton.down = false;
    shell_event(s, &e);
}

/* A separate native-only exchange clip exercises the new command path
 * without requiring any donor roster on the receiving machine. */
static int combat_clip(Shell *s)
{
    Play *p = play_training(s->rom, s->desk.roster, true);
    CHECK(p);
    Session session;
    session_open(&session);
    Frame frame = {0};
    TrainingEdit edit = {.lesson = lesson_defaults(), .reset = true};
    unsigned held = 0;
    for (unsigned i = 0; i < 900; ++i) {
        unsigned next = 0, tick = i % 300;
        if (!tick) {
            edit.lesson.hero = i == 0 ? 0x1d : i == 300 ? 0x1c : 0x1b;
            edit.lesson.enemy_health = ORDINARY;
            CHECK(play_configure(p, edit));
        }
        if (i < 600) {
            if (tick < 180 && !(tick % 3)) next = HIGH_PUNCH;
            if (tick == 240) next = UPWARD;
        } else {
            if (tick == 12) next = RUN_BUTTON | LOW_PUNCH;
            if (tick == 110) next = RUN_BUTTON | HIGH_KICK;
            if (tick == 200) next = RIGHTWARD | RUN_BUTTON | HIGH_PUNCH;
        }
        for (unsigned bit = 1; bit <= LOW_KICK; bit <<= 1) {
            if ((held ^ next) & bit)
                CHECK(clock_input(&session.clock, (Input){clock_ns(&session.clock, i), PAD, bit, (next & bit) != 0}));
        }
        held = next;
        CHECK(play_advance(p, &session, clock_ns(&session.clock, i + 1), true, &frame));
        CHECK(frame.stage && !frame.stage->misses && !play_ended(p));
        const StageState *v = frame.stage->state;
        CHECK(v->player.kind == edit.lesson.hero);
        if (i < 600 && tick == 250) CHECK(v->player.action == 0x30a && v->player.y < 0);
        if (tick == 299) CHECK(v->player.action == 0x303 && !v->player.y);
        if (i == 697) CHECK(v->enemies[0].health == 65);
        if (i == 785) CHECK(v->enemies[0].health == 45);
        if (i == 899) CHECK(v->player.x > v->enemies[0].x);
    }
    const Clip *c = play_clip(p);
    CHECK(c && c->info.simulation == TRAINING_NOW && c->count == 3 && c->info.ticks == 900);
    CHECK(clip_store(c, "combat.azclip"));
    play_close(p);
    puts("Native punches, jumps, Burst, throw and crossover recorded");
    return 0;
}

static int repetitions(Shell *s)
{
    Play *p = play_training(s->rom, s->desk.roster, true);
    CHECK(p);
    Session session;
    session_open(&session);
    Frame f = {0};
    bool grabbed = false, defeated = false, revived = false;
    TrainingEdit edit = {.lesson = lesson_defaults()};
    for (unsigned i = 0; i < 640; i++) {
        const uint64_t time = clock_ns(&session.clock, i);
        if (i == 18 || i == 32) CHECK(clock_input(&session.clock, (Input){time, PAD, RIGHTWARD, i == 18}));
        if (i == 36 || i == 38) CHECK(clock_input(&session.clock, (Input){time, PAD, LOW_PUNCH, i == 36}));
        if (i == 42) {
            CHECK(grabbed);
            edit.lesson.player_health = ORDINARY;
            edit.lesson.behavior = ATTACKING;
            edit.reset = true;
            CHECK(play_configure(p, edit));
        }
        if (i >= 480 && i % 10 == 0) {
            CHECK(revived);
            edit.lesson.hero = i % 20 ? 9 : 0x1c;
            edit.lesson.enemy = i % 20 ? 0x1b : SCORPION;
            edit.drop = 2;
            edit.reset = false;
            CHECK(play_configure(p, edit));
        }
        CHECK(play_advance(p, &session, clock_ns(&session.clock, i + 1), true, &f));
        CHECK(f.stage && !f.stage->misses && !play_ended(p));
        const StageState *v = f.stage->state;
        const Fighters *pair = play_fighters(p);
        if (i < 42 && v->player.action == 0x504) grabbed = true;
        if (i == 42) CHECK(v->step == 43 && v->player.action != 0x504);
        if (!v->player.health) defeated = true;
        if (defeated && v->step == 43 && v->player.health == 166) revived = true;
        if (i >= 480 && i % 10 == 0) {
            CHECK(v->step == 43 && pair->drops == 1 && pair->items.occupied == 1);
            CHECK(v->player.kind == edit.lesson.hero && v->enemies[0].kind == edit.lesson.enemy);
        }
    }
    const Clip *c = play_clip(p);
    Play *reader = watch_open(s->rom, NULL, s->desk.roster, c, true);
    CHECK(reader && watch_reach(reader, c->info.ticks, 1, &f));
    play_close(reader);
    play_close(p);
    puts("Interrupted throw, KO recovery, 16 replacements and replay passed");
    return 0;
}

static int train(Shell *s)
{
    Front *f = &s->front;
    const Roster *r = s->desk.roster;
    int jax = roster_find(r, "jax");
    CHECK(jax >= 0 && f->hub->tale.roster == r);
    settle(f);
    button(s, SDL_GAMEPAD_BUTTON_SOUTH);
    settle(f);
    CHECK(f->screen == SCREEN_PLAY);
    for (int i = 0; i < 3; ++i) button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    CHECK(f->rows[f->selected].item == ITEM_TRAINING);
    button(s, SDL_GAMEPAD_BUTTON_SOUTH);
    for (int i = 0; i < 4; i++) settle(f);
    CHECK(front_take(f) == REQUEST_LOAD && f->practice.active);
    Play *game = play_training(s->rom, r, false);
    CHECK(game && play_rate(game) == 30);
    f->loaded = true;
    for (int i = 0; i < 5; i++) settle(f);
    CHECK(front_take(f) == REQUEST_START && f->screen == SCREEN_GAME);
    Session session;
    session_open(&session);
    Frame frame = {0};
    for (unsigned i = 0; i < 730; ++i) {
        const uint64_t time = clock_ns(&session.clock, i);
        if (i == 25 || i == 395 || i == 485 || i == 632) {
            shell_pause(s, game, true);
            settle(f);
            CHECK(f->screen == SCREEN_PAUSE && f->count == 14);
            if (i == 25) {
                CHECK(f->practice.lesson.enemy == MONK && !f->practice.lesson.behavior);
                button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
                for (unsigned k = 0; k < native_count && f->practice.lesson.hero != 0x1b; ++k)
                    button(s, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
                CHECK(f->practice.lesson.hero == 0x1b && f->count == 15);
                for (int j = 1; j < 12; ++j) button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
                CHECK(f->rows[f->selected].item == ITEM_NATIVE_MOVES);
                button(s, SDL_GAMEPAD_BUTTON_SOUTH);
                CHECK(f->practice.moves && f->count == 9 && !strcmp(f->rows[1].label, "Burst"));
                CHECK(!strcmp(f->rows[5].value, "Forward + Run + LP"));
                button(s, SDL_GAMEPAD_BUTTON_EAST);
                CHECK(!f->practice.moves && f->rows[f->selected].item == ITEM_NATIVE_MOVES);
                for (int j = 12; j > 1; --j) button(s, SDL_GAMEPAD_BUTTON_DPAD_UP);
                for (unsigned k = 0; k < native_count && f->practice.lesson.hero != SUB_ZERO; ++k)
                    button(s, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
                CHECK(f->practice.lesson.hero == SUB_ZERO && f->count == 14);
                for (int j = 1; j < 8; ++j) button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
                CHECK(f->rows[f->selected].item == ITEM_DROP);
                button(s, SDL_GAMEPAD_BUTTON_SOUTH);
            } else if (i == 395) {
                for (int j = 1; j <= 7; ++j) {
                    button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
                    if (j <= 2) {
                        for (unsigned k = 0; k <= native_count + r->ready && strcmp(f->rows[j].value, r->member[jax].file.name); ++k)
                            button(s, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
                        CHECK(!strcmp(f->rows[j].value, r->member[jax].file.name));
                    } else if (j == 3) {
                        button(s, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
                        CHECK(f->practice.lesson.behavior == PLAYER_TWO);
                        button(s, SDL_GAMEPAD_BUTTON_DPAD_LEFT);
                    } else button(s, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
                }
                button(s, SDL_GAMEPAD_BUTTON_START);
            } else if (i == 485) {
                for (int j = 0; j < 7; ++j) button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
                button(s, SDL_GAMEPAD_BUTTON_DPAD_RIGHT);
                button(s, SDL_GAMEPAD_BUTTON_EAST);
            } else {
                for (int j = 0; j < 11; ++j) button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
                CHECK(f->rows[f->selected].item == ITEM_DEFAULT_TRAINING);
                button(s, SDL_GAMEPAD_BUTTON_SOUTH);
            }
            CHECK(shell_step(s, game) == REQUEST_RESUME);
            shell_pause(s, game, false);
        }
        if (i == 32 || i == 34) CHECK(clock_input(&session.clock, (Input){time, PAD, USE_BUTTON, i == 32}));
        if (i == 421 || i == 422) CHECK(clock_input(&session.clock, (Input){time, PAD, QUICK_RESET_BUTTON, i == 421}));
        if (i == 550 || i == 551) CHECK(clock_input(&session.clock, (Input){time, KEYS, SAVE_REPLAY_BUTTON, i == 550}));
        CHECK(play_advance(game, &session, clock_ns(&session.clock, i + 1), true, &frame));
        const Fighters *pair = play_fighters(game);
        CHECK(frame.stage && !frame.stage->misses && pair && !play_ended(game));
        CHECK(play_requested_clip(game) == (i == 550));
        if (i == 60) CHECK(!pair->items.occupied && frame.stage->state->slots[3] == 1);
        if (i == 395 || i == 421) CHECK(play_rate(game) == 60 && pair->lesson.behavior == ATTACKING && frame.stage->state->step == 43);
        if (i == 485) CHECK(play_rate(game) == 15 && frame.stage->state->step > 43);
        if (i == 632) CHECK(play_rate(game) == 30 && pair->lesson.enemy == MONK && !pair->drops && frame.stage->state->slots[3] < 0);
    }
    const Clip *c = play_clip(game);
    CHECK(c && c->info.simulation == TRAINING_NOW && c->count == 5 && c->info.ticks == 730);
    CHECK(clip_store(c, "training.azclip"));
    play_close(game);
    shell_return(s, NULL);
    CHECK(f->screen == SCREEN_MAIN && !f->practice.active);
    puts("Training: gamepad menu, inventory, Jax mirror, reset, three speeds and replay capture");
    return 0;
}

static int review_training(Shell *s)
{
    Clip *clip = clip_load("training.azclip");
    CHECK(clip && clip->count == 5 && clip->info.simulation == TRAINING_NOW);
    Frame frame = {0};
    Play *p = watch_open(s->rom, NULL, s->desk.roster, clip, false);
    CHECK(p);
    for (unsigned i = 1; i <= clip->info.ticks; ++i) CHECK(watch_reach(p, i, .5, &frame));
    CHECK(play_rate(p) == 30 && frame.stage && !frame.stage->misses);
    play_close(p);
    clip->events[1].edit.rival.digest ^= 1;
    p = watch_open(s->rom, NULL, s->desk.roster, clip, true);
    CHECK(p && !watch_reach(p, 410, 1, &frame) && strstr(SDL_GetError(), "changed"));
    play_close(p);
    clip->events[1].edit.rival.digest ^= 1;
    clip->events[0].edit.drop = 0;
    p = watch_open(s->rom, NULL, s->desk.roster, clip, true);
    CHECK(p && !watch_reach(p, 300, 1, &frame) && strstr(SDL_GetError(), "out of sync"));
    play_close(p);
    clip_free(clip);
    puts("Training: 450 checks after cold load, changed opponent and altered prefix rejected");
    return 0;
}

/* Both inputs are timestamped independently. Simultaneous HP is a tap
 * shorter than one tick, following mirrored back-forward commands. */
static int local_training(Shell *s)
{
    const Roster *r = s->desk.roster;
    int jax = roster_find(r, "jax");
    CHECK(jax >= 0);
    Play *game = play_training(s->rom, r, true);
    CHECK(game);
    Session run;
    session_open(&run);
    Frame frame = {0};
    Front *f = &s->front;
    f->practice = (PracticeMenu){.active = true, .lesson = lesson_defaults(), .enemy = 1};
    shell_pause(s, game, true);
    settle(f);
    f->selected = 3;
    front_nav(f, NAV_LEFT);
    CHECK(f->practice.lesson.behavior == PLAYER_TWO);
    if (!local_id(s->local) && !local_id(s->local + 1)) {
        front_nav(f, NAV_BACK);
        CHECK(shell_step(s, game) == REQUEST_NONE && *f->notice);
        for (int i = 0; i < f->count; i++) if (f->rows[i].item == ITEM_DEVICE && f->rows[i].number == 1)
            f->selected = i;
        front_nav(f, NAV_RIGHT);
        CHECK(shell_step(s, game) == REQUEST_NONE && s->local[1].keyboard);
    }
    f->practice.hero = f->practice.enemy = native_count + (unsigned)jax;
    f->practice.lesson.enemy = SCORPION;
    f->practice.lesson.energy = f->practice.lesson.second_energy = ORDINARY;
    f->practice.lesson.player_health = f->practice.lesson.enemy_health = ORDINARY;
    front_nav(f, NAV_BACK);
    CHECK(shell_step(s, game) == REQUEST_RESUME);
    shell_pause(s, game, false);
    for (unsigned i = 0; i < 540; ++i) {
        const uint64_t ns = clock_ns(&run.clock, i);
        for (int side = 0; side < 2; side++) {
            Clock *clock = side ? &run.second : &run.clock;
            const unsigned back = side ? RIGHTWARD : LEFTWARD, forward = side ? LEFTWARD : RIGHTWARD;
            if (!side && (i == 10 || i == 18)) CHECK(clock_input(clock, (Input){ns, KEYS, back, i == 10}));
            if (i == 23 || i == 25) CHECK(clock_input(clock, (Input){ns, KEYS, back, i == 23}));
            if (i == 26 || i == 28) CHECK(clock_input(clock, (Input){ns, KEYS, forward, i == 26}));
            if (i == 29) {
                CHECK(clock_input(clock, (Input){ns + 100, KEYS, HIGH_PUNCH, true}));
                CHECK(clock_input(clock, (Input){ns + 200, KEYS, HIGH_PUNCH, false}));
            }
        }
        if (i == 90 || i == 91) CHECK(clock_input(&run.second, (Input){ns, PAD, QUICK_RESET_BUTTON, i == 90}));
        if (i == 112 || i == 113) CHECK(clock_input(&run.second, (Input){ns, PAD, UPWARD, i == 112}));
        if (i == 531 || i == 532) CHECK(clock_input(&run.second, (Input){ns, PAD, SAVE_REPLAY_BUTTON, i == 531}));
        CHECK(play_advance(game, &run, clock_ns(&run.clock, i + 1), true, &frame));
        CHECK(frame.local && !frame.stage->misses && play_requested_clip(game) == (i == 531));
        if (i == 42) {
            CHECK(frame.players[0].energy < 166 && frame.players[0].energy == frame.players[1].energy);
            CHECK(frame.players[0].hp == 150 && frame.players[1].hp == 150);
        }
        if (i == 90) CHECK(frame.stage->state->step == 43 && frame.players[0].hp == 166);
        if (i == 120) CHECK(frame.stage->state->enemies[0].y < 0 && !frame.stage->state->player.y);
        if (i == 200) CHECK(frame.stage->queue->mark[0].shown && frame.stage->queue->mark[1].shown);
    }
    const Clip *clip = play_clip(game);
    CHECK(clip && clip->info.local && clip->pad[29] == 0x100010 && clip->count == 2 && clip_store(clip, "local.azclip"));
    play_close(game);
    Clip *saved = clip_load("local.azclip");
    CHECK(saved && saved->info.local && saved->info.hero.digest == saved->info.rival.digest);
    Play *watch = watch_open(s->rom, NULL, r, saved, true);
    CHECK(watch && watch_reach(watch, 540, .25, &frame));
    play_close(watch);
    saved->pad[112] ^= 0x10000000;
    watch = watch_open(s->rom, NULL, r, saved, true);
    CHECK(watch && !watch_reach(watch, 540, 1, &frame) && strstr(SDL_GetError(), "out of sync"));
    play_close(watch);
    clip_free(saved);
    /* A drop in human practice goes to P2's own belt. Use does not
     * open the single-player inventory or consume P1's items. */
    Play *practice = play_training(s->rom, r, true);
    TrainingEdit edit = {.lesson = lesson_defaults(), .drop = VS_ARMOR};
    edit.lesson.enemy = SUB_ZERO;
    edit.lesson.behavior = PLAYER_TWO;
    CHECK(practice && play_configure(practice, edit));
    session_open(&run);
    for (unsigned i = 0; i < 100; i++) {
        const uint64_t ns = clock_ns(&run.clock, i);
        if (i == 3 || i == 11) CHECK(clock_input(&run.second, (Input){ns, KEYS, LEFTWARD, i == 3}));
        if (i == 12 || i == 13 || i == 20 || i == 21)
            CHECK(clock_input(&run.second, (Input){ns, KEYS, USE_BUTTON, !(i & 1)}));
        if (i == 45 || i == 70) {
            edit.lesson.behavior = i == 45 ? STILL : PLAYER_TWO;
            edit.drop = 0;
            CHECK(play_configure(practice, edit));
        }
        CHECK(play_advance(practice, &run, clock_ns(&run.clock, i + 1), true, &frame));
        CHECK(frame.local == (i < 45 || i >= 70));
        if (i == 14) CHECK(!frame.duel.pickup && frame.duel.bag[1].count == 1 && !frame.duel.bag[0].count);
        if (i == 21) CHECK(frame.duel.bag[1].armor && !frame.duel.bag[0].armor && !frame.stage->state->inventory);
        if (i == 75) CHECK(!frame.duel.bag[1].armor);
    }
    watch = watch_open(s->rom, NULL, r, play_clip(practice), true);
    CHECK(watch && watch_reach(watch, 100, 1, &frame));
    play_close(watch);
    play_close(practice);
    puts("P2 join, Jax trade, two meters, P2 reset, jump and replay with altered second input rejected");
    return 0;
}

/* Exercise the real controllers in an installed room. Only the initial
 * placement, launch velocity and the time to the next stroke are fixtures. */
typedef struct { unsigned screams[2], impact, crush, hit, grab; } Heard;

static void heard(void *context, const Sound *e)
{
    Heard *h = context;
    if (e->kind != SOUND_PLAY) return;
    if (e->event == 71 && (e->tag == 2 || e->tag == 3)) h->screams[e->tag-2]++;
    if (e->event == 487) h->impact++;
    if (e->event == 46) h->crush++;
    if (e->event == 92) h->hit++;
    if (e->event == 6) h->grab++;
}

static void place_body(Machine *m, const Fighter *f, int x)
{
    put32(m, f->actor+0x2c, (ARENA_X+x)*256);
    put32(m, f->actor+0x38, (ARENA_X+x)*256);
}

enum Fixture { CASE_LETHAL, CASE_BRUISE, CASE_DISABLED, CASE_INTERRUPT, CASE_TOSS, CASE_LAUNCH, CASE_FREEZE, CASE_RETURN, CASE_DROP };

static int interaction(Randomizer *room, Lesson lesson, unsigned arena, enum Fixture test, unsigned side)
{
    Stage *stage = randomizer_tell(room, 2, NULL, false);
    CHECK(stage && !*stage_error(stage));
    Machine *m = stage_machine(stage);
    Fighters *p = fighters(m);
    for (unsigned i = 0; i < 42; i++) {
        CHECK(stage_step(stage, 0));
        p->lesson = lesson;
    }
    Ruleset r = rules_default();
    r.value[V_ARENA] = arena;
    r.value[V_FALL] = test == CASE_RETURN;
    r.value[V_IMPACT] = test == CASE_BRUISE;
    if (test == CASE_DISABLED) r.value[V_TRAPS] = 0;
    Duel start;
    duel_begin(&start, r, true);
    CHECK(fighter_arena(stage, &start));
    for (int n = 0; n < 3; n++) CHECK(stage_step(stage, 0));
    Heard h = {0};
    stage_listen(stage, heard, &h);
    Duel *d = &p->duel;
    d->phase = VS_FIGHT;
    Fighter *attacker = p->fighter+side, *victim = p->fighter+1-side;
    int sign = side ? -1 : 1;
    int x = arena == VS_MONASTERY ? 468 : arena == VS_GARDENS ? 594 : 0;
    if (test == CASE_LAUNCH || test == CASE_DROP) {
        place_body(m, attacker, -550*sign);
        place_body(m, victim, -298*sign);
        put32(m, victim->actor+0x14, sign*0x58000);
        put32(m, victim->actor+0x18, 0x60000);
        put32(m, victim->actor+0x10, 0x7851);
    } else if (test == CASE_FREEZE) {
        place_body(m, attacker, 380*sign);
        place_body(m, victim, 530*sign);
    } else if (test == CASE_RETURN) {
        place_body(m, attacker, -825);
        place_body(m, victim, 825);
    } else {
        place_body(m, attacker, (x-32)*sign);
        place_body(m, victim, (x+32)*sign);
        d->env.device[arena == VS_MONASTERY ? 1-side : 1].wait = 1;
    }
    bool throwing = false, frozen = false, hanging = false, climbed = false, returned = false;
    for (unsigned n = 0; n < 105; n++) {
        uint16_t pad[2] = {0};
        if ((test == CASE_INTERRUPT || test == CASE_TOSS) && n >= 1 && n < 3) pad[side] = 0x80;
        if (test == CASE_FREEZE && n >= 1 && n <= 6)
            pad[side] = n < 3 ? 0x4000 : n < 5 ? (side ? 0x8000 : 0x2000) : 0x80;
        if ((test == CASE_LAUNCH || test == CASE_DROP || test == CASE_TOSS) && n > 40 && n < 56)
            pad[1-side] = test == CASE_DROP ? 0x4000 : 0x1000;
        training_input(stage, pad[1]);
        CHECK(stage_step(stage,pad[0]) && fighter_contest(stage,pad));
        unsigned action = half_at(m, victim->controller+0x6aa);
        throwing |= action == 0x504;
        frozen |= action == 0x610;
        hanging |= action == 0x30f;
        climbed |= hanging && action == 0x308;
        if (d->fall == 3 && d->hp[0] == 126 && d->hp[1] == 126) {
            CHECK(d->bag[0].grace && d->bag[1].grace);
            returned = true;
        }
        if (d->phase == VS_BREAK_TIME && n >= 32) break;
    }
    switch (test) {
    case CASE_LETHAL:
        CHECK(d->ko == 3 && h.crush == 2 && (arena == VS_MONASTERY ? h.impact : h.hit));
        break;
    case CASE_BRUISE:
        CHECK(!d->ko && d->hp[0] == 150 && d->hp[1] == 150 && !h.crush);
        break;
    case CASE_DISABLED:
        CHECK(!d->ko && d->hp[0] == 166 && d->hp[1] == 166 && !h.crush && !h.hit && !h.impact);
        break;
    case CASE_INTERRUPT:
        CHECK(throwing && d->ko && h.crush && half_at(m,attacker->controller+0x6aa) != 0x504 &&
              half_at(m,victim->controller+0x6aa) != 0x504);
        break;
    case CASE_TOSS:
        CHECK(throwing && hanging && climbed && !d->ko && (Signed)word_at(m,victim->actor+0x30) == -82*256);
        break;
    case CASE_LAUNCH:
        CHECK(h.grab && hanging && climbed && !d->ko && !word_at(m,victim->actor+0x30));
        break;
    case CASE_FREEZE:
        CHECK(frozen && d->mana[side] < 166 && !d->ko);
        break;
    case CASE_RETURN:
        CHECK(returned && !d->ko && h.screams[0] == 1 && h.screams[1] == 1);
        break;
    case CASE_DROP:
        CHECK(hanging && h.screams[1-side] == 1 && d->ko == (1u << (1-side)));
        break;
    }
    stage_close(stage);
    return 0;
}

static int interactions(Shell *s)
{
    uint8_t *rom = resources_load(s->rom, MYTHOLOGIES);
    CHECK(rom);
    Lesson t = lesson_defaults();
    t.hero = t.enemy = SUB_ZERO;
    t.behavior = PLAYER_TWO;
    t.energy = t.second_energy = t.player_health = t.enemy_health = ORDINARY;
    Extras x = {.training=VERSUS_REVISION, .independent=true, .voice=-1, .lesson=t};
    char error[160] = {0};
    Randomizer *room = randomizer_open(rom, NULL, &x, error, sizeof error);
    CHECK(room);
    for (unsigned i = 0; i < VS_ARENAS; i += 2) {
        CHECK(!interaction(room,t,i,CASE_LETHAL,0));
        CHECK(!interaction(room,t,i,CASE_BRUISE,0));
        CHECK(!interaction(room,t,i,CASE_DISABLED,0));
        CHECK(!interaction(room,t,i,CASE_INTERRUPT,0));
    }
    for (unsigned i = 0; i < 2; ++i) {
        CHECK(!interaction(room,t,VS_GARDENS,CASE_LAUNCH,i));
        CHECK(!interaction(room,t,VS_GARDENS,CASE_FREEZE,i));
        CHECK(!interaction(room,t,VS_GARDENS,CASE_DROP,i));
    }
    CHECK(!interaction(room,t,VS_GARDENS,CASE_TOSS,0));
    CHECK(!interaction(room,t,VS_GARDENS,CASE_RETURN,0));
    randomizer_close(room);
    SDL_free(rom);
    puts("Installed contacts, paired throws, recovery, fall sounds and returns passed");
    return 0;
}

static int traverse(Shell *s)
{
    const Roster *r = s->desk.roster;
    Frame f = {0};
    unsigned tested = 0;
    for (unsigned k = 0; k < native_count + r->ready; k++) {
        TrainingEdit edit = {.lesson = lesson_defaults()};
        if (k < native_count) {
            if (!natives[k].human) continue;
            edit.lesson.hero = edit.lesson.enemy = natives[k].kind;
        } else {
            CHECK(clip_actor(&edit.hero, &r->member[k-native_count].file));
            edit.rival = edit.hero;
            edit.lesson.enemy = SCORPION;
        }
        for (int grab = 0; grab < 2; ++grab) {
            Ruleset rules = rules_default();
            rules.value[V_ARENA] = VS_GARDENS;
            rules.value[V_FALL] = 1;
            Play *game = play_training(s->rom, r, true);
            CHECK(game && play_versus(game, rules, edit));
            Session run;
            session_open(&run);
            unsigned held[2] = {0}, landed = 0, caught = 0, climb = 0;
            for (unsigned tick = 0; tick < (grab ? 170u : 120u); tick++) {
                const uint64_t ns = clock_ns(&run.clock, tick);
                for (unsigned i = 0; i < 2; i++) {
                    unsigned want = 0;
                    if (tick >= 65 && tick < (grab ? 97u : 73u)) want = i ? LEFTWARD : RIGHTWARD;
                    if (grab ? (tick >= 97 && tick < 123) : (tick >= 68 && tick < 70)) want |= UPWARD;
                    for (unsigned mask = 1; mask <= INVENTORY_BUTTON; mask <<= 1)
                        if ((held[i] ^ want) & mask)
                            CHECK(clock_input(i ? &run.second : &run.clock, (Input){ns, PAD, mask, (want & mask) != 0}));
                    held[i] = want;
                }
                CHECK(play_advance(game, &run, clock_ns(&run.clock, tick + 1), true, &f));
                CHECK(f.local && !f.stage->misses && f.duel.round);
                const StageState *state = f.stage->state;
                if (!grab && k == 0 && tick == 78) {
                    /* P2 used to travel at constant speed while P1 could steer. */
                    CHECK(state->player.y == state->enemies[0].y && state->player.y < -160);
                    CHECK(abs(state->player.x + state->enemies[0].x - 2 * ARENA_X) < 4);
                    const QueueView *q = f.stage->queue;
                    CHECK(q->unit > 0 && q->unit < 0.41f);
                    for (unsigned j = 0; j < 2; ++j)
                        CHECK(q->mark[j].shown && q->mark[j].y > -100 && fabsf(q->mark[j].x) < 152);
                }
                if (state->player.y == -82) landed |= 1;
                if (state->enemies[0].y == -82) landed |= 2;
                if (state->player.action == 0x30f) caught |= 1;
                if (state->enemies[0].action == 0x30f) caught |= 2;
                if ((caught & 1) && state->player.action == 0x308) climb |= 1;
                if ((caught & 2) && state->enemies[0].action == 0x308) climb |= 2;
            }
            if (landed != 3 || (grab && climb != 3))
                fprintf(stderr, "%s land %u catch %u climb %u\n", f.players[0].name, landed, caught, climb);
            CHECK(landed == 3 && (!grab || climb == 3) && f.duel.round == 1);
            play_close(game);
        }
        tested++;
    }
    CHECK(tested >= 46);
    printf("%u mirror pairs reached the high deck with both slots by jumping and climbing.\n", tested);
    return 0;
}

static void key(Shell *s, SDL_Scancode code)
{
    SDL_Event event = {.type = SDL_EVENT_KEY_DOWN};
    event.key.scancode = code;
    event.key.down = true;
    shell_event(s, &event);
    event.type = SDL_EVENT_KEY_UP;
    event.key.down = false;
    shell_event(s, &event);
}

static int lobby(Shell *s)
{
    Front *f = &s->front;
    settle(f);
    button(s, SDL_GAMEPAD_BUTTON_SOUTH);
    settle(f);
    CHECK(f->screen == SCREEN_PLAY);
    for (int i = 0; i < 4; ++i) button(s, SDL_GAMEPAD_BUTTON_DPAD_DOWN);
    CHECK(f->rows[f->selected].item == ITEM_VERSUS);
    button(s, SDL_GAMEPAD_BUTTON_SOUTH);
    settle(f);
    CHECK(f->screen == SCREEN_VERSUS && f->rows[f->selected].item == ITEM_SELECT);
    CHECK(local_assign(s->local, 2, 0, 0, true, NULL));
    CHECK(local_assign(s->local, 2, 1, 0, true, NULL));
    SDL_Scancode saved = s->live->second.key[BIND_LEFT];
    s->live->second.key[BIND_LEFT] = s->live->controls.key[BIND_LEFT];
    front_nav(f, NAV_ACCEPT);
    CHECK(shell_step(s, NULL) == REQUEST_NONE && f->screen == SCREEN_VERSUS && *f->notice);
    s->live->second.key[BIND_LEFT] = saved;
    front_nav(f, NAV_ACCEPT);
    CHECK(shell_step(s, NULL) == REQUEST_NONE && f->screen == SCREEN_SELECT);
    settle(f);
    key(s, s->live->second.key[BIND_LEFT]);
    CHECK(!f->practice.enemy && !f->practice.hero);
    key(s, s->live->second.key[BIND_LOW_PUNCH]);
    key(s, s->live->second.key[BIND_RIGHT]);
    CHECK(f->ready[1] && !f->ready[0] && !f->practice.enemy);
    key(s, s->live->second.key[BIND_LOW_KICK]);
    CHECK(!f->ready[1]);
    key(s, s->live->controls.key[BIND_RIGHT]);
    CHECK(f->practice.hero == 1 && !f->practice.enemy);
    key(s, s->live->controls.key[BIND_LEFT]);
    key(s, s->live->controls.key[BIND_LOW_PUNCH]);
    key(s, s->live->second.key[BIND_LOW_PUNCH]);
    CHECK(f->versus && f->practice.active && f->practice.lesson.enemy == SUB_ZERO);
    for (int i = 0; i < 4; i++) settle(f);
    CHECK(front_take(f) == REQUEST_LOAD);
    f->loaded = true;
    for (int i = 0; i < 5; i++) settle(f);
    CHECK(front_take(f) == REQUEST_START && f->screen == SCREEN_GAME);
    return 0;
}

static int result(Shell *s, Play *game, Item choice)
{
    Front *f = &s->front;
    shell_pause(s, game, true);
    settle(f);
    CHECK(f->screen == SCREEN_PAUSE && f->result && f->rows[0].item == ITEM_REMATCH);
    for (int i = 0; i < f->count; i++)
        if (f->rows[i].item == choice) f->selected = i;
    front_nav(f, NAV_ACCEPT);
    CHECK(shell_step(s, game) == REQUEST_TITLE && f->after == choice);
    shell_return(s, NULL);
    settle(f);
    if (choice == ITEM_REMATCH) {
        CHECK(f->versus && !f->result && f->practice.lesson.enemy == SUB_ZERO);
        for (int i = 0; i < 4; i++) settle(f);
        CHECK(front_take(f) == REQUEST_LOAD);
        f->loaded = true;
        for (int i = 0; i < 5; i++) settle(f);
        CHECK(front_take(f) == REQUEST_START);
    } else CHECK(f->screen == SCREEN_SELECT && !f->ready[0] && !f->ready[1]);
    return 0;
}

static int versus_test(Shell *s)
{
    Frame f = {0};
    CHECK(!lobby(s));
    for (unsigned arena = 0; arena < VS_ARENAS; ++arena) {
        Ruleset rules = rules_default();
        rules.value[V_ARENA] = (uint8_t)arena;
        rules.value[V_MODE] = (uint8_t)arena;
        rules.value[V_TIMER] = 1;
        rules.value[V_DROPS] = rules.value[V_TRAPS] = 3;
        rules.value[V_KIT] = 3;
        rules.value[V_TARGET] = 0;
        Play *game = play_training(s->rom, s->desk.roster, true);
        TrainingEdit edit = {.lesson = lesson_defaults()};
        edit.lesson.enemy = SUB_ZERO;
        CHECK(game && play_versus(game, rules, edit));
        Session run;
        session_open(&run);
        unsigned held[2] = {0};
        for (unsigned tick = 0; tick < 2000; tick++) {
            const uint64_t ns = clock_ns(&run.clock, tick);
            for (unsigned i = 0; i < 2; i++) {
                unsigned want = 0;
                if (arena == 0) {
                    if (tick >= 465 && tick < 650) want = i ? RIGHTWARD : LEFTWARD;
                } else if (arena == 1) {
                    if (tick >= 65 && tick < 165) want = i ? RIGHTWARD : LEFTWARD;
                } else if (tick >= 68 && tick < 100) want = i ? LEFTWARD : RIGHTWARD;
                if (tick == 56 || tick == 57) want = HIGH_KICK;
                if (tick == 168) want = INVENTORY_BUTTON;
                if (tick == 177) want = USE_BUTTON;
                for (unsigned mask = 1; mask <= INVENTORY_BUTTON; mask <<= 1)
                    if ((held[i] ^ want) & mask)
                        CHECK(clock_input(i ? &run.second : &run.clock, (Input){ns, PAD, mask, (want & mask) != 0}));
                held[i] = want;
            }
            CHECK(play_advance(game, &run, clock_ns(&run.clock, tick + 1), true, &f));
            CHECK(f.local && !f.stage->misses && f.duel.round && !play_ended(game));
            if (arena == VS_FOUNDRY && tick == 58) {
                /* At rest the entire hammer is behind the fighters. A shaft
                 * left in the foreground cuts across a jumping player. */
                const QueueView *q = f.stage->queue;
                CHECK(q && q->mark[0].shown && q->mark[1].shown && q->unit > 0);
                const float plane = q->focal / q->unit;
                const unsigned first = SDL_min(q->mark[0].index, q->mark[1].index);
                for (unsigned j = first; j < q->count; ++j) {
                    const SceneCorner *v = q->quads[j].corner;
                    CHECK(v[0].z <= plane + 1 || v[1].z <= plane + 1 ||
                          v[2].z <= plane + 1 || v[3].z <= plane + 1);
                }
            }
            if (tick == 58) CHECK(f.duel.phase == VS_READY && !play_fighters(game)->fighter[0].pressed);
            if (arena == VS_GARDENS && tick == 145)
                CHECK(f.duel.phase == VS_FIGHT && f.duel.env.plunging == 3 && !f.duel.ko);
            if (arena == VS_GARDENS && tick == 155)
                CHECK(f.duel.phase == VS_BREAK_TIME && f.duel.ko == 3 && f.duel.fall == 3);
            /* At zero blend the last swing pose would leave both players
             * standing under open air after a scored double crush. */
            if (arena == VS_FOUNDRY && tick == 92) {
                CHECK(f.duel.ko == 3 && f.duel.env.device[1].phase == HAMMER_HIT);
                CHECK(f.stage->queue && f.stage->queue->cut);
            }
            if (arena == VS_FOUNDRY && tick == 100)
                CHECK(f.duel.ko == 3 && !f.players[0].hp && !f.players[1].hp && f.duel.env.device[1].phase == 16);
            if (f.duel.phase == VS_FINISHED) break;
        }
        if (arena == VS_MONASTERY) CHECK(f.duel.ko && f.duel.winner && f.duel.round == 1);
        CHECK(f.duel.phase == VS_FINISHED && (f.duel.result & 4));
        if (arena == VS_GARDENS) CHECK(!result(s, game, ITEM_REMATCH));
        if (arena == VS_FOUNDRY) CHECK(!result(s, game, ITEM_CHANGE));
        const Clip *c = play_clip(game);
        char path[48];
        SDL_snprintf(path, sizeof path, "versus%u.azclip", arena);
        CHECK(c && c->info.simulation == VERSUS_REVISION && clip_store(c, path));
        printf("%s ticks %u phase %u round %u result %u\n",path,c->info.ticks,f.duel.phase,f.duel.round,f.duel.result);
        play_close(game);
        Clip *saved = clip_load(path);
        CHECK(saved);
        Play *reader = watch_open(s->rom, NULL, s->desk.roster, saved, true);
        CHECK(reader && watch_reach(reader, saved->info.ticks, .5, &f));
        play_close(reader);
        clip_free(saved);
    }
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
    if (!strcmp(argv[1], "training")) {
        CHECK(!train(&shell));
        CHECK(!repetitions(&shell));
    }
    if (!strcmp(argv[1], "traverse")) CHECK(!traverse(&shell));
    if (!strcmp(argv[1], "interactions")) CHECK(!interactions(&shell));
    if (!strcmp(argv[1], "versus")) CHECK(!versus_test(&shell));
    if (!strcmp(argv[1], "local")) CHECK(!local_training(&shell));
    if (!strcmp(argv[1], "combat")) CHECK(!combat_clip(&shell));
    if (!strcmp(argv[1], "watch-training")) CHECK(!review_training(&shell));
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
