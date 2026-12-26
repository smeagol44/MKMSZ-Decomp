#include "shell.h"
#include <byward/diagnostics.h>

/* No live session, desk polling, shortcuts, profile commits or input
 * routing here. Reaching a tick depends only on the file and its entry. */
typedef struct {
    bool paused, done;
    Uint64 origin, frozen;
} Transport;

static void controls(Shell *s, Play *p, Transport *t)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        renderer_event(&e);
        if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            t->done = s->quit = true;
            return;
        }
        if (e.type == SDL_EVENT_GAMEPAD_ADDED || e.type == SDL_EVENT_GAMEPAD_REMOVED) {
            shell_event(s, &e);
            continue;
        }
        shell_focus(s, p, &e);
        const bool key = e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat;
        const bool button = e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN;
        if ((key && (e.key.scancode == SDL_SCANCODE_ESCAPE || e.key.scancode == SDL_SCANCODE_BACKSPACE)) ||
            (button && e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST)) {
            t->done = true;
            return;
        }
        if (!t->origin) continue;
        if ((key && (e.key.scancode == SDL_SCANCODE_SPACE || e.key.scancode == SDL_SCANCODE_RETURN)) ||
            (button && (e.gbutton.button == SDL_GAMEPAD_BUTTON_START || e.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH)) ||
            (!t->paused && e.type == SDL_EVENT_WINDOW_FOCUS_LOST && s->live->background_pause)) {
            t->paused = !t->paused;
            Uint64 now = SDL_GetTicksNS();
            if (t->paused) t->frozen = now;
            else t->origin += now - t->frozen;
            play_pause(p, t->paused);
        }
    }
}

static bool show(Shell *s, const Options *o, Play *p, const Clip *clip)
{
    const Settings *look = s->live;
    const unsigned start = clip_first(clip), end = clip->info.ticks;
    /* Exact multiples of a 60 Hz interval, including rate changes made
     * before the visible part. Keep fractional nanoseconds until display. */
    unsigned times[CLIP_WINDOW + 1] = {0}, event = 0;
    unsigned units = clip->info.start.mode == PLAY_TRAINING ? 4u >> lesson_start(clip->info.simulation).speed : 2;
    for (unsigned i = start; i < end; ++i) {
        while (event < clip->count && clip->events[event].tick <= i) {
            if (clip->info.start.mode == PLAY_TRAINING) units = 4u >> clip->events[event].edit.lesson.speed;
            event++;
        }
        times[i - start + 1] = times[i - start] + units;
    }
    const Uint64 duration = times[end - start] * SDL_NS_PER_SECOND / 60;
    unsigned tick = 0;
    Transport t = {0};
    Pace pace = {SDL_GetTicksNS(), 0, look->cap};
    Frame f = {.look = look, .letters = o->letters, .blend = look->blend};
    for (;;) {
        controls(s, p, &t);
        if (t.done) return true;
        int width = 0, height = 0;
        SDL_GetWindowSize(s->window, &width, &height);
        f.shape = picture_shape(look, (float)SDL_max(width, 1), (float)SDL_max(height, 1));
        f.density = SDL_GetWindowPixelDensity(s->window);
        char progress[96];
        bool last = false;
        if (tick < start) {
            /* Rebuild without presenting the prefix or playing it aloud.
             * Keep the window alive and cancellation responsive. */
            Uint64 until = SDL_GetTicksNS() + 10 * SDL_NS_PER_MS;
            do {
                ++tick;
                if (!watch_reach(p, tick, 1, &f)) return false;
            } while (tick < start && SDL_GetTicksNS() < until);
            SDL_snprintf(progress, sizeof progress, "Preparing replay   %u%%", tick * 100 / start);
            f.front = &s->front;
            f.stage = NULL;
            f.toast = progress;
        } else {
            Uint64 now = t.paused ? t.frozen : SDL_GetTicksNS();
            if (!t.origin) t.origin = now;
            Uint64 elapsed = now - t.origin;
            last = elapsed >= duration;
            Uint64 scaled = SDL_min(duration, elapsed) * 60;
            if (tick == start) ++tick;
            while (tick < end && times[tick - start] * SDL_NS_PER_SECOND <= scaled) ++tick;
            unsigned prev = times[tick - start - 1];
            double alpha = !look->blend || last ? 1 : (double)(scaled - prev * SDL_NS_PER_SECOND) /
                           (1e9 * (times[tick - start] - prev));
            f.front = NULL;
            f.toast = t.paused ? (s->devices.pad ? "Paused    Start to resume    B to quit" :
                                                   "Paused    Space to resume    Esc to quit") : NULL;
            if (!watch_reach(p, tick, alpha, &f)) return false;
        }
        Present shown = present(s->renderer, draw_frame, &f, NULL);
        if (shown == PRESENT_FAILED) return SDL_SetError("Could not display replay");
        if (last) return true;
        if (shown == PRESENT_SKIPPED) SDL_Delay(10);
        else pace_wait(&pace, t.paused ? 30 : look->cap);
    }
}

void viewer(Shell *s, const Options *o)
{
    Front *f = &s->front;
    Gallery *g = &f->gallery;
    s->watch = false;
    if (!g->count) return;
    SDL_HideCursor();
    open_pad(&s->devices);
    Clip *clip = clip_load(g->cards[g->at].path);
    Play *p = clip ? watch_open(s->rom, s->desk.donor, s->desk.roster, clip, s->muted) : NULL;
    if (p) {
        const Settings *look = s->live;
        play_levels(p, (MixerLevels){s->away && look->background_sound ? 0 : look->volume,
                                     look->music, look->effects, look->mono != 0});
        diagnostics_event("watch mode=%d stage=%u ticks=%u prefix=%u", clip->info.start.mode,
                          clip->info.stage, clip->info.ticks, clip_first(clip));
    }
    f->notice[0] = 0;
    if (!p || !show(s, o, p, clip)) {
        f->good = false;
        SDL_strlcpy(f->notice, SDL_GetError(), sizeof f->notice);
        diagnostics_event("replay stopped");
    }
    play_close(p);
    clip_free(clip);
    close_pad(&s->devices);
    SDL_zeroa(s->devices.axes);
    s->held = -1;
    g->refresh = true;
    if (f->input == INPUT_MOUSE) SDL_ShowCursor();
}
