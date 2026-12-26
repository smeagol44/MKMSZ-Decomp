#include "clip.h"
#include "voice.h"
#include <byward/files.h>
#include <byward/sha256.h>
#include <SDL3/SDL.h>
#include <inttypes.h>
#include <string.h>

/* Format and simulation compatibility evolve separately. Bump the latter
 * when a change invalidates old starts, event order or state checks. */
enum {
    FORMAT = 1, ORIGINAL = 1, EXPANDED_POOLS = 2, FIGHTERS = TRAINING_V3, HEADER = 256, HASH = 32,
    MAX_TICKS = 24 * 3600 * 30, MAX_EVENTS = 65536, MAX_FILE = 10 << 20
};
/* Wire sizes are independent of the process memory model. This is the
 * persistent cartridge save protocol already used by campaign.sav. */
_Static_assert(SAVE_SIZE == 2048 && SOUL_ID == 40, "add a wire adapter before changing storage");
_Static_assert(sizeof(double) == 8, "Replay hues use binary64");

bool clip_actor(ClipActor *actor, const SoulEntry *entry)
{
    if (!entry) return true;
    SoulPackage p;
    char reason[SOUL_REASON];
    if (!soul_open(&p, entry->path, reason)) return false;
    SDL_strlcpy(actor->id, p.id, sizeof actor->id);
    SDL_strlcpy(actor->name, p.name, sizeof actor->name);
    actor->digest = soul_digest(&p, NULL);
    soul_close(&p);
    return actor->digest != 0;
}

bool clip_same_actor(const ClipActor *recorded, const ClipActor *installed)
{
    if (!recorded->digest || !installed->digest || strcmp(recorded->id, installed->id)) return false;
    if (recorded->digest == installed->digest) return true;

    /* Sentinel II shipped two byte representations of each stock SOUL V
     * import. Only template line endings and their import records differed.
     * Match these exact pairs in either direction. Never trust a package's
     * self-reported digest or normalize files from a player's installation. */
    static const struct { const char *id; uint64_t lf, crlf; } pairs[] = {
#include "clip_imports.inc"
    };
    for (unsigned i = 0; i < SDL_arraysize(pairs); ++i) {
        if (strcmp(pairs[i].id, recorded->id)) continue;
        return (recorded->digest == pairs[i].lf && installed->digest == pairs[i].crlf) ||
               (recorded->digest == pairs[i].crlf && installed->digest == pairs[i].lf);
    }
    return false;
}

Clip *clip_begin(PlayStart start, const ClipRules *rules, const CampaignSave *save)
{
    Clip *c = SDL_calloc(1, sizeof *c);
    if (!c) return NULL;
    c->info.start = start;
    if (start.mode == PLAY_TRAINING) {
        c->info.first_kind = SUB_ZERO;
        c->info.second_kind = MONK;
    }
    c->info.simulation = start.mode == PLAY_TRAINING ? TRAINING_NOW : (rules && rules->extras.independent && *rules->rival.id)
                       ? FIGHTERS : rules && *rules->hero.id && !rules->extras.original_pools ? EXPANDED_POOLS : ORIGINAL;
    const char *build = SDL_GetAppMetadataProperty(SDL_PROP_APP_METADATA_VERSION_STRING);
    SDL_strlcpy(c->info.version, build && *build ? build : CLIP_RELEASE, sizeof c->info.version);
    if (rules) {
        c->rules = *rules;
        c->rules.extras.donor = NULL;
        c->rules.extras.character = c->rules.extras.rival = NULL;
        c->info.hero = rules->hero;
        c->info.rival = rules->rival;
    }
    if (save && (start.mode == PLAY_STOCK || start.mode == PLAY_STORY)) {
        c->save.present = save->present;
        c->save.blocked = save->blocked;
        if (save->present) memcpy(c->save.bytes, save->bytes, SAVE_SIZE);
    }
    return c;
}

void clip_free(Clip *c)
{
    if (!c) return;
    SDL_free(c->pad);
    SDL_free(c->events);
    SDL_free(c);
}

unsigned clip_first(const Clip *c)
{
    return c->info.ticks > CLIP_WINDOW ? c->info.ticks - CLIP_WINDOW : 0;
}

void clip_event(void *context, InKind kind, uint32_t value, int place, const uint8_t *checks)
{
    Clip *c = context;
    if (!c || c->failed) return;
    if (c->count == c->space) {
        unsigned space = c->space ? 2 * c->space : 32;
        ClipEvent *events = space > MAX_EVENTS ? NULL : SDL_realloc(c->events, space * sizeof *events);
        if (!events) {
            c->failed = true;
            return;
        }
        c->events = events;
        c->space = space;
    }
    ClipEvent *e = &c->events[c->count++];
    *e = (ClipEvent){.tick = c->info.ticks, .kind = kind, .value = value, .place = place};
    if (checks) memcpy(e->checks, checks, sizeof e->checks);
}

void clip_training(Clip *c, const TrainingEdit *edit)
{
    if (!c || c->info.start.mode != PLAY_TRAINING) return;
    if (c->info.simulation >= TRAINING_V5) {
        c->info.local = edit->lesson.behavior == PLAYER_TWO;
        c->info.first_kind = edit->lesson.hero;
        c->info.second_kind = edit->lesson.enemy;
        c->info.hero = edit->hero;
        c->info.rival = edit->rival;
    }
    clip_event(c, IN_ITEM, 0, 0, NULL);
    if (!c->failed) c->events[c->count - 1].edit = *edit;
}

void clip_tick(Clip *c, uint32_t buttons, unsigned stage, uint32_t check)
{
    if (!c || c->failed) return;
    if (c->info.ticks == c->capacity) {
        unsigned capacity = c->capacity ? SDL_min(2 * c->capacity, MAX_TICKS) : 4096;
        uint32_t *pad = capacity == c->capacity ? NULL : SDL_realloc(c->pad, capacity * sizeof *pad);
        if (!pad) {
            c->failed = true;
            return;
        }
        c->pad = pad;
        c->capacity = capacity;
    }
    /* A transition can briefly have no active stage. Keep the most
     * recent label. The state check still observes the exact value. */
    if (stage <= ENDING) c->info.stage = stage;
    c->pad[c->info.ticks] = buttons;
    c->check[c->info.ticks++ % CLIP_WINDOW] = check;
}

/* One bounded, symmetric codec. Every scalar has a wire width and domain.
 * No struct images, native pointers, filenames or variable-size strings. */
typedef struct {
    uint8_t *data;
    size_t pos, length;
    bool read, bad;
} Wire;

static void bytes(Wire *w, void *p, size_t n)
{
    if (w->bad || n > w->length - w->pos) {
        w->bad = true;
        return;
    }
    if (w->read) memcpy(p, w->data + w->pos, n);
    else memcpy(w->data + w->pos, p, n);
    w->pos += n;
}

static uint64_t number(Wire *w, uint64_t v, unsigned width, uint64_t high)
{
    uint8_t b[8] = {0};
    if (!w->read) for (unsigned i = 0; i < width; ++i) b[i] = (uint8_t)(v >> (8 * i));
    bytes(w, b, width);
    if (w->read) {
        v = 0;
        for (unsigned i = 0; i < width; ++i) v |= (uint64_t)b[i] << (8 * i);
    }
    if (v > high) w->bad = true;
    return v;
}

#define BYTE(v, high) ((v) = (uint8_t)number(w, (uint64_t)(v), 1, high))
#define FLAG(v) BYTE(v, 1)
#define WORD(v, high) ((v) = (uint32_t)number(w, (uint64_t)(v), 4, high))
#define ARRAY(a) bytes(w, (a), sizeof(a))

static void label(Wire *w, char *s, unsigned size)
{
    bytes(w, s, size);
    if (s[size - 1]) { w->bad = true; return; }
    const char *p = s;
    while (*p) if (SDL_StepUTF8(&p, NULL) == SDL_INVALID_UNICODE_CODEPOINT) w->bad = true;
    for (unsigned i = 0; i < size; ++i) {
        if (s[i] && ((uint8_t)s[i] < 32 || (i && !s[i - 1]))) w->bad = true;
    }
}

static void actor(Wire *w, ClipActor *a)
{
    label(w, a->id, sizeof a->id);
    label(w, a->name, sizeof a->name);
    a->digest = number(w, a->digest, 8, UINT64_MAX);
    if (SDL_strpbrk(a->id, "/\\:")) w->bad = true;
    if (!!a->id[0] != !!a->name[0] || !!a->digest != !!a->id[0]) w->bad = true;
}

static bool header(Wire *w, ClipInfo *i)
{
    uint8_t magic[] = {'A', 'Z', 'R', FORMAT};
    ARRAY(magic);
    if (memcmp(magic, "AZR", 3)) return SDL_SetError("This is not an Absolute Zero replay");
    WORD(i->simulation, UINT32_MAX);
    if (magic[3] != FORMAT || (i->simulation != ORIGINAL && i->simulation != EXPANDED_POOLS && i->simulation != FIGHTERS &&
                               i->simulation != TRAINING_V4 && i->simulation != TRAINING_V5 && i->simulation != TRAINING_NOW && i->simulation != VERSUS_REVISION))
        return SDL_SetError("Incompatible replay version");
    label(w, i->version, sizeof i->version);
    i->when = (int64_t)number(w, (uint64_t)i->when, 8, INT64_MAX);
    WORD(i->ticks, MAX_TICKS);
    BYTE(i->stage, ENDING);
    BYTE(i->start.mode, PLAY_TRAINING);
    BYTE(i->start.stage, ENDING);
    BYTE(i->start.retry, 255);
    BYTE(i->start.difficulty, 4);
    FLAG(i->start.resume);
    actor(w, &i->hero);
    actor(w, &i->rival);
    if (i->simulation >= TRAINING_V5) {
        if (i->simulation == VERSUS_REVISION) BYTE(i->arena, VS_ARENAS - 1);
        BYTE(i->local, 1);
        BYTE(i->first_kind, NATIVE_KINDS - 1);
        BYTE(i->second_kind, NATIVE_KINDS - 1);
        if (!native_fighter(i->first_kind) || !native_fighter(i->second_kind)) w->bad = true;
    }
    if (i->start.mode == PLAY_TRAINING) {
        if ((i->simulation != FIGHTERS && i->simulation != TRAINING_V4 && i->simulation != TRAINING_V5 && i->simulation != TRAINING_NOW && i->simulation != VERSUS_REVISION) ||
            (i->simulation < TRAINING_V5 && (*i->hero.id || *i->rival.id)) || i->start.resume || i->start.stage ||
            i->stage || i->start.retry || i->start.difficulty != 2) w->bad = true;
    } else if (i->simulation >= TRAINING_V4) w->bad = true;
    else if (i->simulation == FIGHTERS &&
               (!*i->rival.id || i->start.mode == PLAY_STOCK || i->start.mode == PLAY_PRACTICE)) w->bad = true;
    if (i->simulation == EXPANDED_POOLS && !*i->hero.id) w->bad = true;
    if (w->bad || w->pos > HEADER || w->length < HEADER || !i->ticks || !i->when)
        return SDL_SetError("Invalid replay header");
    w->pos = HEADER;
    return true;
}

static void options(Wire *w, RunOptions *o, bool network)
{
    PlanOptions *p = &o->plan;
    ARRAY(p->seed);
    if (p->seed[SEED_LENGTH] || strspn(p->seed, "0123456789ABCDEF") != SEED_LENGTH) w->bad = true;
    FLAG(p->powers);
    FLAG(p->clears);
    FLAG(p->beatable);
    p->required = (int)number(w, (unsigned)(p->required + 1), 1, REQUIRED_BY_SEED + 1) - 1;
    FLAG(p->shuffle_powers);
    FLAG(p->enemies);
    p->network = network;
    if (network) {
        FLAG(p->single);
        ARRAY(p->at);
        ARRAY(p->order);
        /* plan_make checks all placements and the power permutation. */
    }
    BYTE(o->difficulty, 4);
    BYTE(o->lives, 10);
    if (!o->lives) w->bad = true;
    BYTE(o->continues, 5);
    FLAG(o->keep_health);
    FLAG(o->story);
    FLAG(o->all_keys);
    FLAG(o->all_powers);
}

static void progress(Wire *w, Progress *p, bool network)
{
    ARRAY(p->collected);
    BYTE(p->cleared, 255);
    BYTE(p->powers, POWERS);
    BYTE(p->sparks, SPARKS);
    ARRAY(p->box);
    for (int i = 0; i < BOXES; ++i) for (int j = 0; j < SLOTS; ++j) {
        int item = p->box[i][j];
        if (item != NO_ITEM && (item < 0 || reward_of_item(item) >= FIRST_KEY)) w->bad = true;
    }
    BYTE(p->page, BOXES);
    BYTE(p->owed_count, PLACES_WITH_CLEARS);
    ARRAY(p->owed);
    bool owed[PLACES_WITH_CLEARS] = {false};
    for (unsigned i = 0; i < p->owed_count && !w->bad; ++i) {
        unsigned place = p->owed[i];
        if (network || place >= PLACES_WITH_CLEARS || owed[place] || !run_has(p, place)) w->bad = true;
        else owed[place] = true;
    }
    p->stage = (int8_t)((int)number(w, (unsigned)(p->stage + 1), 1, 10) - 1);
    p->xp = (int32_t)number(w, (unsigned)p->xp, 4, 99999);
    p->lives = (int16_t)number(w, (unsigned)p->lives, 2, 999);
    p->continues = (int16_t)number(w, (unsigned)p->continues, 2, 99);
    p->health = (int16_t)number(w, (unsigned)p->health, 2, 999);
    FLAG(p->over);
    FLAG(p->won);
    WORD(p->steps, INT32_MAX);
    WORD(p->falls, INT32_MAX);
    if (!network) return;
    Share *s = &p->share;
    WORD(s->keys, ALL_KEYS);
    WORD(s->received, INT32_MAX);
    BYTE(s->stages, 255);
    s->have = (uint16_t)number(w, s->have, 2, (1 << POWERS) - 1);
    ARRAY(s->order);
    unsigned seen = 0;
    for (unsigned i = 0; i < POWERS; ++i) {
        if (s->order[i] >= POWERS || (seen >> s->order[i] & 1)) w->bad = true;
        else seen |= 1u << s->order[i];
    }
    ARRAY(s->given);
    for (unsigned i = 0; i < FIRST_KEY; ++i) s->owed[i] = (uint16_t)number(w, s->owed[i], 2, 999);
    ARRAY(s->traps);
    for (unsigned i = 0; i < TRAPS; ++i) if (s->traps[i] > 99) w->bad = true;
    FLAG(s->doomed);
    WORD(s->mourned, INT32_MAX);
    FLAG(s->won);
}

/* Progressive and individual grants have different ledgers. Reject a
 * mixed pool before any grant can reach the live run implementation. */
static bool permitted(const PlanOptions *plan, unsigned code)
{
    if (!reward_known((int)code)) return false;
    if (code == POWER) return plan->powers && !plan->single;
    if (code >= POWER_ITEM && code < POWER_ITEM + POWERS) return plan->single;
    return true;
}

static bool seat_valid(const ClipRules *r)
{
    const PlanOptions *plan = &r->options.plan;
    const Progress *p = &r->progress;
    if (p->powers > POWERS || (plan->single && !plan->powers)) return false;
    unsigned owned = 0;
    if (plan->single) for (unsigned i = 0; i < p->powers; ++i) {
        if (p->share.order[i] >= POWERS) return false;
        owned |= 1u << p->share.order[i];
    }
    if (owned != p->share.have) return false;
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i)
        if (!permitted(plan, plan->at[i])) return false;
    return true;
}

static void rules(Wire *w, Clip *c)
{
    ClipRules *r = &c->rules;
    const int mode = c->info.start.mode;
    if (mode == PLAY_STOCK || mode == PLAY_STORY) {
        FLAG(c->save.present);
        FLAG(c->save.blocked);
        if (c->save.present) ARRAY(c->save.bytes);
    }
    if (mode == PLAY_STOCK || mode == PLAY_PRACTICE) return;
    r->extras.independent = c->info.simulation == FIGHTERS;
    if (mode == PLAY_TRAINING) {
        if (c->info.simulation == VERSUS_REVISION) {
            ARRAY(r->versus.value);
            if (!rule_valid(&r->versus) || r->versus.value[V_ARENA] != c->info.arena || !c->info.local)
                w->bad = true;
        }
        r->extras.training = (uint8_t)c->info.simulation;
        r->extras.independent = true;
        r->extras.lesson = lesson_start(c->info.simulation);
        r->extras.voice = -1;
        return;
    }
    if (mode != PLAY_STORY) {
        options(w, &r->options, mode == PLAY_NETWORK);
        progress(w, &r->progress, mode == PLAY_NETWORK);
        if (!world_stage((int)c->info.start.stage) || (mode == PLAY_NETWORK && !seat_valid(r))) w->bad = true;
        if (!r->options.plan.clears && !w->bad)
            for (unsigned i = 0; i < r->progress.owed_count; ++i)
                if (r->progress.owed[i] >= PLACES) w->bad = true;
    }
    r->extras.original_pools = c->info.simulation == ORIGINAL;
    r->hero = c->info.hero;
    r->rival = c->info.rival;
    Extras *x = &r->extras;
    FLAG(x->moves.turn);
    FLAG(x->moves.attack);
    FLAG(x->moves.specials);
    FLAG(x->moves.jump);
    FLAG(x->moves.run);
    FLAG(x->toasty);
    FLAG(x->everywhere);
    if (x->independent && x->everywhere) w->bad = true;
    FLAG(r->donor);
    FLAG(r->map);
    FLAG(r->news);
    x->voice = (int)number(w, (unsigned)(x->voice + 1), 1, VOICES) - 1;
    BYTE(x->outfit.mode, OUTFIT_HUE);
    uint64_t hue;
    memcpy(&hue, &x->outfit.hue, 8);
    hue = number(w, hue, 8, UINT64_MAX);
    memcpy(&x->outfit.hue, &hue, 8);
    if (!(x->outfit.hue >= 0 && x->outfit.hue <= 360)) w->bad = true;
}

static void training_edit(Wire *w, TrainingEdit *edit, bool pair)
{
    Lesson *t = &edit->lesson;
    BYTE(t->hero, NATIVE_KINDS - 1);
    BYTE(t->enemy, NATIVE_KINDS - 1);
    BYTE(t->behavior, pair ? PLAYER_TWO : ATTACKING);
    BYTE(t->enemy_health, METERS - 1);
    BYTE(t->player_health, METERS - 1);
    BYTE(t->energy, METERS - 1);
    BYTE(t->speed, RATES - 1);
    if (pair) BYTE(t->second_energy, METERS - 1);
    actor(w, &edit->hero);
    actor(w, &edit->rival);
    FLAG(edit->reset);
    BYTE(edit->drop, REWARDS);
    const NativeFighter *hero = native_fighter(t->hero);
    if (!hero || !hero->human || !native_fighter(t->enemy) ||
        (t->behavior == PLAYER_TWO && !native_fighter(t->enemy)->human) || (edit->hero.id[0] && t->hero != SUB_ZERO) ||
        (edit->rival.id[0] && t->enemy != SCORPION) || edit->drop == POWER + 1) w->bad = true;
}

static void records(Wire *w, Clip *c)
{
    rules(w, c);
    const unsigned ticks = c->info.ticks;
    const bool training = c->info.start.mode == PLAY_TRAINING;
    WORD(c->count, training || c->info.start.mode == PLAY_NETWORK ? MAX_EVENTS : 0);
    const bool pair = c->info.simulation >= TRAINING_V5;
    if (c->info.simulation == VERSUS_REVISION && c->count != 1) w->bad = true;
    if (w->bad || (pair ? 4 : 2) * ticks + 4 * (ticks - clip_first(c)) + 5 * c->count > w->length - w->pos) {
        w->bad = true;
        return;
    }
    if (w->read) {
        c->pad = SDL_calloc(ticks, sizeof *c->pad);
        if (c->count) c->events = SDL_calloc(c->count, sizeof *c->events);
        if (!c->pad || (c->count && !c->events)) w->bad = true;
    }
    for (unsigned i = 0; i < c->count && !w->bad; ++i) {
        ClipEvent *e = &c->events[i];
        WORD(e->tick, ticks - 1);
        if (i && e->tick < c->events[i - 1].tick) w->bad = true;
        if (training) {
            if (i && e->tick == c->events[i - 1].tick) w->bad = true;
            training_edit(w, &e->edit, pair);
            if (c->info.simulation > TRAINING_V5 && e->edit.lesson.behavior == PLAYER_TWO &&
                e->edit.drop > VS_PICKUPS) w->bad = true;
            if (c->info.simulation == VERSUS_REVISION) {
                const Lesson *t = &e->edit.lesson;
                if (e->tick || !e->edit.reset || e->edit.drop || t->behavior != PLAYER_TWO ||
                    t->energy != c->rules.versus.value[V_ENERGY] || t->second_energy != t->energy ||
                    t->speed != c->rules.versus.value[V_RATE] || t->hero != c->info.first_kind ||
                    t->enemy != c->info.second_kind || t->player_health != ORDINARY || t->enemy_health != ORDINARY ||
                    e->edit.hero.digest != c->info.hero.digest || e->edit.rival.digest != c->info.rival.digest)
                    w->bad = true;
            }
            continue;
        }
        BYTE(e->kind, IN_DEATH);
        switch (e->kind) {
        case IN_ITEM:
            BYTE(e->value, FOREIGN_KEY);
            if (!permitted(&c->rules.options.plan, e->value) || e->value >= FOREIGN) w->bad = true;
            e->place = (int)number(w, (unsigned)(e->place + 1), 1, PLACES_WITH_CLEARS) - 1;
            break;
        case IN_COUNT: WORD(e->value, INT32_MAX); break;
        case IN_CHECKS: ARRAY(e->checks); break;
        case IN_CLEARS: BYTE(e->value, 255); break;
        case IN_DEATH: break;
        }
    }
    for (unsigned i = 0; i < ticks && !w->bad; ++i) {
        c->pad[i] = (uint32_t)number(w, c->pad[i], pair ? 4 : 2, pair ? UINT32_MAX : UINT16_MAX);
        if (c->pad[i] & ~0xf1fff1ffu) w->bad = true;
    }
    for (unsigned i = clip_first(c); i < ticks && !w->bad; ++i) WORD(c->check[i % CLIP_WINDOW], UINT32_MAX);
}

static void checksum(uint8_t *data, size_t n, uint8_t out[HASH])
{
    Sha s;
    sha_init(&s);
    sha_add(&s, data, (uint32_t)n);
    sha_end(&s, out);
}

bool clip_info(const char *path, ClipInfo *info)
{
    SDL_IOStream *f = SDL_IOFromFile(path, "rb");
    if (!f) return false;
    uint8_t buf[HEADER];
    size_t n = SDL_ReadIO(f, buf, sizeof buf);
    SDL_CloseIO(f);
    *info = (ClipInfo){0};
    Wire w = {buf, 0, n, true, false};
    return n == HEADER && header(&w, info);
}

Clip *clip_load(const char *path)
{
    SDL_IOStream *f = SDL_IOFromFile(path, "rb");
    if (!f) {
        SDL_SetError("Replay file unavailable");
        return NULL;
    }
    Sint64 length = SDL_GetIOSize(f);
    size_t n = length > HEADER + HASH && length <= MAX_FILE ? (size_t)length : 0;
    uint8_t *data = n ? SDL_malloc(n) : NULL;
    bool ok = data && SDL_ReadIO(f, data, n) == n;
    SDL_CloseIO(f);
    uint8_t hash[HASH];
    if (ok) {
        checksum(data, n - HASH, hash);
        ok = !memcmp(hash, data + n - HASH, HASH);
    }
    Clip *c = NULL;
    if (!ok) SDL_SetError("Replay damaged or incomplete");
    else if ((c = SDL_calloc(1, sizeof *c))) {
        Wire w = {data, 0, n - HASH, true, false};
        ok = header(&w, &c->info);
        if (ok) {
            records(&w, c);
            if (w.bad || w.pos != w.length) ok = SDL_SetError("Invalid replay data");
        }
        if (!ok) {
            clip_free(c);
            c = NULL;
        }
    }
    SDL_free(data);
    return c;
}

bool clip_store(const Clip *clip, const char *path)
{
    if (!clip || clip->failed || !clip->info.ticks) return SDL_SetError("No gameplay to save");
    Clip copy = *clip;
    if (!copy.info.when) SDL_GetCurrentTime(&copy.info.when);
    /* A multiworld update waiting for its next tick isn't visible yet. */
    while (copy.count && copy.events[copy.count - 1].tick >= copy.info.ticks) --copy.count;
    size_t cap = HEADER + 8192 + 4 * copy.info.ticks + copy.count * sizeof(ClipEvent);
    if (cap > MAX_FILE) cap = MAX_FILE;
    uint8_t *data = SDL_calloc(1, cap);
    if (!data) return false;
    Wire w = {data, 0, cap - HASH, false, false};
    bool ok = header(&w, &copy.info);
    if (ok) records(&w, &copy);
    if (w.bad) ok = SDL_SetError("Can't encode this replay");
    if (ok) {
        checksum(data, w.pos, data + w.pos);
        ok = replace_file(path, data, w.pos + HASH);
    }
    SDL_free(data);
    return ok;
}

struct ClipWriter {
    Clip snapshot;
    Still *still;
    char *path;
    SDL_Thread *thread;
};

static int SDLCALL write_clip(void *context)
{
    ClipWriter *writer = context;
    if (!clip_store(&writer->snapshot, writer->path)) return 1;
    preview_save(writer->path, writer->still);
    return 0;
}

bool clip_finished(ClipWriter *writer, bool wait, bool *ok)
{
    if (!writer || (!wait && SDL_GetThreadState(writer->thread) != SDL_THREAD_COMPLETE)) return false;
    int status = 1;
    if (writer->thread) SDL_WaitThread(writer->thread, &status);
    *ok = status == 0;
    SDL_free(writer->still);
    SDL_free(writer->snapshot.events);
    SDL_free(writer->snapshot.pad);
    SDL_free(writer->path);
    SDL_free(writer);
    return true;
}

ClipWriter *clip_write(const Clip *c, const char *directory, const QueueView *view)
{
    if (!c || !c->info.ticks || c->failed || !directory || !SDL_CreateDirectory(directory)) return NULL;
    ClipWriter *writer = SDL_calloc(1, sizeof *writer);
    if (!writer) return NULL;
    static unsigned serial;
    SDL_Time now;
    SDL_GetCurrentTime(&now);
    char name[96];
    SDL_PathInfo info;
    do {
        SDL_snprintf(name, sizeof name, "AZ-%" PRId64 "-%08x" CLIP_SUFFIX, (int64_t)now, ++serial);
        SDL_free(writer->path);
        writer->path = join_path(directory, name);
    } while (writer->path && SDL_GetPathInfo(writer->path, &info));
    Clip *s = &writer->snapshot;
    *s = *c;
    s->info.when = now;
    size_t n = c->info.ticks * sizeof *c->pad, m = c->count * sizeof *c->events;
    s->pad = SDL_malloc(n);
    s->events = m ? SDL_malloc(m) : NULL;
    if (s->pad && (!m || s->events) && writer->path) {
        memcpy(s->pad, c->pad, n);
        if (m) memcpy(s->events, c->events, m);
        writer->still = preview_take(view);
        writer->thread = SDL_CreateThread(write_clip, "Save replay", writer);
        if (writer->thread) return writer;
    }
    bool ok;
    clip_finished(writer, true, &ok);
    return NULL;
}
