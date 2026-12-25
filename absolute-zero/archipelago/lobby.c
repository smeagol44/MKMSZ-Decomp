#include "lobby.h"
#include "hud.h"
#include <SDL3/SDL.h>
#include <byward/files.h>
#include <time.h>

enum { KEEP_STEPS = 300, DEATH_WAITS = 3000, GOODBYE = 1500, MANY_ITEMS = 3, SAVE_PAUSE = 2000 };
static const char file_seat[] = "session.txt";

static void tell(Lobby *l, uint64_t now, bool mine, const char *format, ...) SDL_PRINTF_VARARG_FUNC(4);
static void tell(Lobby *l, uint64_t now, bool mine, const char *format, ...)
{
    char text[2 * sizeof l->feed[0].text];
    va_list list;
    va_start(list, format);
    SDL_vsnprintf(text, sizeof text, format, list);
    va_end(list);
    FeedLine *line = &l->feed[l->feed_count++ % FEED];
    client_clean(line->text, sizeof line->text, text);
    line->at = now;
    line->mine = mine;
}

/* ---- Files ----------------------------------------------------------------- */

/* A folder of a session, or a file in it. SDL_free() it. */
static char *path_of(const Lobby *l, const char *folder, const char *file)
{
    char *path = NULL;
    if (!l->folder || SDL_asprintf(&path, "%s%s%s%s", l->folder, folder, file ? "/" : "", file ? file : "") < 0) return NULL;
    return path;
}

static bool load(const Lobby *l, const char *folder, Seat *seat)
{
    char *path = path_of(l, folder, file_seat), *text = path ? SDL_LoadFile(path, NULL) : NULL;
    const bool good = text && seat_read(seat, text);
    SDL_free(text);
    SDL_free(path);
    return good;
}

/* The whole session in one file, replaced in one step. */
static bool save(Lobby *l)
{
    char folder[SEAT_FOLDER], *text = SDL_malloc(SEAT_FILE);
    seat_folder(&l->seat, folder);
    l->seat.played = (int64_t)time(NULL);
    char *in = path_of(l, folder, NULL), *path = path_of(l, folder, file_seat);
    const size_t n = text ? seat_write(&l->seat, text, SEAT_FILE) : SEAT_FILE;
    const bool good = n < SEAT_FILE && path && SDL_CreateDirectory(in) && replace_file(path, text, n);
    if (!good && !l->unsaved) {
        SDL_Log("Archipelago: %s", l->folder ? SDL_GetError() : "no folder");
        tell(l, SDL_GetTicks(), true, "The session can't be saved. Check free space");
    } else if (good && l->unsaved) tell(l, SDL_GetTicks(), true, "The session is saved again");
    l->unsaved = !good;
    /* After a failure `written` stays behind, so that the next keep() tries again. */
    if (good && l->written) *l->written = l->seat;
    if (!good) l->save_again = SDL_GetTicks() + SAVE_PAUSE;
    SDL_free(text);
    SDL_free(in);
    SDL_free(path);
    return good;
}

bool lobby_kept(const Lobby *l)
{
    return !l->unsaved;
}

/* At once if something was exchanged, else every ten seconds of play. all: the
 * player goes, so this is the time for whatever isn't in the file yet. */
static void keep(Lobby *l, bool all)
{
    if (l->unsaved && (all || SDL_GetTicks() >= l->save_again)) {
        save(l);
        return;
    }
    if (!l->written || l->unsaved) return;
    const Progress *now = &l->seat.run, *was = &l->written->run;
    const bool changed = SDL_memcmp(&now->share, &was->share, sizeof now->share) || SDL_memcmp(now->collected, was->collected, sizeof now->collected) ||
                         now->cleared != was->cleared || now->falls != was->falls || now->won != was->won || l->seat.death_link != l->written->death_link;
    if (changed || now->steps - was->steps >= KEEP_STEPS || (all && SDL_memcmp(now, was, sizeof *now))) save(l);
}

static SDL_EnumerationResult SDLCALL list_one(void *context, const char *directory, const char *name)
{
    Lobby *l = context;
    (void)directory;
    char *path = path_of(l, name, file_seat);
    if (path && SDL_strlen(name) < SEAT_FOLDER && SDL_GetPathInfo(path, NULL) && l->count < SEATS_MOST) {
        Seat *seat = SDL_malloc(sizeof *seat);
        SeatEntry *e = &l->entry[l->count++];
        SDL_zerop(e);
        SDL_strlcpy(e->folder, name, sizeof e->folder);
        e->damaged = !seat || !load(l, name, seat);
        if (!e->damaged) {
            SDL_strlcpy(e->name, seat->name, sizeof e->name);
            SDL_strlcpy(e->server, seat->server, sizeof e->server);
            for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i) e->found += run_has(&seat->run, i);
            e->won = seat_won(seat);
            e->played = seat->played;
        }
        SDL_free(seat);
    }
    SDL_free(path);
    return SDL_ENUM_CONTINUE;
}

static int SDLCALL latest(const void *a, const void *b)
{
    const SeatEntry *x = a, *y = b;
    return x->played != y->played ? (x->played < y->played) - (x->played > y->played) : SDL_strcmp(x->folder, y->folder);
}

void lobby_list(Lobby *l)
{
    l->count = 0;
    if (!l->folder) return;
    SDL_EnumerateDirectory(l->folder, list_one, l);
    SDL_qsort(l->entry, l->count, sizeof *l->entry, latest);
}

bool lobby_delete(Lobby *l, unsigned entry)
{
    if (entry >= l->count) return false;
    char *path = path_of(l, l->entry[entry].folder, file_seat), *folder = path_of(l, l->entry[entry].folder, NULL);
    const bool good = path && SDL_RemovePath(path);
    if (good) SDL_RemovePath(folder); /* which stays if the player put something there */
    SDL_free(path);
    SDL_free(folder);
    lobby_list(l);
    return good;
}

/* ---- Coming and going --------------------------------------------------------- */

void lobby_open(Lobby *l, const char *home)
{
    SDL_zerop(l);
    if (home) SDL_asprintf(&l->folder, "%sarchipelago/", home);
    l->written = SDL_calloc(1, sizeof *l->written);
}

bool lobby_save(Lobby *l)
{
    if (l->seated) keep(l, true);
    return !l->unsaved;
}

void lobby_leave(Lobby *l)
{
    lobby_save(l);
    link_close(&l->link, GOODBYE);
    l->seated = l->unsaved = false;
    l->feed_count = l->heard = l->news = 0;
}

void lobby_close(Lobby *l)
{
    lobby_leave(l);
    SDL_free(l->folder);
    SDL_free(l->written);
    SDL_zerop(l);
}

/* One for each installation, so that the server can tell two of them apart. */
static void own_id(const Lobby *l, char id[40])
{
    char *path = l->folder ? join_path(l->folder, "client.txt") : NULL;
    char *text = path ? SDL_LoadFile(path, NULL) : NULL;
    if (text && SDL_strlen(text) == 32) SDL_strlcpy(id, text, 40);
    else {
        for (int i = 0; i < 4; ++i) SDL_snprintf(id + 8 * i, 9, "%08x", (unsigned)SDL_rand_bits());
        if (path && (!SDL_CreateDirectory(l->folder) || !replace_file(path, id, 32))) SDL_Log("Archipelago: %s", SDL_GetError());
    }
    SDL_free(text);
    SDL_free(path);
}

static bool connect(Lobby *l, const char *server, const char *name, const char *password, const char *room, bool death_link, uint64_t now)
{
    ClientLogin login = {0};
    client_clean(login.name, sizeof login.name, name);
    client_clean(login.password, sizeof login.password, password);
    SDL_strlcpy(login.room, room, sizeof login.room);
    login.death_link = death_link;
    own_id(l, login.uuid);
    char *cache = l->folder ? join_path(l->folder, "names/") : NULL;
    const bool good = link_open(&l->link, server, &login, cache, *room, now);
    SDL_free(cache);
    l->heard = 0;
    return good;
}

bool lobby_join(Lobby *l, const char *server, const char *name, const char *password, uint64_t now)
{
    lobby_leave(l);
    return connect(l, server, name, password, "", false, now);
}

static bool plan(Lobby *l)
{
    RunOptions o;
    seat_options(&l->seat, &o);
    return plan_make(&o.plan, &l->plan);
}

bool lobby_sit(Lobby *l, unsigned entry, uint64_t now)
{
    lobby_leave(l);
    if (entry >= l->count || !load(l, l->entry[entry].folder, &l->seat) || !plan(l)) return false;
    l->seated = true;
    if (l->written) *l->written = l->seat;
    connect(l, l->seat.server, l->seat.name, l->seat.password, l->seat.room, l->seat.death_link, now);
    return true;
}

void lobby_move(Lobby *l, const char *server, const char *password, uint64_t now)
{
    if (!l->seated) return;
    link_close(&l->link, GOODBYE);
    client_clean(l->seat.server, sizeof l->seat.server, server);
    client_clean(l->seat.password, sizeof l->seat.password, password);
    save(l);
    connect(l, l->seat.server, l->seat.name, l->seat.password, l->seat.room, l->seat.death_link, now);
}

void lobby_death_link(Lobby *l, bool on)
{
    l->seat.death_link = on;
    client_death_link(&l->link.client, on);
    if (l->seated) keep(l, false);
}

/* The first moment in a room: the session that the player has there already,
 * or a new one. */
static void take_seat(Lobby *l, uint64_t now)
{
    const Client *c = &l->link.client;
    Seat *before = SDL_malloc(sizeof *before);
    char folder[SEAT_FOLDER];
    seat_new(&l->seat, c, l->link.server);
    seat_folder(&l->seat, folder);
    if (before && load(l, folder, before)) {
        l->seat = *before;
        seat_renew(&l->seat, c, l->link.server);
    }
    SDL_free(before);
    if (!plan(l)) return; /* can't be, after the client checked all of it */
    l->seated = true;
    l->link.lasting = true;
    SDL_strlcpy(l->link.client.login.room, c->room, sizeof l->link.client.login.room);
    client_death_link(&l->link.client, l->seat.death_link);
    save(l);
    lobby_list(l);
    tell(l, now, false, "Welcome, %s", client_player(c, c->slot));
}

/* ---- Between the server and the game ------------------------------------------- */

static void receive(Lobby *l, Stage *stage, uint64_t now)
{
    const Client *c = &l->link.client;
    Share *share = &l->seat.run.share;
    unsigned told = 0;
    const unsigned waiting = c->item_count > share->received ? c->item_count - share->received : 0;
    if (stage && !randomizer_ready(stage)) return;
    while (share->received < c->item_count) {
        const ApItem *item = &c->items[share->received];
        const int reward = client_reward(item->item);
        const bool own = item->player == l->seat.slot && item->place >= AP_FIRST_ID && item->place < AP_FIRST_ID + PLACES_WITH_CLEARS;
        const int place = own ? (int)(item->place - AP_FIRST_ID) : -1;
        /* What this version doesn't know is counted and passed over. */
        int page = -1;
        if (reward >= 0 && reward < FOREIGN) {
            page = stage ? randomizer_receive(stage, (Reward)reward, place) : run_receive(&l->seat.run, &l->plan, (Reward)reward, place);
            if (stage) randomizer_received(stage, share->received + 1);
        } else if (stage) randomizer_received(stage, share->received + 1);
        if (stage) l->seat.run = run_state(stage)->run;
        else ++share->received;
        if (page < 0) continue;
        ++told;
        if (waiting > MANY_ITEMS) continue;
        char what[96];
        reward_text(&l->plan, (Reward)reward, (unsigned)page, what, sizeof what);
        tell(l, now, true, "%s%s%s%s", what, own ? "" : " from ", own ? "" : client_player(c, item->player),
             page == NEWS_NO_ROOM ? "  -  it comes when there is room" : "");
    }
    if (told && waiting > MANY_ITEMS) tell(l, now, true, "%u items came in", told);
}

static void fall_together(Lobby *l, Stage *stage, uint64_t now)
{
    Client *c = &l->link.client;
    if (!c->deaths) l->death_at = now;
    /* Nobody falls who isn't in play, or was dead at the time. */
    else if (!stage || now - l->death_at > DEATH_WAITS) c->deaths = 0;
    else if (randomizer_ready(stage)) {
        randomizer_kill(stage);
        c->deaths = 0;
        if (*c->death_cause) tell(l, now, false, "%s", c->death_cause);
        else tell(l, now, false, "%s has fallen, and you with them", c->death_by);
    }
}

/* His own falls, of which every so many counts for the others. */
static void report_falls(Lobby *l)
{
    Seat *s = &l->seat;
    const uint32_t own = s->run.falls - SDL_min(s->run.share.mourned, s->run.falls), every = (uint32_t)s->rules.amnesty;
    const bool due = own / every > s->deaths / every;
    if (own == s->deaths) return;
    s->deaths = own;
    if (!due || !s->death_link || l->link.state != LINK_ON) return;
    char cause[AP_TEXT];
    const WorldStage *stage = world_stage(s->run.stage);
    SDL_snprintf(cause, sizeof cause, "%s has fallen in %s", client_player(&l->link.client, s->slot), stage ? stage->name : "battle");
    SDL_Time ticks;
    client_died(&l->link.client, cause, SDL_GetCurrentTime(&ticks) ? (double)ticks / 1e9 : 0);
}

static void tell_finds(Lobby *l, const Stage *stage, uint64_t now)
{
    const RunState *t = run_state(stage);
    for (; l->news < t->news_count; ++l->news) {
        const News *n = &t->news[l->news % NEWS];
        char what[128];
        if (t->news_count - l->news > NEWS) continue;
        seat_found(&l->seat, &l->plan, n->place, n->page, what, sizeof what);
        const bool foreign = n->reward >= FOREIGN;
        tell(l, now, true, "%s%s", what, n->page == NEWS_NO_ROOM ? "  -  it comes when there is room" : foreign && l->link.state != LINK_ON ? "  -  sent once you are online" : "");
    }
}

static void tell_lines(Lobby *l, uint64_t now)
{
    const Client *c = &l->link.client;
    for (; l->heard < c->line_count; ++l->heard) {
        const ApLine *line = &c->line[l->heard % AP_LINES];
        if (c->line_count - l->heard <= FEED && line->loud) tell(l, now, false, "%s", line->text);
    }
}

void lobby_enter(Lobby *l)
{
    l->news = 0;
    l->link.client.deaths = 0;
    client_playing(&l->link.client);
}

void lobby_return(Lobby *l)
{
    lobby_save(l);
}

void lobby_poll(Lobby *l, Stage *stage, uint64_t now)
{
    const LinkState before = l->link.state;
    link_poll(&l->link, now);
    const LinkState state = l->link.state;
    Client *c = &l->link.client;
    if (state == LINK_ON && !l->seated) take_seat(l, now);
    if (!l->seated) return;
    if (state == LINK_ON && before != LINK_ON && !seat_same(&l->seat, c)) {
        /* The room's name is the same, and what lies where isn't. */
        link_refuse(&l->link, "Another multiworld with this name is running at this address now. Your session stays as it is.");
        if (stage) l->seat.run = run_state(stage)->run;
        keep(l, false);
        return;
    }
    if (stage) l->seat.run = run_state(stage)->run;
    if (state == LINK_ON) {
        if (before != LINK_ON) {
            /* Names may have changed, and a new address is known to work. */
            seat_renew(&l->seat, c, l->link.server);
            if (stage) {
                client_playing(c);
                tell(l, now, false, "Online again");
            }
        }
        /* What was reached on another computer, or before this session's file was lost. */
        const uint8_t elsewhere = (uint8_t)(c->cleared | (client_has_won(c) ? 1u << (WORLD_STAGES - 1) : 0));
        if (stage) {
            randomizer_empty(stage, c->checked);
            randomizer_cleared(stage, elsewhere);
        }
        run_empty(&l->seat.run, c->checked);
        run_cleared(&l->seat.run, elsewhere);
        receive(l, stage, now);
        fall_together(l, stage, now);
        client_check(c, l->seat.run.collected);
        client_cleared(c, (uint8_t)((l->seat.run.cleared & ((1u << CLEAR_COUNT) - 1)) | (unsigned)l->seat.run.share.won << (WORLD_STAGES - 1)));
        if (seat_won(&l->seat)) client_won(c);
    } else if (before == LINK_ON && stage) tell(l, now, false, "Offline. You can go on, and it is sent later");
    report_falls(l);
    if (stage) tell_finds(l, stage, now);
    tell_lines(l, now);
    keep(l, false);
}

void lobby_state(const Lobby *l, uint64_t now, char *text, size_t size)
{
    const char *way = link_secure(&l->link) ? "encrypted" : "not encrypted";
    switch (l->link.state) {
    case LINK_OFF: SDL_strlcpy(text, "Offline", size); break;
    case LINK_TRYING: SDL_strlcpy(text, "Looking for the server", size); break;
    /* From here on it is known which way the connection went. */
    case LINK_JOINING:
        SDL_snprintf(text, size, "%s, %s", l->link.client.games_missing > 1 ? "Learning the names of the other games" : "Joining the multiworld", way);
        break;
    case LINK_ON: SDL_snprintf(text, size, "Online, %s", way); break;
    case LINK_WAITING:
        SDL_snprintf(text, size, "%s Next try in %u s.", l->link.error, l->link.again > now ? (unsigned)((l->link.again - now) / 1000 + 1) : 0);
        break;
    case LINK_FAILED: SDL_strlcpy(text, l->link.error, size); break;
    }
}
