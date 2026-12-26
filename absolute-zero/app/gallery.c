#include "frontend.h"
#include <byward/files.h>
#include <limits.h>
#include <string.h>

/* The worker touches only its own index. A gallery with thousands of
 * files never decodes thousands of pictures or blocks on their headers. */
typedef struct Scan {
    SDL_Thread *thread;
    char *folder;
    Card *cards;
    int count, capacity;
    SDL_AtomicInt stop;
} Scan;

static void release(Card *cards, int count)
{
    for (int i = 0; i < count; ++i) {
        SDL_free(cards[i].path);
        SDL_free(cards[i].still);
    }
    SDL_free(cards);
}

static void stop(Scan *s)
{
    if (!s) return;
    SDL_SetAtomicInt(&s->stop, 1);
    if (s->thread) SDL_WaitThread(s->thread, NULL);
    release(s->cards, s->count);
    SDL_free(s->folder);
    SDL_free(s);
}

void gallery_close(Gallery *g)
{
    stop(g->scan);
    release(g->cards, g->count);
    SDL_free(g->folder);
    *g = (Gallery){0};
}

static SDL_EnumerationResult SDLCALL visit(void *context, const char *folder, const char *name)
{
    Scan *s = context;
    if (SDL_GetAtomicInt(&s->stop)) return SDL_ENUM_SUCCESS;
    size_t len = SDL_strlen(name), suffix = sizeof CLIP_SUFFIX - 1;
    if (len <= suffix || SDL_strcasecmp(name + len - suffix, CLIP_SUFFIX) || SDL_strpbrk(name, "/\\:"))
        return SDL_ENUM_CONTINUE;
    if (s->count == s->capacity) {
        if (s->capacity > INT_MAX / 2) return SDL_ENUM_FAILURE;
        int cap = s->capacity ? 2 * s->capacity : 64;
        Card *cards = SDL_realloc(s->cards, (size_t)cap * sizeof *cards);
        if (!cards) return SDL_ENUM_FAILURE;
        s->cards = cards;
        s->capacity = cap;
    }
    char *path = join_path(folder, name);
    SDL_PathInfo file;
    if (path && SDL_GetPathInfo(path, &file) && file.type == SDL_PATHTYPE_FILE) {
        Card *card = &s->cards[s->count++];
        *card = (Card){.path = path, .size = file.size, .modified = file.modify_time};
        card->valid = clip_info(path, &card->info);
        if (!card->valid) card->info.when = file.modify_time;
        SDL_DateTime t;
        if (SDL_TimeToDateTime(card->info.when, &t, true))
            SDL_snprintf(card->date, sizeof card->date, "%04d-%02d-%02d   %02d:%02d:%02d",
                         t.year, t.month, t.day, t.hour, t.minute, t.second);
    } else SDL_free(path);
    return SDL_ENUM_CONTINUE;
}

static int SDLCALL newest(const void *a, const void *b)
{
    const Card *x = a, *y = b;
    if (x->info.when != y->info.when) return x->info.when < y->info.when ? 1 : -1;
    return SDL_strcmp(y->path, x->path);
}

static int SDLCALL scan(void *context)
{
    Scan *s = context;
    if (!SDL_CreateDirectory(s->folder) || !SDL_EnumerateDirectory(s->folder, visit, s)) return 1;
    if (s->count > 1) SDL_qsort(s->cards, (size_t)s->count, sizeof *s->cards, newest);
    return 0;
}

static void pictures(Gallery *g, int old)
{
    static uint64_t key;
    for (int i = SDL_max(0, old - 1); i < g->count && i <= old + 1; ++i) {
        Card *c = g->cards + i;
        if (SDL_abs(g->at - i) > 1) {
            SDL_free(c->still);
            c->still = NULL;
            c->key = 0;
        }
    }
    for (int i = SDL_max(0, g->at - 1); i < g->count && i <= g->at + 1; ++i) {
        Card *c = g->cards + i;
        if (!c->key && c->valid) {
            c->still = preview_read(c->path);
            c->key = ++key;
        }
    }
}

static void message(Front *f, const char *text)
{
    f->good = false;
    SDL_strlcpy(f->notice, text, sizeof f->notice);
}

void gallery_poll(Front *f, bool wait)
{
    Gallery *g = &f->gallery;
    if (!g->folder || g->dialog != BROWSE_CLIPS) return;
    if (!g->scan && (g->refresh || SDL_GetTicks() >= g->next)) {
        SDL_PathInfo file;
        g->next = SDL_GetTicks() + 1000;
        SDL_Time changed = SDL_GetPathInfo(g->folder, &file) ? file.modify_time : 0;
        if (!g->refresh && g->modified == changed) return;
        g->modified = changed;
        g->refresh = false;
        Scan *s = SDL_calloc(1, sizeof *s);
        if (s) s->folder = SDL_strdup(g->folder);
        if (s && s->folder) s->thread = SDL_CreateThread(scan, "Index replays", s);
        if (!s || !s->thread) {
            stop(s);
            message(f, "Could not open the replays folder");
            return;
        }
        g->scan = s;
    }
    Scan *s = g->scan;
    if (!s || (!wait && SDL_GetThreadState(s->thread) != SDL_THREAD_COMPLETE)) return;
    int status = 1;
    SDL_WaitThread(s->thread, &status);
    s->thread = NULL;
    if (!status) {
        if (g->count) {
            const char *path = g->cards[g->at].path;
            for (int i = 0; i < s->count; ++i) {
                if (!SDL_strcmp(path, s->cards[i].path)) { g->at = i; break; }
            }
        } else if (s->count) g->focus = SHELF;
        release(g->cards, g->count);
        g->cards = s->cards;
        g->count = s->count;
        s->cards = NULL;
        s->count = 0;
        g->at = SDL_clamp(g->at, 0, SDL_max(0, g->count - 1));
        if (!g->count && g->focus == SHELF) g->focus = FOLDER;
        pictures(g, g->at);
    } else message(f, "Could not read the replays folder");
    stop(s);
    g->scan = NULL;
}

static void erase(Front *f)
{
    Gallery *g = &f->gallery;
    Card *c = &g->cards[g->at];
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(c->path, &info) || info.type != SDL_PATHTYPE_FILE ||
        info.modify_time != c->modified || info.size != c->size)
        message(f, "The replay changed. Select it again.");
    else if (!SDL_RemovePath(c->path)) message(f, "Could not delete replay");
    else {
        preview_remove(c->path);
        message(f, "Replay deleted");
        f->good = true;
    }
    /* An older scan may have found this file. Never put it back. */
    stop(g->scan);
    g->scan = NULL;
    g->refresh = true;
    g->dialog = BROWSE_CLIPS;
}

static void shift(Front *f, int direction)
{
    Gallery *g = &f->gallery;
    int old = g->at;
    if (old + direction < 0 || old + direction >= g->count) return;
    g->at += direction;
    g->slide = (float)direction;
    pictures(g, old);
    f->cue = CUE_MOVE;
}

/* False asks the front end to go back to Extras. */
bool gallery_nav(Front *f, int nav)
{
    Gallery *g = &f->gallery;
    f->notice[0] = 0;
    if (nav == NAV_BACK) {
        f->cue = CUE_BACK;
        if (g->dialog == BROWSE_CLIPS) return false;
        g->dialog = BROWSE_CLIPS;
    } else if (nav == NAV_ACCEPT) {
        f->cue = CUE_PICK;
        if (g->dialog == CONFIRM) {
            if (g->option) erase(f);
            else {
                g->dialog = BROWSE_CLIPS;
                f->cue = CUE_BACK;
            }
        } else if (g->dialog == ACTIONS) {
            if (g->option) g->dialog = CONFIRM;
            else {
                g->dialog = BROWSE_CLIPS;
                f->request = REQUEST_WATCH;
            }
            g->option = 0;
        } else if (g->focus == RETURN) {
            f->cue = CUE_BACK;
            return false;
        } else if (g->focus == FOLDER) f->request = REQUEST_REPLAYS_FOLDER;
        else if (g->count) {
            g->dialog = ACTIONS;
            g->option = 0;
        }
    } else if (nav <= NAV_RIGHT) {
        f->cue = CUE_MOVE;
        if (g->dialog != BROWSE_CLIPS) g->option ^= 1;
        else if ((nav == NAV_LEFT || nav == NAV_RIGHT) && g->focus == SHELF)
            shift(f, nav == NAV_LEFT ? -1 : 1);
        else if (g->count && (nav == NAV_UP || nav == NAV_DOWN))
            g->focus = g->focus == SHELF ? FOLDER : SHELF;
        else g->focus = g->focus == FOLDER ? RETURN : FOLDER;
    }
    return true;
}

void gallery_point(Front *f, float x, float y, bool click)
{
    Gallery *g = &f->gallery;
    if (g->dialog != BROWSE_CLIPS) {
        if (y < 372 || y > 434 || x < 376 || x > 904) return;
        g->option = x >= 640;
    } else if (y >= 584 && y <= 638 && x >= 279 && x <= 1001) {
        g->focus = x < 744 ? FOLDER : RETURN;
    } else if (y >= 121 && y <= 516 && g->count) {
        g->focus = SHELF;
        if (x < 406 || x > 874) {
            if (click) shift(f, x < 406 ? -1 : 1);
            return;
        }
    } else return;
    if (click) front_nav(f, NAV_ACCEPT);
}
