#include "az_version.h"
#include "controls.h"
#include "options.h"
#include "play.h"
#include "replay.h"
#include "resources.h"
#include "shell.h"
#include "training.h"
#include "typefaces.h"
#include <byward/artwork.h>
#include <byward/files.h>
#include <byward/diagnostics.h>
#include <SDL3/SDL_main.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static bool shortcut(SDL_Window *window, Settings *s, const SDL_Event *e, const Devices *d, bool game, bool temple)
{
    int key = 0;
    if (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat) key = e->key.scancode;
    if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && d->pad &&
        e->gbutton.which == SDL_GetGamepadID(d->pad)) {
        switch (e->gbutton.button) {
        case SDL_GAMEPAD_BUTTON_START: key = SDL_SCANCODE_F1; break;
        case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: if (!game) key = SDL_SCANCODE_F2; break;
        case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: if (!game) key = SDL_SCANCODE_F3; break;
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

/* A campaign without the menus. */
static Play *open_campaign(const char *rom, bool replay, bool muted, unsigned stage, unsigned retry,
                           unsigned difficulty, bool resume)
{
    char *folder = replay ? NULL : data_folder();
    Play *game = NULL;
    if (adopt_save(folder)) {
        game = campaign_open(rom, folder, replay, muted, stage, retry, difficulty, resume);
    } else {
        char why[256];
        SDL_strlcpy(why, SDL_GetError(), sizeof why);
        SDL_SetError("The saves in %sAurora can't be copied: %s", folder, why);
    }
    SDL_free(folder);
    return game;
}

/* shell is NULL for command-line launches, which keep their own keys. With
 * it the session can pause, and also ends when the game wants its title. */
/* The original's motor is on or off. A pad stops by itself after a second,
 * in case nothing tells it to. */
static void shake(Devices *d, uint64_t *since, bool on, uint64_t now)
{
    if (on ? *since && now - *since < SECOND_NS / 2 : !*since) return;
    shake_pad(d, on ? 0.8f : 0);
    *since = on ? now : 0;
}

/* A save leaves the input clock, the mixer and the application responsive.
 * Limit outstanding work independently of the number of files on disk. */
typedef struct {
    ClipWriter *pending[8];
    const char *message;
    uint64_t until;
} Saves;

static const char *save_step(Saves *s, const char *folder, Play *game, const StageView *view, bool requested, bool closing)
{
    int slot = -1;
    const char *message = NULL;
    for (int i = 0; i < (int)SDL_arraysize(s->pending); ++i) {
        bool ok;
        if (clip_finished(s->pending[i], closing, &ok)) {
            s->pending[i] = NULL;
            message = ok ? "Replay saved" : "Could not save replay";
        }
        if (!s->pending[i]) slot = i;
    }
    if (requested) {
        const Clip *clip = play_clip(game);
        char *directory = folder ? join_path(folder, "replays/") : NULL;
        if (!clip || clip->failed) message = "Recording unavailable";
        else if (!clip->info.ticks) message = "No gameplay yet";
        else if (slot < 0) message = "Still saving. Try again";
        else if (!(s->pending[slot] = clip_write(clip, directory, view ? view->queue : NULL))) message = "Could not save replay";
        SDL_free(directory);
    }
    uint64_t now = SDL_GetTicksNS();
    if (message) {
        s->message = message;
        s->until = now + 2 * SECOND_NS;
    }
    return now < s->until ? s->message : NULL;
}

static bool session(SDL_Window *window, Renderer *renderer, Options *o, FILE *log, Training *practice, Play **active,
                    Shell *shell)
{
    Play *level = *active;
    Saves saves = {0};
    bool game = level || practice;
    Settings *p = &o->prefs;
    Devices d = {.map = shell ? &shell->keys.map : game ? &game_controls : &night_controls};
    uint64_t duration = o->campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
    Session run;
    session_open(&run);
    Clock *clock = &run.clock;
    if (level) clock->hz = play_rate(level);
    NightSignal night = {0};
    uint64_t end = level ? clock_ns(clock, duration) : game ? training_duration() : REPLAY_END;
    Frame f = {0};
    f.can_drop = !game && !o->replay && !o->capture && !log;
    if (!o->replay) open_pad(&d);
    diagnostics_event("session=%s cap=%u sync=%u blend=%u scale=%u filter=%u samples=%u pad=%d",
                      level ? "campaign" : practice ? "training" : "demo", p->cap, p->sync,
                      p->blend, p->scaling, p->filter, p->samples, d.pad != NULL);
    if (log) fputs("frame,sample_ns,submit_ns,interval_ns,tick,steps,alpha,cut,late,cap,digest\n", log);
    d.origin = SDL_GetTicksNS();
    if (!game && o->replay && !inject_replay(clock, d.origin))
        return SDL_SetError("SDL replay input mismatch");
    uint64_t last = 0, first = 0;
    Pace pace = {d.origin, 0, p->cap};
    bool ok = true, done = false, paused = false, advance_failed = false;
    const char *operation = "session";
    uint64_t frozen = 0, motor = 0, motors[2] = {0};
    bool local = shell && shell->front.versus;
    if (local) {
        run.second.hz = clock->hz;
        for (unsigned i = 0; i < 2; ++i) {
            local_clear(shell->local + i, NULL);
            shell->local[i].device.origin = d.origin;
        }
    }
    while (!done) {
        uint64_t now = paused ? frozen : SDL_GetTicksNS() - d.origin;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            renderer_event(&e);
            if (shell) {
                if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                    shell->quit = done = true;
                    break;
                }
                shell_focus(shell, level, &e);
                bool lost = e.type == SDL_EVENT_GAMEPAD_REMOVED &&
                    (e.gdevice.which == local_id(shell->local) || e.gdevice.which == local_id(shell->local + 1));
                if (paused) {
                    shell_event(shell, &e);
                    /* Hot-plugging concerns the game's pad as well. */
                    if (e.type != SDL_EVENT_GAMEPAD_ADDED && e.type != SDL_EVENT_GAMEPAD_REMOVED) continue;
                    e.common.timestamp = d.origin + frozen;
                } else if (shell_pauses(shell, &e) || (local && (lost || e.type == SDL_EVENT_WINDOW_FOCUS_LOST))) {
                    paused = true;
                    frozen = now;
                    shell_pause(shell, level, true);
                    if (lost) shell_event(shell, &e);
                    for (unsigned i = 0; i < 2; ++i) local_clear(shell->local + i, i ? &run.second : clock);
                    /* Nothing stays pressed while the menu is open. */
                    e = (SDL_Event){0};
                    e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
                    e.common.timestamp = d.origin + now;
                } else if (lost) shell_event(shell, &e);
            }
            if (f.can_drop && e.type == SDL_EVENT_DROP_FILE && e.drop.data) {
                Play *next = open_campaign(e.drop.data, false, o->muted, 0, 0, 2, false);
                if (!next) {
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Absolute Zero", SDL_GetError(), window);
                    continue;
                }
                *active = next;
                p->overlay = false;
                done = true;
                break;
            }
            Settings before = *p;
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                !shortcut(window, p, &e, &d, game, level != NULL)) {
                done = true;
                break;
            }
            if (shell) shell_keep(shell, &before);
            bool routed = true;
            if (local && !paused) {
                routed = local_route(shell->local, &e, clock) && local_route(shell->local + 1, &e, &run.second);
            }
            if ((!local || e.type == SDL_EVENT_GAMEPAD_REMOVED || e.type == SDL_EVENT_GAMEPAD_ADDED) && !o->replay)
                routed = routed && route_input(&d, &e, clock);
            if (!routed) {
                operation = "input queue full";
                ok = SDL_SetError("Input queue capacity exceeded");
                done = true;
                break;
            }
        }
        if (done) break;
        bool save_clip = false;
        if (shell) {
            Request r = shell_step(shell, level);
            if (r == REQUEST_TITLE) break;
            save_clip = r == REQUEST_SAVE_REPLAY;
            if (r == REQUEST_RESUME) {
                paused = false;
                /* The time in the menu never happened for the game. */
                uint64_t skipped = SDL_GetTicksNS() - d.origin - frozen;
                d.origin += skipped;
                first = first > skipped ? first - skipped : 0;
                if (clock->hz != play_rate(level)) {
                    /* Pause releases the devices. Start a fresh input epoch
                     * so old elapsed time never changes rate retroactively. */
                    run.epoch += clock->tick;
                    clock_open(clock, play_rate(level));
                    d.origin += frozen;
                    run.now = frozen = 0;
                }
                local = shell->front.practice.active && shell->front.practice.lesson.behavior == PLAYER_TWO;
                run.second.hz = clock->hz;
                run.second.tick = clock->tick;
                for (unsigned i = 0; i < 2; ++i) {
                    local_clear(shell->local + i, i ? &run.second : clock);
                    shell->local[i].device.origin = d.origin;
                }
                SDL_zero(d.axes);
                now = last = frozen;
                shell_pause(shell, level, false);
            }
            f.front = &shell->front;
        }
        if (o->at) {
            now = clock_ns(clock, o->at);
            done = true;
        }
        if (o->tour) now = clock_ns(clock, clock->tick + 15);
        if (o->replay && !o->at && now >= end) {
            now = end;
            done = true;
        }
        uint64_t prior = clock->tick;
        int across = 0, down = 0;
        SDL_GetWindowSize(window, &across, &down);
        f.look = p;
        f.shape = picture_shape(p, (float)SDL_max(across, 1), (float)SDL_max(down, 1));
        f.density = SDL_GetWindowPixelDensity(window);
        f.letters = o->letters;
        if (level && !paused) {
            if (!play_advance(level, &run, now, p->blend, &f)) {
                ok = false;
                advance_failed = true;
                if (shell) shell->stopped = true;
                break;
            }
            if (shell && play_ended(level)) break;
            if (shell && local && f.duel.phase == VS_FINISHED) {
                paused = true;
                frozen = now;
                shell_pause(shell, level, true);
            }
        } else if (level) {
            /* The last picture stays under the menu. */
            if (!play_look(level, &f)) { ok = false; break; }
        } else if (practice) {
            if (!training_advance(practice, &run, now, p->blend, &f)) { ok = false; break; }
        } else if (!night_advance(&night, &run, now)) {
            ok = SDL_SetError("Clock moved backwards");
            break;
        }
        if (shell && level)
            f.toast = save_step(&saves, shell->profile.folder, level, f.stage, play_requested_clip(level) || save_clip, false);
        shake(&d, &motor, level && !local && p->rumble && !paused && play_shakes(level), SDL_GetTicksNS());
        if (shell) {
            const Fighters *pair = local ? play_fighters(level) : NULL;
            for (unsigned i = 0; i < 2; i++)
                shake(&shell->local[i].device, &motors[i], pair && p->rumble && !paused && pair->fighter[i].impact, SDL_GetTicksNS());
        }
        if (!game) f.view = night_view(&night, &run, p->blend);
        f.digest = run.digest;
        f.late = clock->late;
        f.blend = p->blend;
        f.overlay = p->overlay && !paused;
        f.cap = p->cap;
        f.pad = d.pad != NULL;
        const char *shot = now >= 800000000 || o->at ? o->capture : NULL;
        Present result = present(renderer, draw_frame, &f, shot);
        if (result == PRESENT_FAILED) { operation = "presentation"; ok = false; break; }
        if (result == PRESENT_SKIPPED) {
            SDL_Delay(10);
            continue;
        }
        if (shot) o->capture = NULL;
        uint64_t submitted = SDL_GetTicksNS() - d.origin;
        uint64_t interval = f.frames ? submitted - last : 0;
        meter_add(&f.meter, interval);
        if (!f.frames) first = submitted;
        last = submitted;
        ++f.frames;
        if (log && fprintf(log, "%" PRIu64 ",%" PRIu64 ",%" PRIu64 ",%" PRIu64
                           ",%" PRIu64 ",%" PRIu64 ",%.9f,%d,%" PRIu64 ",%u,%08" PRIx32 "\n",
                           f.frames, now, submitted, interval, clock->tick, clock->tick - prior,
                           f.view.alpha, f.view.cut, clock->late, p->cap, run.digest) < 0) {
            ok = SDL_SetError("Pacing log write failed");
            break;
        }
        if (!done) pace_wait(&pace, p->cap);
    }
    if (!ok) {
        /* A device close or a return to the shell can replace the SDL error. */
        SDL_Log("Session: %s", SDL_GetError());
        if (!advance_failed) diagnostics_failure(operation);
    }
    diagnostics_event("frames=%llu ticks=%llu late=%llu digest=%08x ok=%d",
                      (unsigned long long)f.frames, (unsigned long long)clock->tick,
                      (unsigned long long)clock->late, run.digest, ok);
    save_step(&saves, NULL, NULL, NULL, false, true);
    if (shell) for (unsigned i = 0; i < 2; ++i) shake(&shell->local[i].device, &motors[i], false, 0);
    shake(&d, &motor, false, 0);
    close_pad(&d);
    printf("frames=%" PRIu64 " submit_fps=%.2f ticks=%" PRIu64 " late=%" PRIu64
           " digest=%08" PRIx32 "\n", f.frames,
           last > first ? (double)(f.frames-1)*SECOND_NS/(last-first) : 0.0,
           clock->tick, clock->late, run.digest);
    if (game && o->replay && !o->at && ok && (clock->tick != clock_ticks(clock, end) || f.frames < 2))
        return SDL_SetError("Incomplete player replay");
    if (!game && ok && o->replay && (clock->tick != 90 || clock->consumed != REPLAY_COUNT ||
        run.digest != REPLAY_DIGEST || clock->late || f.frames < 2 || o->capture))
        return SDL_SetError("Incomplete replay or trace mismatch");
    return ok;
}

static const char usage[] =
    "absolute-zero                        main menu\n"
    "absolute-zero --export-diagnostics    save a local report and print its path\n"
    "absolute-zero --version              show build version and source revision\n"
    "absolute-zero --randomizer           straight to the Randomizer's menu\n"
    "absolute-zero --install FILE         install Mythologies for this user\n"
    "absolute-zero --install-trilogy FILE install optional Trilogy resources\n"
    "absolute-zero --rom MKMSZ.z64        straight into the campaign, without menus\n"
    "  [--continue | --stage NAME] [--checkpoint N] [--difficulty 0-4] [--campaign | --temple | --solo | --duel]\n"
    "  [--tour] [--replay | --verify]\n"
    "either: [--fps 0|30|60|90|120|144|165|240|360] [--gpu vulkan|d3d12|auto] [--mute] [--compact | --size WIDTHxHEIGHT]\n"
    "  [--no-overlay] [--latest] [--set KEY=VALUE]...\n"
    "\nFor development\n"
    "  --night-signal                     timing demo without game data\n"
    "  --replay [--log FILE.csv] [--capture FILE.png]\n"
    "                                     the demo's scripted run\n"
    "  --rom FILE [--stage NAME ... | --replay [--temple]] --at STEP --capture FILE.png\n"
    "                                     a picture of one step\n"
    "  --menu-tour FOLDER [--rom FILE]    write a picture of every menu\n"
    "  --verify-clip FILE FOLDER         replay against an installed data folder offline\n"
    "  --check-audio                      list the audio drivers\n"
    "--temple selects the Aurora IV regression (checkpoints 0-5).\n";

static void window_icon(SDL_Window *window)
{
    enum { SIDE = 256 };
    uint32_t *pixels = artwork_pixels(app_mark, SIDE, SIDE, 2);
    SDL_Surface *icon = pixels ? SDL_CreateSurfaceFrom(SIDE, SIDE, SDL_PIXELFORMAT_RGBA32, pixels, SIDE * 4) : NULL;
    /* Some desktops only take it from the desktop entry. */
    if (icon) SDL_SetWindowIcon(window, icon);
    SDL_DestroySurface(icon);
    SDL_free(pixels);
}

/* Menus, splash and game in turn until the player exits. */
static bool application(SDL_Window *window, Renderer *r, Options *o, Profile *profile)
{
    Shell shell;
    shell_open(&shell, window, r, o, profile);
    if (o->randomizer) shell_randomizer(&shell);
    bool ok = true;
    Play *game;
    while (ok && !shell.quit) {
        game = shell_menu(&shell);
        if (shell.watch) {
            viewer(&shell, o);
            continue;
        }
        if (!game) break;
        ok = session(window, r, o, NULL, NULL, &game, &shell);
        play_close(game);
        o->prefs.overlay = false;
        if (shell.quit) break;
        char problem[160] = "";
        if (!ok && shell.stopped) {
            SDL_strlcpy(problem, "Game stopped. Your save is unchanged. See Options > Export diagnostics.", sizeof problem);
            ok = true;
        }
        shell.stopped = false;
        shell_return(&shell, *problem ? problem : NULL);
    }
    ok = ok && !shell.failed;
    shell_close(&shell);
    return ok;
}

static bool start_diagnostics(void)
{
    char *folder = data_folder();
    bool ok = diagnostics_open(folder, AZ_BUILD_INFO);
    SDL_free(folder);
    if (!ok) SDL_Log("Local diagnostics unavailable");
    return ok;
}

/* Exercise the actual shipped reader, including on another platform.
 * Never open the user's profile, import files, contact services or connect
 * an audio device. The only inputs are the clip and the named installation. */
static bool verify_clip(const char *path, const char *directory)
{
    Clip *clip = clip_load(path);
    if (!clip) return false;
    Roster roster = {0};
    char *folder = join_path(directory, "/");
    char *rom = folder ? resources_find(folder, MYTHOLOGIES) : NULL;
    char *donor = folder && clip->rules.donor ? resources_find(folder, TRILOGY) : NULL;
    char *characters = folder ? join_path(folder, "characters") : NULL;
    if (characters) roster_open(&roster, characters);
    Play *reader = rom ? watch_open(rom, donor, &roster, clip, true) : NULL;
    Frame frame = {0};
    bool ok = reader && watch_reach(reader, clip->info.ticks, 1, &frame);
    if (ok) printf("Simulation %u, %u ticks, %u checks matched\n", clip->info.simulation,
                   clip->info.ticks, clip->info.ticks - clip_first(clip));
    char error[256];
    if (!ok) SDL_strlcpy(error, rom ? SDL_GetError() : "Install the game in this folder", sizeof error);
    play_close(reader);
    roster_close(&roster);
    SDL_free(characters);
    SDL_free(donor);
    SDL_free(rom);
    SDL_free(folder);
    clip_free(clip);
    return ok || SDL_SetError("%s", error);
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--version")) {
        puts(AZ_BUILD_INFO);
        return 0;
    }
    if (argc == 4 && !strcmp(argv[1], "--verify-clip")) {
        if (verify_clip(argv[2], argv[3])) return 0;
        fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }
    if (argc == 2 && !strcmp(argv[1], "--export-diagnostics")) {
        bool ok = start_diagnostics() && diagnostics_export();
        if (ok) printf("%sdiagnostics.txt\n", diagnostics_directory());
        diagnostics_close();
        return ok ? 0 : 1;
    }
    SDL_Log("%s", AZ_BUILD_INFO);
#ifdef _WIN32
    /* Started from Explorer, a console holds this program alone. */
    DWORD owner[2];
    if (GetConsoleProcessList(owner, 2) == 1) FreeConsole();
#endif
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
    if (argc == 3 && (!strcmp(argv[1], "--install") || !strcmp(argv[1], "--install-trilogy"))) {
        start_diagnostics();
        char *folder = data_folder();
        char *path = resources_install(folder, !strcmp(argv[1], "--install") ? MYTHOLOGIES : TRILOGY, argv[2]);
        const bool ok = path != NULL;
        if (ok) puts(path);
        else SDL_Log("Installation failed: %s", SDL_GetError());
        diagnostics_event("install donor=%d ok=%d", !strcmp(argv[1], "--install-trilogy"), ok);
        diagnostics_close();
        SDL_free(path);
        SDL_free(folder);
        return ok ? 0 : 1;
    }
    Options o = {0};
    o.prefs = defaults();
    o.difficulty = 2;
    if (!options(argc, argv, &o)) {
        fputs(usage, stdout);
        return argc == 2 && !strcmp(argv[1], "--help") ? 0 : 2;
    }
    if (o.temple) o.prefs.overlay = false;
    if (o.verify) {
        bool good = o.campaign ? campaign_verify(o.rom) : o.temple ? play_verify(o.rom) : training_verify(o.rom, o.duel);
        if (!good) SDL_Log("Verification: %s", SDL_GetError());
        return good ? 0 : 1;
    }
    FILE *log = o.log ? fopen(o.log, "w") : NULL;
    if (o.log && !log) { perror(o.log); return 1; }
    SDL_SetAppMetadata("Absolute Zero", AZ_VERSION, "absolute-zero");
    /* Reference runs must leave the player's data directory alone. */
    if (!o.replay && !o.menus) start_diagnostics();
    bool ok = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
    Profile profile = {0};
    if (o.app) {
        /* Saved preferences first, then this launch's own choices. Only the
         * application itself reads or writes them. */
        profile_open(&profile, data_folder());
        o = (Options){0};
        o.prefs = profile.prefs;
        options(argc, argv, &o);
        o.prefs.overlay = false;
    }
    Play *level = NULL;
    if (ok && o.temple)
        level = o.campaign ? open_campaign(o.rom, o.replay, o.muted, o.stage, o.checkpoint, o.difficulty, o.resume)
                           : play_open(o.rom, o.replay, o.muted, o.checkpoint, o.difficulty);
    Training *game = ok && o.rom && !o.temple ? training_open(o.rom, o.replay, false, o.duel) : NULL;
    if (o.rom && !game && !level) {
        SDL_Log("Player: %s", SDL_GetError());
        ok = false;
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (o.prefs.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    if (o.at) flags = SDL_WINDOW_HIDDEN;
    const char *title = game ? "Absolute Zero  /  Practice" : o.demo ? "Absolute Zero  /  Night Signal" : "Absolute Zero";
    SDL_Window *window = ok ? SDL_CreateWindow(title, o.width ? o.width : 1280, o.height ? o.height : 720, flags) : NULL;
    if (window) {
        SDL_SetWindowMinimumSize(window, 640, 360);
        window_icon(window);
    }
    Typefaces type;
    ok = typefaces_open(&type, o.app ? profile.folder : NULL) && ok;
    const RendererConfig config = typefaces_config(&type);
    o.letters = lettering_source(type.letters);
    Renderer *r = window ? renderer_open(window, o.gpu, &config) : NULL;
    /* Without a terminal this is the only place to say it. */
    if (o.app && !r)
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Absolute Zero",
                                 "The window can't be opened. A graphics driver with Vulkan support is needed.", NULL);
    if (r) diagnostics_event("video=%s gpu=%s", SDL_GetCurrentVideoDriver(), renderer_backend(r));
    if (!r) {
        SDL_Log("Startup: %s", SDL_GetError());
        if (window) diagnostics_failure("renderer startup");
        else if (o.rom && !game && !level && o.temple) diagnostics_event("campaign unavailable");
        else diagnostics_failure("window or player startup");
        ok = false;
    } else if (o.menus) ok = shell_tour(window, r, &o);
    else if (o.app) ok = application(window, r, &o, &profile);
    else {
        bool started_with_player = game || level;
        ok = session(window, r, &o, log, game, &level, NULL);
        if (ok && !started_with_player && level) {
            SDL_SetWindowTitle(window, "Absolute Zero");
            ok = session(window, r, &o, NULL, NULL, &level, NULL);
        }
    }
    play_close(level);
    training_close(game);
    if (log && fclose(log)) { perror(o.log); ok = false; }
    profile_close(&profile);
    renderer_close(r);
    typefaces_close(&type);
    if (window) SDL_DestroyWindow(window);
    diagnostics_event("exit ok=%d", ok);
    diagnostics_close();
    SDL_Quit();
    return ok ? 0 : 1;
}
