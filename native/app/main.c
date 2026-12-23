#include "platform.h"
#include "replay.h"
#include "training.h"
#include "play.h"
#include "sdl_gpu.h"
#include <SDL3/SDL_main.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    Settings prefs;
    unsigned checkpoint, difficulty, stage;
    const char *log, *capture, *rom, *gpu;
    bool replay, compact, verify, duel, solo, temple, muted, campaign, tour, resume;
} Options;

static bool options(int argc, char **argv, Options *o)
{
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--replay")) o->replay = true;
        else if (!strcmp(arg, "--temple")) o->temple = true;
        else if (!strcmp(arg, "--campaign")) o->campaign = true;
        else if (!strcmp(arg, "--continue")) o->resume = o->campaign = true;
        else if (!strcmp(arg, "--tour")) o->tour = o->replay = o->muted = o->campaign = true;
        else if (!strcmp(arg, "--stage") && i+1 < argc) {
            static const char *names[] = {"temple", "wind", "water", "earth", "prison", "fire",
                                          NULL, NULL, "bridge", "fortress"};
            const char *name = argv[++i];
            unsigned i_stage = 0;
            while (i_stage < SDL_arraysize(names) && (!names[i_stage] || strcmp(name,names[i_stage]))) ++i_stage;
            if (i_stage == SDL_arraysize(names)) return false;
            o->stage = i_stage;
            o->campaign = true;
        }
        else if ((!strcmp(arg,"--checkpoint") || !strcmp(arg,"--difficulty")) && i+1 < argc) {
            bool checkpoint = !strcmp(arg,"--checkpoint");
            const char *v=argv[++i];
            if (checkpoint && !strcmp(v,"10")) o->checkpoint=10;
            else {
                if (v[0]<'0' || v[0]>(checkpoint?'9':'4') || v[1]) return false;
                if (checkpoint) o->checkpoint=(unsigned)(v[0]-'0');
                else o->difficulty=(unsigned)(v[0]-'0');
            }
            o->campaign = true;
        }
        else if (!strcmp(arg, "--mute")) o->muted = true;
        else if (!strcmp(arg, "--gpu") && i+1 < argc) {
            o->gpu = argv[++i];
            if (!strcmp(o->gpu,"d3d12")) o->gpu = "direct3d12";
            if (strcmp(o->gpu,"auto") && strcmp(o->gpu,"vulkan") && strcmp(o->gpu,"direct3d12")) return false;
        }
        else if (!strcmp(arg, "--duel")) o->duel = true;
        else if (!strcmp(arg, "--solo")) o->solo = true;
        else if (!strcmp(arg, "--rom") && i+1 < argc && !o->rom) o->rom = argv[++i];
        else if (!strcmp(arg, "--verify")) o->verify = true;
        else if (arg[0] != '-' && !o->rom) o->rom = arg;
        else if (!strcmp(arg, "--compact")) o->compact = true;
        else if (!strcmp(arg, "--no-overlay")) o->prefs.overlay = false;
        else if (!strcmp(arg, "--latest")) o->prefs.blend = false;
        else if (!strcmp(arg, "--log") && i+1 < argc) o->log = argv[++i];
        else if (!strcmp(arg, "--capture") && i+1 < argc) o->capture = argv[++i];
        else if (!strcmp(arg, "--fps") && i+1 < argc && parse_cap(argv[i+1], &o->prefs.cap)) ++i;
        else return false;
    }
    if (o->rom && !o->solo && !o->duel && !o->verify && !o->replay) o->campaign = true;
    if (o->resume && (o->replay || o->verify || o->stage || o->checkpoint || o->difficulty != 2)) return false;
    if (o->campaign) o->temple = true;
    if ((o->verify || o->solo || o->duel || o->temple) && !o->rom) return false;
    if ((o->verify || o->replay) && (o->stage || o->checkpoint || o->difficulty!=2)) return false;
    if (o->solo + o->duel + o->temple > 1) return false;
    if (o->rom && (o->log || o->capture)) return false;
    return !o->log || !o->capture || strcmp(o->log, o->capture);
}

static void meter(Frame *f, uint64_t interval)
{
    if (!interval) return;
    f->intervals[f->cursor] = (float)interval / 1e6f;
    f->cursor = (f->cursor + 1) % SDL_arraysize(f->intervals);
    if (f->samples < SDL_arraysize(f->intervals)) ++f->samples;
    float sum = 0;
    f->peak_ms = 0;
    for (unsigned i = 0; i < f->samples; ++i) {
        float ms = f->intervals[i];
        sum += ms;
        if (ms > f->peak_ms) f->peak_ms = ms;
    }
    f->mean_ms = sum / f->samples;
    f->fps = 1000 / f->mean_ms;
}

static bool shortcut(SDL_Window *window, Settings *s, const SDL_Event *e, const Devices *d, bool temple)
{
    int key = 0;
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) key = e->key.scancode;
    if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && d->pad &&
        e->gbutton.which == SDL_GetGamepadID(d->pad)) {
        switch (e->gbutton.button) {
        case SDL_GAMEPAD_BUTTON_START: key = SDL_SCANCODE_F1; break;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: if (!d->player) key = SDL_SCANCODE_F2; break;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: if (!d->player) key = SDL_SCANCODE_F3; break;
        case SDL_GAMEPAD_BUTTON_BACK: if (!temple) key = SDL_SCANCODE_ESCAPE; break;
        }
    }
    switch (key) {
    case SDL_SCANCODE_ESCAPE: return false;
    case SDL_SCANCODE_F1: s->overlay = !s->overlay; break;
    case SDL_SCANCODE_F2: s->cap = next_cap(s->cap); break;
    case SDL_SCANCODE_F3: s->blend = !s->blend; break;
    case SDL_SCANCODE_F11:
        if (SDL_SetWindowFullscreen(window, !s->fullscreen)) s->fullscreen = !s->fullscreen;
        else SDL_Log("Fullscreen: %s", SDL_GetError());
        break;
    }
    return true;
}

static bool session(SDL_Window *window, Renderer *renderer, Options *o, FILE *log, Training *practice, Play **active)
{
    Play *level = *active;
    bool game = level || practice;
    Settings *p = &o->prefs;
    Devices d = {0};
    d.player = game;
    uint64_t duration = o->campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
    uint64_t end = level ? (duration * SECOND_NS + TICK_HZ - 1) / TICK_HZ : game ? training_duration() : REPLAY_END;
    Simulation sim;
    sim_init(&sim);
    Frame f = {0};
    f.can_drop = !game && !o->replay && !o->capture && !log;
    if (!o->replay) open_pad(&d);
    if (log) fputs("frame,sample_ns,submit_ns,interval_ns,tick,steps,alpha,cut,late,cap,digest\n", log);
    d.origin = SDL_GetTicksNS();
    if (!game && o->replay && !inject_replay(&sim, d.origin))
        return SDL_SetError("SDL replay input mismatch");
    uint64_t last = 0, first = 0, pace_start = d.origin, slot = 0;
    bool ok = true, done = false;
    while (!done) {
        unsigned cap = p->cap;
        uint64_t now = SDL_GetTicksNS() - d.origin;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            gpu_event(&e);
            if (f.can_drop && e.type == SDL_EVENT_DROP_FILE && e.drop.data) {
                Play *next = campaign_open(e.drop.data, false, o->muted, 0, 0, 2, false);
                if (!next) {
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Aurora", SDL_GetError(), window);
                    continue;
                }
                *active = next;
                p->overlay = false;
                done = true;
                break;
            }
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                !shortcut(window, p, &e, &d, level != NULL)) {
                done = true;
                break;
            }
            if (!o->replay && !route_input(&d, &e, &sim)) {
                ok = SDL_SetError("Input queue capacity exceeded");
                done = true;
                break;
            }
        }
        if (done) break;
        if (o->tour) now = ((sim.tick + 15) * SECOND_NS + TICK_HZ - 1) / TICK_HZ;
        if (o->replay && now >= end) {
            now = end;
            done = true;
        }
        uint64_t prior = sim.tick;
        if (level) {
            if (!play_advance(level, &sim, now, p->blend, &f)) { ok = false; break; }
        } else if (practice) {
            if (!training_advance(practice, &sim, now, p->blend, &f)) { ok = false; break; }
        } else if (!sim_advance(&sim, now)) {
            ok = SDL_SetError("Clock moved backwards");
            break;
        }
        if (!game) f.view = sim_view(&sim, p->blend);
        f.digest = sim.digest;
        f.late = sim.late;
        f.blend = p->blend;
        f.overlay = p->overlay;
        f.cap = p->cap;
        f.pad = d.pad != NULL;
        const char *shot = now >= 800000000 ? o->capture : NULL;
        Present result = present(renderer, &f, shot);
        if (result == PRESENT_FAILED) { ok = false; break; }
        if (result == PRESENT_SKIPPED) {
            SDL_Delay(10);
            continue;
        }
        if (shot) o->capture = NULL;
        uint64_t submitted = SDL_GetTicksNS() - d.origin;
        uint64_t interval = f.frames ? submitted - last : 0;
        meter(&f, interval);
        if (!f.frames) first = submitted;
        last = submitted;
        ++f.frames;
        if (log && fprintf(log, "%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
                           ",%" PRIu64 ",%" PRIu64 ",%.9f,%d,%" PRIu64 ",%u,%08" PRIx32 "\n",
                           f.frames, now, submitted, interval, sim.tick, sim.tick - prior,
                           f.view.alpha, f.view.cut, sim.late, p->cap, sim.digest) < 0) {
            ok = SDL_SetError("Pacing log write failed");
            break;
        }
        // Deadlines refer to a shared epoch. Skip missed presentation slots,
        // never completed simulation ticks. Unlimited still obeys the swapchain.
        if (p->cap && !done) {
            uint64_t wall = SDL_GetTicksNS();
            if (p->cap != cap || wall - pace_start > 3600 * SECOND_NS) {
                pace_start = wall;
                slot = 0;
            }
            ++slot;
            uint64_t deadline = pace_start + slot * SECOND_NS / p->cap;
            if (deadline > wall) SDL_DelayPrecise(deadline - wall);
            else slot = (wall - pace_start) * p->cap / SECOND_NS;
        }
    }
    close_pad(&d);
    printf("frames=%" PRIu64 " submit_fps=%.2f ticks=%" PRIu64 " late=%" PRIu64
           " digest=%08" PRIx32 "\n", f.frames,
           last > first ? (double)(f.frames-1)*SECOND_NS/(last-first) : 0.0,
           sim.tick, sim.late, sim.digest);
    if (game && o->replay && ok && (sim.tick != complete_ticks(end) || f.frames < 2))
        return SDL_SetError("Incomplete player replay");
    if (!game && ok && o->replay && (sim.tick != 90 || sim.consumed != REPLAY_COUNT ||
        sim.digest != REPLAY_DIGEST || sim.late || f.frames < 2 || o->capture))
        return SDL_SetError("Incomplete replay or trace mismatch");
    return ok;
}

int main(int argc, char **argv)
{
    /* Inspect the linked SDL in the installed directory. No display, ROM,
     * sound server or audio hardware required on the packaging runner. */
    if (argc == 2 && !strcmp(argv[1], "--check-audio")) {
        bool playback = false;
        for (int i = 0; i < SDL_GetNumAudioDrivers(); ++i) {
            const char *driver = SDL_GetAudioDriver(i);
            puts(driver);
            if (strcmp(driver, "dummy") && strcmp(driver, "disk")) playback = true;
        }
        if (!playback) fprintf(stderr, "SDL has no playback backend\n");
        return playback ? 0 : 1;
    }
    Options o = {0};
    o.prefs = defaults();
    o.difficulty = 2;
    char *dir = SDL_GetPrefPath("AbsoluteZero", "Aurora");
    char *path = NULL;
    if (dir) SDL_asprintf(&path, "%ssettings.dat", dir);
    SDL_free(dir);
    // Scripted and command-line runs never overwrite interactive preferences.
    bool saved = argc == 1 && path && load_settings(path, &o.prefs);
    char local[4096];
    const char *base = SDL_GetBasePath();
    if (argc == 1 && base && (size_t)SDL_snprintf(local, sizeof local, "%sMKMSZ.z64", base) < sizeof local &&
        SDL_GetPathInfo(local, NULL)) o.rom = local;
    if (!options(argc, argv, &o)) {
        puts("aurora --rom MKMSZ.z64 [--campaign | --temple | --solo | --duel] [--stage NAME | --continue] [--difficulty 0-4] [--checkpoint N] [--tour] [--mute] [--gpu vulkan|d3d12|auto] [--replay | --verify] [--fps N] [--no-overlay]");
        puts("aurora --check-audio");
        puts("aurora [--replay] [--fps 0|30|60|90|120|144|165|240|360] "
             "[--compact] [--no-overlay] [--latest] [--log FILE.csv] [--capture FILE.png]");
        SDL_free(path);
        return argc == 2 && !strcmp(argv[1], "--help") ? 0 : 2;
    }
    if (o.temple && !saved) o.prefs.overlay = false;
    if (o.verify) {
        SDL_free(path);
        bool good = o.campaign ? campaign_verify(o.rom) : o.temple ? play_verify(o.rom) : training_verify(o.rom, o.duel);
        if (!good) SDL_Log("Verification: %s", SDL_GetError());
        return good ? 0 : 1;
    }
    FILE *log = o.log ? fopen(o.log, "w") : NULL;
    if (o.log && !log) { perror(o.log); SDL_free(path); return 1; }
    bool ok = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
    Play *level = NULL;
    if (ok && o.temple)
        level = o.campaign ? campaign_open(o.rom, o.replay, o.muted, o.stage, o.checkpoint, o.difficulty, o.resume)
                           : play_open(o.rom, o.replay, o.muted, o.checkpoint, o.difficulty);
    Training *game = ok && o.rom && !o.temple ? training_open(o.rom, o.replay, false, o.duel) : NULL;
    if (o.rom && !game && !level) {
        SDL_Log("Player: %s", SDL_GetError());
        if (argc == 1) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Aurora", SDL_GetError(), NULL);
        ok = false;
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (o.prefs.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    SDL_Window *window = ok ? SDL_CreateWindow(level ? "Absolute Zero  /  Aurora V" : game ? "Absolute Zero  /  Temple practice" : "Aurora  /  Night Signal", o.compact ? 640 : 1280, o.compact ? 360 : 720, flags) : NULL;
    if (window) SDL_SetWindowMinimumSize(window, 640, 360);
    Renderer *r = window ? gpu_open(window, o.gpu) : NULL;
    bool started_with_player = game || level;
    ok = r && session(window, r, &o, log, game, &level);
    if (ok && !started_with_player && level) {
        SDL_SetWindowTitle(window, "Absolute Zero  /  Aurora V");
        ok = session(window, r, &o, NULL, NULL, &level);
    }
    play_close(level);
    training_close(game);
    if (!ok) SDL_Log("Aurora: %s", SDL_GetError());
    if (log && fclose(log)) { perror(o.log); ok = false; }
    if (ok && argc == 1 && (!path || !save_settings(path, &o.prefs))) {
        SDL_Log("Settings: %s", SDL_GetError());
        ok = false;
    }
    SDL_free(path);
    gpu_close(r);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return ok ? 0 : 1;
}
