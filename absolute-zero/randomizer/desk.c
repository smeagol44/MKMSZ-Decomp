#include "desk.h"
#include "cartridge.h"
#include "character.h"
#include "donor.h"
#include "extract.h"
#include "save_file.h"
#include "starter.h"
#include <SDL3/SDL.h>
#include <byward/files.h>
#include <stdlib.h>
#include <string.h>

enum { KEEP_STEPS = 300 }; /* write the run every ten seconds, and at each find */

static const char file_run[] = "run.txt", file_before[] = "previous-run.txt", file_extras[] = "extras.txt",
                  file_list[] = "spoiler.txt", file_story[] = "story.txt";

static char *load_text(const Desk *d, const char *name)
{
    char *path = d->folder ? join_path(d->folder, name) : NULL;
    char *text = path ? SDL_LoadFile(path, NULL) : NULL;
    SDL_free(path);
    return text;
}

static bool save_text(const Desk *d, const char *name, const char *text, size_t size)
{
    if (!d->folder) return SDL_SetError("No folder for the Randomizer");
    char *path = join_path(d->folder, name);
    const bool ok = path && SDL_CreateDirectory(d->folder) && replace_file(path, text, size);
    if (!ok) SDL_Log("Randomizer: %s: %s", name, SDL_GetError());
    SDL_free(path);
    return ok;
}

static bool save_run(Desk *d, const Choices *rules, const Progress *run)
{
    char text[4096];
    const size_t n = run_write(rules, run, text, sizeof text);
    if (n >= sizeof text || !save_text(d, file_run, text, n)) return false;
    d->written = *run;
    d->kept = run->steps;
    return true;
}

/* Keep a copy of the run's file, whatever is in it. True if there is none. */
static bool keep_run(const Desk *d)
{
    char *path = d->folder ? join_path(d->folder, file_run) : NULL;
    if (!path) return SDL_SetError("No folder for the Randomizer");
    size_t size = 0;
    bool ok = true;
    if (SDL_GetPathInfo(path, NULL)) {
        void *old = SDL_LoadFile(path, &size);
        ok = old && save_text(d, file_before, old, size);
        SDL_free(old);
    }
    SDL_free(path);
    return ok;
}

static void save_extras(Desk *d)
{
    char text[8192];
    const char *seed = d->hub.draft.seed;
    /* The rules of the last new run are kept as well, as a start for the next. */
    size_t n = choices_write(&d->hub.draft, 0, CHOICE_COUNT, text, sizeof text);
    n += (size_t)SDL_snprintf(text + n, sizeof text - n, "seed=%s\ndonor=%s\n", seed, d->donor ? d->donor : "");
    if (n < sizeof text) save_text(d, file_extras, text, n);
}

/* The story of each save slot has its choices beside its save. The first file
 * also says which slot is in use. */
static void save_tale(const Desk *d)
{
    const Hub *h = &d->hub;
    const char *folders[STORY_SLOTS] = {d->home, d->folder};
    for (int i = 0; i < STORY_SLOTS; ++i) {
        char text[4096];
        size_t n = choices_write(i == h->slot ? &h->tale : &h->parked, RUN_CHOICES, CHOICE_COUNT, text, sizeof text);
        if (!i && n < sizeof text) n += (size_t)SDL_snprintf(text + n, sizeof text - n, "slot=%d\n", h->slot + 1);
        char *path = folders[i] ? join_path(folders[i], file_story) : NULL;
        if (path && (n >= sizeof text || !SDL_CreateDirectory(folders[i]) || !replace_file(path, text, n))) SDL_Log("Story: %s", SDL_GetError());
        SDL_free(path);
    }
}

static char *line_of(const char *text, const char *key)
{
    const size_t n = strlen(key);
    for (const char *p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL)
        if (!strncmp(p, key, n) && p[n] == '=') return SDL_strndup(p + n + 1, strcspn(p + n + 1, "\r\n"));
    return NULL;
}

static bool load_run(Desk *d)
{
    Hub *h = &d->hub;
    char *text = load_text(d, file_run);
    RunOptions o;
    h->have_run = false;
    if (!text) return true;
    choices_default(&h->rules);
    const bool ok = run_read(&h->rules, &h->run, text);
    SDL_free(text);
    if (!ok) return false;
    choices_run(&h->rules, &o);
    h->have_run = plan_make(&o.plan, &h->plan);
    d->written = h->run;
    return h->have_run;
}

/* ---- The other image ------------------------------------------------------ */

/* The checked image, or NULL and why not. SDL_free() it. */
static uint8_t *load_donor(const char *path, const char **problem)
{
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    const Sint64 size = io ? SDL_GetIOSize(io) : -1;
    uint8_t *rom = size == DONOR_SIZE ? SDL_malloc(DONOR_SIZE) : NULL;
    *problem = "The Mortal Kombat Trilogy image can't be read.";
    if (io && size >= 0 && size != DONOR_SIZE) *problem = donor_check(NULL, (size_t)size);
    if (rom && SDL_ReadIO(io, rom, DONOR_SIZE) == DONOR_SIZE) {
        donor_order(rom, DONOR_SIZE);
        *problem = donor_check(rom, DONOR_SIZE);
    }
    if (io) SDL_CloseIO(io);
    if (!*problem) return rom;
    SDL_free(rom);
    return NULL;
}

/* ---- Characters ----------------------------------------------------------- */

static void look(Desk *d)
{
    Roster now = {0};
    if (d->characters) roster_open(&now, d->characters);
    /* The choices still point at the old members until the hub has the new ones. */
    Roster *kept = SDL_malloc(sizeof *kept);
    if (!kept) {
        roster_close(&now);
        return;
    }
    *kept = now;
    hub_roster(&d->hub, kept);
    if (d->roster) {
        roster_close(d->roster);
        SDL_free(d->roster);
    }
    d->roster = kept;
}

/* What the extras' file says. */
static void load_extras(Desk *d)
{
    char *text = load_text(d, file_extras);
    if (!text) return;
    choices_read(&d->hub.draft, 0, CHOICE_COUNT, text);
    char *seed = line_of(text, "seed"), *donor = line_of(text, "donor");
    if (seed) SDL_strlcpy(d->hub.draft.seed, seed, sizeof d->hub.draft.seed);
    if (donor && *donor && !d->donor) {
        d->donor = donor;
        donor = NULL;
    }
    SDL_free(seed);
    SDL_free(donor);
    SDL_free(text);
}

static void find_saves(Desk *d)
{
    d->hub.saved[0] = d->home ? saved_stage(d->home) : NULL;
    d->hub.saved[1] = d->folder ? saved_stage(d->folder) : NULL;
}

static void load_tale(Desk *d)
{
    Hub *h = &d->hub;
    char *path = d->home ? join_path(d->home, file_story) : NULL;
    char *first = path ? SDL_LoadFile(path, NULL) : NULL, *second = load_text(d, file_story);
    SDL_free(path);
    char *slot = first ? line_of(first, "slot") : NULL;
    if (first) choices_read(&h->tale, RUN_CHOICES, CHOICE_COUNT, first);
    if (second) choices_read(&h->parked, RUN_CHOICES, CHOICE_COUNT, second);
    const bool adopt = !second && h->saved[1];
    if (adopt) {
        /* An older version had a second story in the Randomizer's menu, with
         * the Randomizer's choices. It goes on with them in the second slot. */
        memcpy(h->parked.value + RUN_CHOICES, h->draft.value + RUN_CHOICES, sizeof(int) * (CHOICE_COUNT - RUN_CHOICES));
        SDL_strlcpy(h->parked.absent, h->draft.absent, sizeof h->parked.absent);
    }
    /* Whoever played only that one finds it first. */
    if (first ? slot && !strcmp(slot, "2") : adopt && !h->saved[0]) hub_swap(h);
    /* Now, before the Randomizer's choices change. */
    if (adopt) save_tale(d);
    SDL_free(slot);
    SDL_free(first);
    SDL_free(second);
}

/* The older characters, and if `missing` also those that aren't there. */
static bool import(Desk *d, const char *path, bool missing, RosterImport *done, char error[SOUL_REASON])
{
    const char *problem;
    *done = (RosterImport){0};
    if (!d->characters) {
        SDL_strlcpy(error, "There is no folder for characters.", SOUL_REASON);
        return false;
    }
    uint8_t *donor = load_donor(path, &problem);
    if (!donor) {
        SDL_strlcpy(error, problem, SOUL_REASON);
        return false;
    }
    const bool good = roster_import(d->roster, donor, d->characters, missing, done, error);
    SDL_free(donor);
    look(d);
    return good;
}

/* The last two parts of a path are enough to find it. */
static const char *place(const char *path)
{
    const char *at = path + SDL_strlen(path);
    for (int parts = 0; at > path && ((at[-1] != '/' && at[-1] != '\\') || ++parts < 2);) --at;
    return at;
}

static bool chose(const Choices *c, const RosterMember *m)
{
    return *c->absent ? !strcmp(c->absent, m->file.id) : choices_character(c) == m;
}

/* The one the hub's question was about. His saves go on with Sub-Zero. */
static void delete_character(Desk *d)
{
    Hub *h = &d->hub;
    const RosterMember *m = hub_target(h);
    char error[SOUL_REASON], kept[ROSTER_PATH], text[sizeof h->notice], name[SOUL_ID];
    if (!m || !d->characters) return;
    SDL_strlcpy(name, m->file.name, sizeof name);
    Choices *all[] = {&h->draft, &h->tale, &h->parked};
    bool his[SDL_arraysize(all)], changed[SDL_arraysize(all)];
    for (size_t i = 0; i < SDL_arraysize(all); ++i) {
        his[i] = chose(all[i], m);
        changed[i] = his[i] || choices_rival(all[i]) == m;
    }
    if (!roster_remove(m, d->characters, kept, error)) {
        hub_say(h, error, false);
        return;
    }
    for (size_t i = 0; i < SDL_arraysize(all); ++i) {
        if (!his[i]) continue;
        all[i]->value[CHOICE_FIGHTER] = 0;
        *all[i]->absent = 0;
    }
    look(d);
    if (changed[0]) save_extras(d);
    if (changed[1] || changed[2]) save_tale(d);
    if (*kept) SDL_snprintf(text, sizeof text, "%s is out of the list. The package is in %s", name, place(kept));
    else SDL_snprintf(text, sizeof text, "%s is deleted.", name);
    hub_say(h, text, true);
}

/* Import again what `what` says, from the image at `path`. False: that image
 * can't be used, with the reason. */
static bool renew(Desk *d, HubRequest what, const char *path, char error[SOUL_REASON])
{
    Hub *h = &d->hub;
    char text[sizeof h->notice], kept[ROSTER_PATH];
    if (what == HUB_UPDATE) {
        RosterImport done;
        if (!import(d, path, false, &done, error)) return false;
        SDL_snprintf(text, sizeof text, done.renewed == 1 ? "%u character is up to date now." : "%u characters are up to date now.", done.renewed);
        if (done.merged) SDL_snprintf(text + SDL_strlen(text), sizeof text - SDL_strlen(text), " %u of yours got everything that is new and kept your changes. The old packages are in characters-kept.", done.merged);
        if (done.stayed) SDL_snprintf(text + SDL_strlen(text), sizeof text - SDL_strlen(text), " %u that you changed stayed. Choose one under Manage characters to import it again.", done.stayed);
        hub_say(h, text, true);
        return true;
    }
    const RosterMember *m = hub_target(h);
    const char *problem;
    uint8_t *donor = m ? load_donor(path, &problem) : NULL;
    if (!m) return true;
    if (!donor) {
        SDL_strlcpy(error, problem, SOUL_REASON);
        return false;
    }
    const bool good = roster_renew(m, donor, d->characters, kept, error);
    SDL_free(donor);
    SDL_snprintf(text, sizeof text, "%s", good ? *kept ? "Imported again. The one before is in " : "Imported again." : error);
    if (good) SDL_strlcat(text, place(kept), sizeof text);
    look(d);
    hub_say(h, text, good);
    return true;
}

/* With the image that is known, or else the player shows where it is. */
static void import_again(Desk *d, HubRequest what)
{
    char error[SOUL_REASON] = "";
    if (!d->characters || (d->donor && renew(d, what, d->donor, error))) return;
    d->waiting = what;
    d->hub.request = HUB_IMAGE;
    hub_say(&d->hub, "Choose your Mortal Kombat Trilogy image.", true);
}

static bool from_donor(const char *id)
{
    return extract_find(id) >= 0;
}

static void remember_donor(Desk *d, const char *path)
{
    char *donor = SDL_strdup(path);
    if (!donor) return;
    SDL_free(d->donor);
    d->donor = donor; /* also for Toasty and the voices */
    save_extras(d);
}

/* Why the chosen character can't be played and what helps. False if he can.
 * `reason`: of an import that failed, or "". */
static bool tell_absent(const Desk *d, const Choices *c, const char *reason, char *text, size_t size)
{
    const char *name = choices_absent(c);
    if (!name) return false;
    for (unsigned i = 0; d->roster && i < d->roster->count; ++i) {
        const SoulEntry *file = &d->roster->member[i].file;
        if (*file->error && (!strcmp(file->id, c->absent) || !strcmp(file->name, c->absent))) {
            SDL_snprintf(text, size, "%s is damaged. Repair the package or choose another fighter. %s", name, file->error);
            return true;
        }
    }
    SDL_snprintf(text, size, "%s isn't installed. Import the character again (main menu, Extras, S.O.U.L.) or choose another fighter. %s", name, reason);
    return true;
}

static bool is_package(const char *path)
{
    const char *dot = SDL_strrchr(path, '.');
    SDL_PathInfo info;
    return (dot && !SDL_strcasecmp(dot, SOUL_ENDING)) || (SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_DIRECTORY);
}

void desk_import(Desk *d, const char *path)
{
    char error[SOUL_REASON] = "There is no folder for characters.", id[SOUL_ID], text[192], kept[ROSTER_PATH];
    const HubRequest waiting = d->waiting;
    d->waiting = HUB_NOTHING;
    if (!hub_imports(&d->hub)) {
        hub_say(&d->hub, "Characters are imported on the main menu: Extras, S.O.U.L.", false);
        return;
    }
    if (is_package(path)) {
        const bool good = d->characters && roster_install(path, d->characters, id, kept, error);
        if (good) {
            look(d);
            hub_seek(&d->hub, id);
            const int at = roster_find(d->roster, id);
            SDL_snprintf(text, sizeof text, *kept ? "%s is installed. The one before is in %s" : "%s is installed.",
                         at < 0 ? id : d->roster->member[at].file.name, place(kept));
        }
        hub_say(&d->hub, good ? text : error, good);
        return;
    }
    /* The image that was asked for, unless the player went elsewhere since. */
    if (waiting && d->hub.screen == (waiting == HUB_AGAIN ? HUB_MEMBER : HUB_SOUL)) {
        if (renew(d, waiting, path, error)) remember_donor(d, path);
        else hub_say(&d->hub, error, false);
        return;
    }
    RosterImport done;
    if (!import(d, path, true, &done, error)) {
        hub_say(&d->hub, error, false);
        return;
    }
    remember_donor(d, path);
    size_t n = 0;
    *text = 0;
    if (done.fresh) n += (size_t)SDL_snprintf(text, sizeof text, done.fresh == 1 ? "%u new character is ready. " : "%u new characters are ready. ", done.fresh);
    if (done.renewed) n += (size_t)SDL_snprintf(text + n, sizeof text - n, done.renewed == 1 ? "%u older one is up to date now. " : "%u older ones are up to date now. ", done.renewed);
    if (done.merged) n += (size_t)SDL_snprintf(text + n, sizeof text - n, "%u that you changed got the rest that is new. The old packages are in characters-kept. ", done.merged);
    if (done.stayed) SDL_snprintf(text + n, sizeof text - n, "%u that you changed stayed as before.", done.stayed);
    hub_say(&d->hub, *text ? text : "All of its fighters are installed already. Manage characters can import one again.", true);
}

static void open_characters(Desk *d)
{
    char text[192], *url = NULL;
    if (!d->characters || !soul_folder(d->characters)) {
        hub_say(&d->hub, "There is no folder for characters.", false);
        return;
    }
    SDL_snprintf(text, sizeof text, "%s", d->characters);
    if (SDL_asprintf(&url, "file://%s%s", *d->characters == '/' ? "" : "/", d->characters) >= 0) {
        for (char *c = url; *c; ++c)
            if (*c == '\\') *c = '/';
        if (!SDL_OpenURL(url)) SDL_Log("Characters: %s", SDL_GetError());
    }
    SDL_free(url);
    hub_say(&d->hub, text, true);
}

static void add_example(Desk *d)
{
    char error[SOUL_REASON] = "There is no folder for characters.";
    const bool good = d->characters && starter_write(d->characters, "example", "Example", error);
    look(d);
    hub_seek(&d->hub, "example");
    hub_say(&d->hub, good ? "Example is ready." : error, good);
}

/* ---- ---------------------------------------------------------------------- */

void desk_open(Desk *d, const char *folder)
{
    *d = (Desk){0};
    if (folder) {
        d->home = SDL_strdup(folder);
        SDL_asprintf(&d->folder, "%srandomizer/", folder);
        SDL_asprintf(&d->characters, "%scharacters", folder);
    }
    hub_open(&d->hub);
    look(d);
    load_extras(d);
    find_saves(d);
    load_tale(d);
}

static void close_engine(Desk *d)
{
    randomizer_close(d->engine);
    d->engine = NULL;
    map_close(&d->map);
}

void desk_close(Desk *d)
{
    close_engine(d);
    SDL_free(d->rom);
    SDL_free(d->home);
    SDL_free(d->folder);
    SDL_free(d->donor);
    SDL_free(d->characters);
    if (d->roster) roster_close(d->roster);
    SDL_free(d->roster);
    *d = (Desk){0};
}

/* Read the folder. True if the one that `c` chose can't be played, with the reason. */
static bool gather(Desk *d, const Choices *c, char *text, size_t size)
{
    look(d);
    /* An image from before there were packages: its fighters are taken once,
     * and again when the chosen one is missing. The others stay as they are. */
    char error[SOUL_REASON] = "";
    RosterImport done;
    if (d->donor && d->characters && (from_donor(d->hub.draft.absent) || from_donor(d->hub.tale.absent) || from_donor(d->hub.parked.absent) ||
                                      !soul_list(d->characters, false, NULL, NULL)) &&
        !import(d, d->donor, true, &done, error))
        SDL_Log("Characters: %s", error);
    return tell_absent(d, c, error, text, size);
}

/* An older version's characters still play. False if there is nothing to say. */
static bool tell_older(const Desk *d, HubScreen door, char *text, size_t size)
{
    const unsigned n = roster_older(d->roster);
    const RosterMember *m = door == HUB_SOUL ? NULL : choices_character(door == HUB_TALE ? &d->hub.tale : &d->hub.draft);
    if (door == HUB_SOUL && n)
        SDL_snprintf(text, size, n == 1 ? "%u character is from an older version. Update characters corrects that." : "%u characters are from an older version. Update characters corrects them.", n);
    else if (m && m->origin.older && !roster_guarded(m)) SDL_snprintf(text, size, "%s is from an older version. The main menu has an update: Extras, S.O.U.L.", m->file.name);
    else return false;
    return true;
}

void desk_enter(Desk *d, HubScreen door)
{
    Hub *h = &d->hub;
    d->waiting = HUB_NOTHING;
    char text[sizeof h->notice];
    const bool good = load_run(d) || door != HUB_HOME;
    find_saves(d);
    const bool lost = gather(d, door == HUB_TALE ? &h->tale : &h->draft, text, sizeof text) ||
                      (door == HUB_SOUL && tell_absent(d, &h->tale, "", text, sizeof text));
    hub_say(h, !good ? "The run's file is damaged and was left as it is. A new run keeps a copy of it." : lost ? text : NULL, false);
    if (good && !lost && tell_older(d, door, text, sizeof text)) hub_say(h, text, true);
    hub_enter(h, door);
}

static bool load_rom(Desk *d, const char *path)
{
    if (d->rom) return true;
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    d->rom = io ? SDL_malloc(ROM_SIZE) : NULL;
    const bool ok = d->rom && SDL_ReadIO(io, d->rom, ROM_SIZE) == ROM_SIZE && cartridge_authentic(d->rom, ROM_SIZE);
    if (io) SDL_CloseIO(io);
    if (ok) return true;
    SDL_free(d->rom);
    d->rom = NULL;
    return SDL_SetError("The game's image can't be read");
}

/* ---- A game --------------------------------------------------------------- */

static Stage *open_stage(void *context, CampaignSave *save)
{
    Desk *d = context;
    if (!d->story) return randomizer_play(d->engine, &d->hub.run, d->entered);
    return randomizer_tell(d->engine, (unsigned)d->hub.tale.value[CHOICE_DIFFICULTY], save, d->hub.resume);
}

static bool after_step(void *context, const Stage *stage)
{
    Desk *d = context;
    const int now = stage_state(stage)->stage;
    if (world_stage(now) && d->map.stage != now) {
        map_close(&d->map);
        if (!map_open(&d->map, d->rom, now)) SDL_Log("Randomizer: no map of stage %d", now);
    }
    if (d->story) return true;
    const Progress *run = &run_state(stage)->run;
    d->hub.run = *run;
    const bool found = memcmp(run->collected, d->written.collected, sizeof run->collected) || run->cleared != d->written.cleared ||
                       run->over != d->written.over || run->won != d->written.won || run->lives != d->written.lives;
    /* A full disk shows once per ten seconds in the log and doesn't stop the
     * game; the map tells about it afterwards. */
    if (found || run->steps - d->kept >= KEEP_STEPS) {
        if (!save_run(d, &d->hub.rules, run)) {
            d->written = *run;
            d->kept = run->steps;
        }
    }
    /* A cleared stage leads back to the map, or on as in the game. */
    return now == d->entered || now < 0 || run->won || !world_stage(now) || d->hub.draft.value[CHOICE_AFTER];
}

static const RunPicture *take_picture(void *context, const Stage *stage, bool blend)
{
    Desk *d = context;
    (void)blend;
    hud_take(&d->picture, stage, d->story ? NULL : randomizer_plan(d->engine), d->rom, &d->map, d->story ? &d->hub.tale : &d->hub.draft);
    return &d->picture;
}

/* A stage of the run, or the story with its save in `folder`. */
static Play *start(Desk *d, const char *rom, bool muted, bool story, const char *folder)
{
    char error[160], reason[SOUL_REASON];
    Hub *h = &d->hub;
    RunOptions o;
    Extras x;
    Choices own = story ? h->tale : h->draft;
    /* What the seed picks belongs to the run. The story goes by the last one. */
    memcpy(own.seed, story ? h->draft.seed : h->rules.seed, sizeof own.seed);
    /* Never somebody else in his place without a word. */
    if (tell_absent(d, &own, "", error, sizeof error)) {
        SDL_SetError("%s", error);
        return NULL;
    }
    if (!load_rom(d, rom)) return NULL;
    close_engine(d);
    choices_run(&h->rules, &o);
    o.story = h->draft.value[CHOICE_STORY] != 0;
    choices_extras(&own, &x);
    d->story = story;
    d->entered = story ? -1 : world_stages[h->stage].number;
    d->map.stage = -1;
    /* Toasty and the voices are left out without their image. */
    const char *problem = "none";
    uint8_t *donor = d->donor && (x.toasty || x.voice >= 0) ? load_donor(d->donor, &problem) : NULL;
    if (d->donor && !donor) SDL_Log("Trilogy image: %s", problem);
    x.donor = donor;
    const RosterMember *member = choices_character(&own);
    Character *character = member ? character_open(member->file.path, reason) : NULL;
    if (member && !character) {
        SDL_free(donor);
        SDL_SetError("%s can't be loaded. %s", member->file.name, reason);
        return NULL;
    }
    x.character = character;
    /* The one in Scorpion's place is no reason to refuse a stage. */
    const RosterMember *other = choices_rival(&own);
    Character *rival = other ? character_open(other->file.path, reason) : NULL;
    if (other && !rival) SDL_Log("%s can't be loaded: %s", other->file.name, reason);
    x.rival = rival;
    d->engine = randomizer_open(d->rom, story ? NULL : &o, &x, error, sizeof error);
    character_close(character);
    character_close(rival);
    SDL_free(donor);
    if (!d->engine) {
        SDL_SetError("%s", error);
        return NULL;
    }
    if (!story) {
        d->written = h->run;
        d->kept = h->run.steps;
        d->cleared = h->run.cleared >> h->stage & 1;
    }
    size_t size;
    const uint8_t *image = randomizer_image(d->engine, &size);
    const PlaySource source = {d, open_stage, after_step, take_picture, image, size};
    return play_from(rom, folder, &source, muted);
}

Play *desk_tell(Desk *d, const char *rom, bool muted)
{
    const Hub *h = &d->hub;
    const char *folder = h->slot ? d->folder : d->home;
    if (folder) SDL_CreateDirectory(folder);
    if (choices_original(&h->tale))
        return campaign_open(rom, folder, false, muted, 0, 0, (unsigned)h->tale.value[CHOICE_DIFFICULTY], h->resume);
    return start(d, rom, muted, true, folder);
}

/* The hub's run changes only once both files are written. */
static bool begin_run(Desk *d)
{
    Hub *h = &d->hub;
    RunOptions o;
    Plan plan;
    Progress run;
    choices_run(&h->draft, &o);
    if (!plan_make(&o.plan, &plan)) return SDL_SetError("no plan for this seed");
    run_new(&o, &run);
    if (!keep_run(d) || !save_run(d, &h->draft, &run)) return false;
    h->rules = h->draft;
    h->plan = plan;
    h->run = run;
    h->have_run = true;
    h->stage = 0;
    return true;
}

static void write_list(Desk *d)
{
    static char text[16384];
    RunOptions o;
    char notice[192];
    choices_run(&d->hub.rules, &o);
    const unsigned n = plan_describe(&o.plan, &d->hub.plan, text, sizeof text);
    const bool ok = n < sizeof text && save_text(d, file_list, text, n);
    SDL_snprintf(notice, sizeof notice, ok ? "Written to %s%s" : "The list can't be written.", d->folder ? d->folder : "", file_list);
    hub_say(&d->hub, notice, ok);
}

bool desk_serve(Desk *d, HubRequest request, const char *rom, bool muted, Play **game)
{
    Hub *h = &d->hub;
    switch (request) {
    case HUB_SEED: {
        Uint64 n = (Uint64)SDL_rand_bits() << 32 | SDL_rand_bits();
        SDL_snprintf(h->draft.seed, sizeof h->draft.seed, "%016" SDL_PRIX64, n);
        return false;
    }
    case HUB_BEGIN:
        if (!begin_run(d)) {
            SDL_Log("Randomizer: %s", SDL_GetError());
            hub_say(h, h->have_run ? "The new run can't be saved, so the last one stays. Check free space and permissions."
                                   : "The run can't be saved. Check free space and permissions.", false);
            return false;
        }
        hub_say(h, "Pick a stage. All of them are open, and keys can be anywhere.", true);
        save_extras(d);
        hub_enter(h, HUB_MAP);
        return false;
    case HUB_SAVE:
        if (h->story) save_tale(d);
        else save_extras(d);
        return false;
    case HUB_LIST: write_list(d); return false;
    case HUB_LOOK: look(d); return false;
    case HUB_EXAMPLE: add_example(d); return false;
    case HUB_DELETE: delete_character(d); return false;
    case HUB_AGAIN:
    case HUB_UPDATE: import_again(d, request); return false;
    case HUB_FOLDER: open_characters(d); return false;
    case HUB_ENTER:
        hub_say(h, NULL, false);
        *game = start(d, rom, muted, false, NULL);
        if (!*game) {
            SDL_Log("Randomizer: %s", SDL_GetError());
            /* The reason helps whoever changes a character. */
            hub_say(h, choices_character(&h->draft) || *h->draft.absent ? SDL_GetError() : "The stage can't be opened.", false);
        }
        return true;
    default: return false;
    }
}

void desk_return(Desk *d, const char *problem)
{
    Hub *h = &d->hub;
    /* The game was on its way to the next stage. */
    if (!h->draft.value[CHOICE_AFTER]) h->run.stage = (int8_t)d->entered;
    if (memcmp(&h->run, &d->written, sizeof h->run) && !save_run(d, &h->rules, &h->run) && !problem) problem = "The run can't be saved. Check free space and permissions.";
    hub_enter(h, HUB_MAP);
    if (problem) hub_say(h, problem, false);
    else if (h->run.won || h->run.over) hub_say(h, NULL, true); /* the map tells */
    else if (h->run.cleared >> h->stage & 1 && !d->cleared) {
        const int place = clear_place(d->entered);
        char text[160], reward[80] = "";
        if (place >= 0 && (unsigned)place < h->plan.count) reward_text(&h->plan, (Reward)h->plan.at[place], (unsigned)h->run.powers, reward, sizeof reward);
        SDL_snprintf(text, sizeof text, "%s cleared%s%s", world_stages[h->stage].name, *reward ? ":  " : ".", reward);
        hub_say(h, text, true);
    } else hub_say(h, "Your run is saved.", true);
}
