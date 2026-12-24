#include "desk.h"
#include "cartridge.h"
#include "donor.h"
#include "save_file.h"
#include <SDL3/SDL.h>
#include <byward/files.h>
#include <stdlib.h>
#include <string.h>

enum { KEEP_STEPS = 300 }; /* write the run every ten seconds, and at each find */

static const char file_run[] = "run.txt", file_before[] = "previous-run.txt", file_extras[] = "extras.txt",
                  file_list[] = "spoiler.txt";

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

static const char *donor_problem(const char *path)
{
    const char *problem;
    SDL_free(load_donor(path, &problem));
    return problem;
}

void desk_donor(Desk *d, const char *path)
{
    const char *problem = donor_problem(path);
    if (problem) {
        hub_say(&d->hub, problem, false);
        return;
    }
    SDL_free(d->donor);
    d->donor = SDL_strdup(path);
    d->hub.have_donor = d->donor != NULL;
    hub_say(&d->hub, "The image is ready. Pick a fighter in the row above.", true);
    save_extras(d);
}

/* ---- ---------------------------------------------------------------------- */

void desk_open(Desk *d, const char *folder)
{
    *d = (Desk){0};
    if (folder) SDL_asprintf(&d->folder, "%srandomizer/", folder);
    hub_open(&d->hub);
    char *text = load_text(d, file_extras);
    if (!text) return;
    choices_read(&d->hub.draft, 0, CHOICE_COUNT, text);
    char *seed = line_of(text, "seed"), *donor = line_of(text, "donor");
    if (seed) SDL_strlcpy(d->hub.draft.seed, seed, sizeof d->hub.draft.seed);
    if (donor && *donor) {
        d->donor = donor;
        donor = NULL;
    }
    if (!d->donor) d->hub.draft.value[CHOICE_FIGHTER] = 0;
    SDL_free(seed);
    SDL_free(donor);
    SDL_free(text);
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
    SDL_free(d->folder);
    SDL_free(d->donor);
    *d = (Desk){0};
}

void desk_enter(Desk *d)
{
    const bool good = load_run(d);
    if (d->folder) d->hub.saved = saved_stage(d->folder);
    const char *problem = d->donor ? donor_problem(d->donor) : NULL;
    d->hub.have_donor = d->donor && !problem;
    if (problem) d->hub.draft.value[CHOICE_FIGHTER] = 0;
    hub_say(&d->hub, good ? problem : "The run's file is damaged and was left as it is. A new run keeps a copy of it.", false);
    hub_enter(&d->hub);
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
    return randomizer_tell(d->engine, (unsigned)d->hub.draft.value[CHOICE_DIFFICULTY], save, d->hub.resume);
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
    hud_take(&d->picture, stage, d->story ? NULL : randomizer_plan(d->engine), d->rom, &d->map, &d->hub.draft);
    return &d->picture;
}

static Play *start(Desk *d, const char *rom, bool muted, bool story)
{
    char error[160];
    Hub *h = &d->hub;
    RunOptions o;
    Extras x;
    if (!load_rom(d, rom)) return NULL;
    close_engine(d);
    choices_run(story ? &h->draft : &h->rules, &o);
    o.story = h->draft.value[CHOICE_STORY] != 0;
    Choices own = h->draft;
    if (!story) memcpy(own.seed, h->rules.seed, sizeof own.seed); /* what the seed picks belongs to the run */
    choices_extras(&own, &x);
    d->story = story;
    d->entered = story ? -1 : world_stages[h->stage].number;
    d->map.stage = -1;
    const char *problem = "no image";
    uint8_t *donor = d->donor && (x.fighter || x.toasty || x.voice >= 0) ? load_donor(d->donor, &problem) : NULL;
    if (x.fighter && !donor) {
        d->hub.have_donor = false;
        SDL_SetError("%s", problem);
        return NULL;
    }
    x.donor = donor;
    d->engine = randomizer_open(d->rom, story ? NULL : &o, &x, error, sizeof error);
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
    if (story && d->folder) SDL_CreateDirectory(d->folder);
    return play_from(rom, story ? d->folder : NULL, &source, muted);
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
        hub_enter(h);
        return false;
    case HUB_SAVE: save_extras(d); return false;
    case HUB_LIST: write_list(d); return false;
    case HUB_ENTER:
    case HUB_STORY:
        hub_say(h, NULL, false);
        *game = start(d, rom, muted, request == HUB_STORY);
        if (!*game) {
            SDL_Log("Randomizer: %s", SDL_GetError());
            hub_say(h, h->draft.value[CHOICE_FIGHTER] && !h->have_donor ? "The Mortal Kombat Trilogy image is gone. Choose it again under Fighter and extras."
                                                                       : "The stage can't be opened.", false);
        }
        return true;
    default: return false;
    }
}

void desk_return(Desk *d, const char *problem)
{
    Hub *h = &d->hub;
    if (d->story) {
        if (d->folder) h->saved = saved_stage(d->folder);
        h->screen = HUB_HOME;
        hub_enter(h);
        if (problem) hub_say(h, problem, false);
        return;
    }
    /* The game was on its way to the next stage. */
    if (!h->draft.value[CHOICE_AFTER]) h->run.stage = (int8_t)d->entered;
    if (memcmp(&h->run, &d->written, sizeof h->run) && !save_run(d, &h->rules, &h->run) && !problem) problem = "The run can't be saved. Check free space and permissions.";
    hub_enter(h);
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

const char *desk_leaving(const Desk *d)
{
    return d->story ? "Progress since your last save will be lost." : "Your run is kept. The stage itself starts again.";
}
