#include "play.h"
#include "stage_digest.h"
#include "character.h"
#include "hud.h"
#include <byward/diagnostics.h>
#include "resources.h"
#include "cartridge.h"
#include "controls.h"
#include "save_file.h"
#include "sound.h"
#include <byward/lift.h>
#include <SDL3/SDL.h>
#include <inttypes.h>
#include <stdio.h>

typedef struct {
    const Clip *clip;
    Randomizer *engine;
    unsigned tick, event;
    StageMap map;
    Choices choices;
    RunPicture picture;
} Watch;

struct Play {
    Watch *watch;
    Randomizer *room;
    const Roster *roster;
    TrainingEdit current, pending;
    bool changed, muted, versus;
    MixerLevels levels;
    unsigned audio_time; /* units of one 60 Hz interval */
    uint8_t *rom;
    Stage *stage;
    Visual *visual;
    ArenaArt *art;
    QueueLook look;
    Mixer *mixer;
    CampaignSave save;
    char *save_path;
    PlaySource source;
    History *history;
    Clip *record;
    bool requested;
    ClipRules rules;
    uint32_t check;
    bool replay, campaign, resume, offline, over;
    unsigned number, retry, difficulty, length;
    unsigned exit_step, active_steps;
};

bool play_requested_clip(Play *p)
{
    bool requested = p && p->requested;
    if (p) p->requested = false;
    return requested;
}

const Clip *play_clip(const Play *p)
{
    return p ? p->record : NULL;
}

/* Keep the existing verification and diagnostic digest unchanged. The
 * replay also checks inventory, powers and the presentation queue. */
static uint32_t fingerprint(uint32_t h, const Stage *stage)
{
    const StageState *v = stage_state(stage);
    h = stage_digest(h, v);
    const unsigned values[] = {(unsigned)v->xp, (unsigned)v->tier, (unsigned)v->mana, v->awards, v->overlay,
                               v->inventory, (unsigned)v->item_slot, (unsigned)v->power_index,
                               (unsigned)v->power_page, v->projected, v->entries};
    for (unsigned i = 0; i < SDL_arraysize(values); ++i) h = (h ^ values[i]) * 16777619u;
    for (int i = 0; i < 10; ++i) h = (h ^ (unsigned)v->slots[i]) * 16777619u;
    const RunState *state = run_state(stage);
    if (state) {
        const Progress *r = &state->run;
        const unsigned fields[] = {r->cleared, r->powers, r->sparks, r->page, r->owed_count, r->steps,
                                   r->falls, r->share.keys, r->share.received, r->share.stages, r->share.have,
                                   r->share.doomed, state->reversed};
        for (unsigned i = 0; i < SDL_arraysize(fields); ++i) h = (h ^ fields[i]) * 16777619u;
        for (unsigned i = 0; i < sizeof r->collected; ++i) h = (h ^ r->collected[i]) * 16777619u;
        for (int i = 0; i < BOXES; ++i) for (int j = 0; j < SLOTS; ++j)
            h = (h ^ (uint8_t)r->box[i][j]) * 16777619u;
    }
    const Fighters *p = training_state(stage);
    if (p) {
        const Lesson t = p->lesson;
        if (p->training >= TRAINING_V5 && t.behavior == PLAYER_TWO) {
            h = duel_digest(h, &p->duel);
            const Fighter *other = &p->fighter[1];
            const unsigned extra[] = {other->pad, other->previous, t.second_energy, other->generation, p->second,
                                      other->life, other->energy, p->fighter[0].energy};
            for (unsigned i = 0; i < SDL_arraysize(extra); i++) h = (h ^ extra[i]) * 16777619u;
        }
        const unsigned local[] = {t.hero, t.enemy, t.behavior, t.enemy_health, t.player_health, t.energy, t.speed,
                                  p->since_ko, p->drops, p->items.occupied, p->last_hits, p->last_xp, p->fighter[1].choice};
        for (unsigned i = 0; i < SDL_arraysize(local); ++i) h = (h ^ local[i]) * 16777619u;
    }
    return h;
}

static bool begin(Play *p)
{
    visual_close(p->visual);
    p->visual = NULL;
    stage_close(p->stage);
    StageMode mode = !p->campaign ? TEMPLE_REGRESSION : p->replay ? CAMPAIGN_REFERENCE : CAMPAIGN_LIVE;
    p->over = false;
    history_reset(p->history);
    if (!p->replay && (!p->source.open || p->source.rules)) {
        clip_free(p->record);
        if (p->source.current) p->rules.progress = *p->source.current;
        p->record = clip_begin(p->source.start, &p->rules, &p->save);
        if (p->source.engine) randomizer_observe(p->source.engine, clip_event, p->record);
        p->check = 2166136261u;
    }
    p->stage = p->source.open ? p->source.open(p->source.context, &p->save)
               : mode == CAMPAIGN_LIVE
                   ? campaign_play(p->rom, ROM_SIZE, p->number, p->retry, p->difficulty, &p->save, p->resume)
                   : campaign_start(p->rom, ROM_SIZE, p->number, p->retry, p->difficulty, mode);
    if (*stage_error(p->stage)) return SDL_SetError("%s", stage_error(p->stage));
    p->exit_step = 0;
    p->visual = visual_open(p->stage);
    p->look = (QueueLook){.half_width = 160};
    return p->visual || SDL_SetError("Stage image preparation failed");
}

static Mixer *open_mixer(const Play *p, bool offline)
{
    const WessLayout layout = stage_sounds(p->stage);
    return mixer_open(&(MixerConfig){.image = p->source.image ? p->source.image : p->rom,
                                     .size = p->source.image ? p->source.size : ROM_SIZE,
                                     .layout = &layout,
                                     .hz = TICK_HZ,
                                     .music_tag = MUSIC_TAG,
                                     .offline = offline});
}

/* Requests of one run of the campaign and of the Temple tape. */
static bool check_sound(Mixer *m, unsigned step, unsigned length)
{
    mixer_drain(m, step, step == length);
    if (step != length) return true;
    const MixerStats s = mixer_stats(m);
    const bool campaign = length == CAMPAIGN_LENGTH;
    if (s.music != (campaign ? 20u : 4u) || s.effects != (campaign ? 12456u : 446u) ||
        s.controls != (campaign ? 27413u : 1517u) || !s.starts || !s.peak || s.dropped ||
        s.delayed)
        return SDL_SetError("%s", campaign ? "WESS campaign trace mismatch" : "WESS trace mismatch");
    return true;
}

static void close_mixer(Play *p)
{
    if (!p->mixer) return;
    const MixerStats s = mixer_stats(p->mixer);
    diagnostics_event("audio starts=%u dropped=%u delayed=%u pending=%u failed=%d",
                      s.starts, s.dropped, s.delayed, s.pending, s.failed);
    printf("WESS music=%u effects=%u updates=%u starts=%u peak=%u dropped=%u delayed=%u worst_blocks=%u "
           "retimed=%u max_trim_blocks=%u pending=%u failed=%d\n",
           s.music, s.effects, s.controls, s.starts, s.peak, s.dropped, s.delayed, s.worst, s.retimed, s.trim,
           s.pending, s.failed);
    mixer_close(p->mixer);
}

Play *play_open(const char *path, bool replay, bool muted, unsigned retry, unsigned difficulty)
{
    return campaign_open(path, NULL, replay, muted, UINT32_MAX, retry, difficulty, false);
}

static Play *open_game(const char *path, const char *folder, const PlaySource *source, bool replay, bool muted,
                       unsigned number, unsigned retry, unsigned difficulty, bool resume)
{
    Play *p = SDL_calloc(1, sizeof(*p));
    if (p) p->rom = resources_load(path, MYTHOLOGIES);
    bool ok = p && p->rom;
    if (!ok) SDL_SetError("Expected a clean 16 MiB MKMSZ USA Rev. 0 big-endian .z64 file");
    if (p) {
        if (source) p->source = *source;
        p->replay = replay;
        p->campaign = number != UINT32_MAX;
        p->number = p->campaign ? number : 0;
        p->resume = resume;
        if (p->campaign && !replay && ok) p->save_path = open_save_file(&p->save, folder);
        p->length = p->campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
        p->retry = retry;
        p->difficulty = difficulty;
        if (!source) p->source.start = (PlayStart){p->campaign ? PLAY_STOCK : PLAY_PRACTICE,
                                                   p->number, retry, difficulty, resume, 0, 0};
        if (source && source->rules) {
            p->rules = *source->rules;
            p->source.rules = &p->rules;
        }
        p->history = history_open(p->source.start);
    }
    if (!ok || !begin(p)) {
        char error[256];
        SDL_strlcpy(error, SDL_GetError(), sizeof error);
        if (p) history_error(p->history, p->stage, "open");
        play_close(p);
        SDL_SetError("%s", error);
        return NULL;
    }
    if (!muted) {
        p->mixer = open_mixer(p, false);
        if (!p->mixer) SDL_Log("Audio disabled: %s", SDL_GetError());
        const char *driver = SDL_GetCurrentAudioDriver();
        diagnostics_event("play audio=%s", p->mixer && driver ? driver : "unavailable");
    }
    return p;
}

Play *campaign_open(const char *path, const char *folder, bool replay, bool muted, unsigned number, unsigned retry,
                    unsigned difficulty, bool resume)
{
    return open_game(path, folder, NULL, replay, muted, number, retry, difficulty, resume);
}

Play *play_from(const char *path, const char *folder, const PlaySource *source, bool muted)
{
    return open_game(path, folder, source, false, muted, 0, 0, 0, false);
}

void play_close(Play *p)
{
    if (!p) return;
    close_mixer(p);
    visual_close(p->visual);
    arena_art_close(p->art);
    stage_close(p->stage);
    randomizer_close(p->room);
    if (p->watch) {
        map_close(&p->watch->map);
        randomizer_close(p->watch->engine);
        SDL_free(p->watch);
    }
    SDL_free(p->save_path);
    SDL_free(p->rom);
    if (p->source.engine) randomizer_observe(p->source.engine, NULL, NULL);
    clip_free(p->record);
    history_close(p->history);
    SDL_free(p);
}

void play_pause(Play *p, bool pause)
{
    mixer_pause(p->mixer, pause);
}

void play_levels(Play *p, MixerLevels levels)
{
    p->levels = levels;
    mixer_levels(p->mixer, levels);
}

bool play_shakes(const Play *p)
{
    return stage_shakes(p->stage);
}

bool play_ended(const Play *p)
{
    return p->over || (!p->room && stage_state(p->stage)->ended);
}

/* Sigma V logical actions, before the game's button configuration. These
 * differ from the Aurora II private route constants for LP, HK and LK. */
uint16_t play_buttons(unsigned keys)
{
    return ((keys & INVENTORY_BUTTON) ? 0x100 : 0) | ((keys & LEFTWARD) ? 0x8000 : 0) |
           ((keys & RIGHTWARD) ? 0x2000 : 0) | ((keys & UPWARD) ? 0x1000 : 0) |
           ((keys & DOWNWARD) ? 0x4000 : 0) | ((keys & RUN_BUTTON) ? 4 : 0) | ((keys & TURN_BUTTON) ? 1 : 0) |
           ((keys & BLOCK_BUTTON) ? 8 : 0) | ((keys & USE_BUTTON) ? 2 : 0) | ((keys & HIGH_PUNCH) ? 16 : 0) |
           ((keys & LOW_PUNCH) ? 128 : 0) | ((keys & HIGH_KICK) ? 32 : 0) | ((keys & LOW_KICK) ? 64 : 0);
}

static void local_view(const Play *p, Frame *f)
{
    f->local = p->room && p->current.lesson.behavior == PLAYER_TWO;
    if (!f->local) return;
    const Fighters *pair = play_fighters(p);
    f->duel = pair->duel;
    for (unsigned i = 0; i < 2; i++) {
        const Fighter *fighter = pair->fighter + i;
        const ClipActor *actor = i ? &p->current.rival : &p->current.hero;
        const unsigned kind = i ? pair->lesson.enemy : pair->lesson.hero;
        const char *name = *actor->id ? actor->name : native_fighter(kind)->name;
        SDL_strlcpy(f->players[i].name, name, sizeof f->players[i].name);
        f->players[i].hp = fighter->life;
        f->players[i].full = fighter->health;
        f->players[i].energy = fighter->energy;
        f->players[i].impact = fighter->impact;
        f->players[i].hits = fighter->display ? fighter->hits : 0;
        f->players[i].xp = fighter->xp;
    }
}

bool play_look(Play *p, Frame *f)
{
    const float reach = f->shape.reach > 160 ? f->shape.reach : 160;
    /* At the console's own size and resolution show what the game drew. */
    const bool plain = !f->look || (reach == 160 && f->look->resolution == 1);
    const QueueLook look = {.half_width = reach, .local = p->look.local, .art = p->art, .scenery = p->art ? p->look.scenery : !plain, .edges = f->look && f->look->hud == HUD_EDGES,
                            .text = f->look ? (TextLook)f->look->text : TEXT_ORIGINAL,
                            .scale = SDL_roundf(f->shape.height * f->density) / 240, .letters = f->letters};
    if (queue_looks_equal(&look, &p->look)) return true;
    p->look = look;
    visual_look(p->visual, look);
    if (!stage_state(p->stage)->step) return true;
    if (!visual_sample(p->visual, p->stage)) return SDL_SetError("%s", stage_error(p->stage));
    f->stage = visual_present(p->visual, 1);
    return true;
}

/* actor_start_run requests descriptor 0x17d for kind 10. It is the only
 * descriptor for event 391. Leave the shared random draw, sequencer status
 * and reference stream intact. Jump and floor effects have other uses. */
static void audible(void *context, const Sound *sound)
{
    if (sound->kind == SOUND_PLAY && sound->event == 391) return;
    mixer_post(context, sound);
}

/* The game's save service copies the committed bytes back into p->save.
 * A viewer has no path, profile, hub, lobby, input device or live callbacks. */
static bool memory_commit(void *context, const uint8_t *bytes)
{
    (void)context;
    (void)bytes;
    return true;
}

static bool installed_character(const ClipActor *a, const Roster *roster, Character **out)
{
    if (!*a->id) return true;
    const int i = roster_find(roster, a->id);
    if (i < 0) return SDL_SetError("Missing character. Install %s to watch.", a->name);
    ClipActor current = {0};
    const SoulEntry *entry = &roster->member[i].file;
    if (!clip_actor(&current, entry) || !clip_same_actor(a, &current))
        return SDL_SetError("%s has changed since recording", a->name);
    char reason[SOUL_REASON];
    *out = character_open(entry->path, reason);
    return *out || SDL_SetError("Cannot load %s", a->name);
}

const Fighters *play_fighters(const Play *p)
{
    return p && p->room ? training_state(p->stage) : NULL;
}

unsigned play_rate(const Play *p)
{
    if (!p || !p->room) return TICK_HZ;
    return 15u << (p->changed ? p->pending.lesson.speed : p->current.lesson.speed);
}

static void room_sound(void *context, const Sound *sound)
{
    Play *p = context;
    Sound timed = *sound;
    timed.step = p->audio_time / 2;
    audible(p->mixer, &timed);
}

static bool room_step(Play *p, uint16_t buttons)
{
    p->audio_time += 4u >> p->current.lesson.speed;
    return stage_step(p->stage, buttons);
}

static bool different_fighters(const TrainingEdit *old, const TrainingEdit *edit)
{
    return (old->lesson.behavior == PLAYER_TWO) != (edit->lesson.behavior == PLAYER_TWO) ||
           old->lesson.hero != edit->lesson.hero || old->lesson.enemy != edit->lesson.enemy ||
           ((old->hero.digest || edit->hero.digest) && !clip_same_actor(&old->hero, &edit->hero)) ||
           ((old->rival.digest || edit->rival.digest) && !clip_same_actor(&old->rival, &edit->rival));
}

/* Start over with the same immutable packages for an ordinary reset.
 * A change of either body builds a new pair before releasing the old one. */
static bool prepare_room(Play *p, const TrainingEdit *edit)
{
    const Lesson t = edit->lesson;
    const bool replace = !p->room || different_fighters(&p->current, edit);
    Randomizer *engine = p->room;
    if (replace) {
        Character *hero = NULL, *rival = NULL;
        char error[160] = "";
        bool ok = installed_character(&edit->hero, p->roster, &hero) && installed_character(&edit->rival, p->roster, &rival);
        if (ok) {
            Extras x = {.training = p->watch ? (uint8_t)p->watch->clip->info.simulation :
                                     p->versus ? VERSUS_REVISION : TRAINING_NOW,
                        .independent = true, .voice = -1, .character = hero, .rival = rival, .lesson = t};
            engine = randomizer_open(p->rom, NULL, &x, error, sizeof error);
        }
        character_close(hero);
        character_close(rival);
        if (!ok) return false;
        if (!engine) return SDL_SetError("Training setup failed. %s", error);
    }
    if (replace || edit->reset) {
        Stage *s = randomizer_tell(engine, 2, NULL, false);
        Visual *visual = s && !*stage_error(s) ? visual_open(s) : NULL;
        if (!visual) {
            stage_close(s);
            if (replace) randomizer_close(engine);
            return SDL_SetError("Cannot prepare Temple");
        }
        visual_close(p->visual);
        stage_close(p->stage);
        p->stage = s;
        if (replace) {
            mixer_close(p->mixer);
            p->mixer = NULL;
            randomizer_close(p->room);
            p->room = engine;
            p->source.image = randomizer_image(engine, &p->source.size);
            bool offline = p->watch && p->watch->tick < clip_first(p->watch->clip);
            if (!p->muted) p->mixer = open_mixer(p, offline);
            mixer_levels(p->mixer, p->levels);
        }
        p->visual = visual;
        p->look.local = t.behavior == PLAYER_TWO;
        visual_look(visual, p->look);
        p->audio_time = 0;
        if (!mixer_reset(p->mixer)) return SDL_SetError("Cannot reset training audio");
        if (p->mixer) stage_listen(s, room_sound, p);
        /* Settle the controllers, palettes and camera with neutral input.
         * Do not put a second of setup between attempts. */
        for (int i = 0; i < 42; ++i) {
            if (!stage_step(s, 0)) return SDL_SetError("Training setup failed. %s", stage_error(s));
            fighters(stage_machine(s))->lesson = t;
        }
        if (!visual_sample(visual, s)) return SDL_SetError("Cannot draw Temple");
    }
    fighters(stage_machine(p->stage))->lesson = t;
    if (edit->drop) {
        const bool belts = t.behavior == PLAYER_TWO && play_fighters(p)->training > TRAINING_V5;
        if (!(belts ? fighter_drop(p->stage, edit->drop) : training_drop(p->stage, edit->drop - 1)))
            return SDL_SetError("Cannot spawn item");
    }
    p->current = *edit;
    p->current.reset = false;
    p->current.drop = 0;
    return true;
}

static bool open_room(Play *p, const Roster *roster, bool muted)
{
    p->muted = muted;
    p->levels = (MixerLevels){100, 100, 100, false};
    p->roster = roster;
    p->look = (QueueLook){.half_width = 160};
    p->check = 2166136261u;
    const unsigned revision = p->watch ? p->watch->clip->info.simulation : TRAINING_NOW;
    return prepare_room(p, &(TrainingEdit){.lesson = lesson_start(revision)});
}

Play *play_training(const char *path, const Roster *roster, bool muted)
{
    Play *p = SDL_calloc(1, sizeof *p);
    if (!p) return NULL;
    p->rom = resources_load(path, MYTHOLOGIES);
    p->source.start = (PlayStart){.mode = PLAY_TRAINING, .difficulty = 2};
    p->history = history_open(p->source.start);
    p->record = clip_begin(p->source.start, NULL, NULL);
    if (!p->rom || !open_room(p, roster, muted)) {
        play_close(p);
        return NULL;
    }
    return p;
}

/* Cache just a stance from the installed fighter's real draw command.
 * No disk cache, no persistent game and no special asset path. */
void play_portrait(const char *path, unsigned kind, RosterMember *m)
{
    Play *p = play_training(path, NULL, true);
    if (!p) return;
    TrainingEdit edit = {.lesson = lesson_defaults()};
    edit.lesson.hero = (uint8_t)kind;
    edit.lesson.behavior = PLAYER_TWO;
    if (prepare_room(p, &edit)) {
        const QueueView *q = visual_present(p->visual, 1)->queue;
        if (q && q->mark[0].shown) {
            const SceneQuad *face = q->quads + q->mark[0].index;
            int w = face->right - face->left + 1, h = face->bottom - face->top + 1;
            if (w > 0 && w <= PORTRAIT_SIDE && h > 0 && h <= PORTRAIT_SIDE && face->bottom < q->rows) {
                m->width = w;
                m->height = h;
                for (int y = 0; y < h; y++)
                    SDL_memcpy(m->portrait + y * w, q->pixels + (y + face->top) * QUEUE_SIDE + face->left, (size_t)w * 4);
            }
        }
    }
    play_close(p);
}

bool play_configure(Play *p, TrainingEdit edit)
{
    if (!p || !p->room || p->watch || p->versus) return false;
    const Lesson t = edit.lesson;
    if (t.speed >= RATES || t.energy >= METERS || t.second_energy >= METERS || t.behavior >= BEHAVIORS || t.player_health >= METERS ||
        t.enemy_health >= METERS || edit.drop > REWARDS || edit.drop == POWER + 1) return false;
    if (!native_fighter(t.hero) || !native_fighter(t.hero)->human || !native_fighter(t.enemy) ||
        (t.behavior == PLAYER_TWO && (!native_fighter(t.enemy)->human || edit.drop > VS_PICKUPS))) return false;
    const TrainingEdit *old = &p->current;
    if (!edit.reset && !different_fighters(old, &edit)) {
        if (edit.drop && play_fighters(p)->items.occupied == (1u << ROOM_ITEMS) - 1) return false;
        if (!edit.drop && !p->changed && !memcmp(&old->lesson, &t, sizeof t)) return true;
    }
    p->pending = edit;
    p->changed = true;
    return true;
}

/* Versus has its own rules, score and lifetime. Its isolated room shares
 * the fighter installer and fixed-step input path with local Training. */
bool play_versus(Play *p, Ruleset rules, TrainingEdit edit)
{
    if (!rule_valid(&rules) || !p || !p->record || p->record->info.ticks || p->versus) return false;
    edit.lesson.behavior = PLAYER_TWO;
    edit.lesson.energy = edit.lesson.second_energy = rules.value[V_ENERGY];
    edit.lesson.speed = rules.value[V_RATE];
    edit.lesson.enemy_health = edit.lesson.player_health = ORDINARY;
    edit.drop = 0;
    edit.reset = true;
    if (!play_configure(p, edit)) return false;
    p->versus = true;
    p->rules.versus = p->record->rules.versus = rules;
    p->record->info.arena = rules.value[V_ARENA];
    p->record->info.simulation = VERSUS_REVISION;
    return true;
}

static bool start_bout(Play *p, TrainingEdit edit, Duel start)
{
    edit.reset = true;
    if (!prepare_room(p, &edit)) return false;
    if (!p->art && (start.env.active || start.rules.value[V_ARENA] != VS_MONASTERY)) {
        p->art = start.env.active ? arena_build(p->rom, ROM_SIZE, &start) :
                 arena_art(p->rom, ROM_SIZE, start.rules.value[V_ARENA]);
        if (!p->art) return SDL_SetError("Cannot load arena scenery");
        p->look.scenery = start.rules.value[V_ARENA] == VS_MONASTERY;
        p->look.art = p->art;
        visual_look(p->visual, p->look);
    }
    arena_snapshot(p->art, &start);
    if (!fighter_arena(p->stage, &start)) return SDL_SetError("Cannot place fighters in this arena");
    /* Give the recovered camera and contact solver both neutral samples
     * before the introduction freezes on the opening poses. */
    for (unsigned i = 0; i < 3; i++)
        if (!room_step(p, 0)) return SDL_SetError("Arena setup failed. %s", stage_error(p->stage));
    return true;
}

static bool versus_tick(Play *p, const TrainingEdit *edit, uint32_t pad)
{
    if (edit) {
        Duel start;
        duel_begin(&start, p->rules.versus, !p->watch || p->watch->clip->info.simulation == VERSUS_REVISION);
        if (!start_bout(p, *edit, start)) return false;
    }
    Duel *d = &fighters(stage_machine(p->stage))->duel;
    uint16_t key[2] = {(uint16_t)pad, (uint16_t)(pad >> 16)};
    if (d->phase == VS_FINISHED) return true;
    if (d->phase == VS_BREAK_TIME) {
        if (d->env.active && (d->moving & d->ko) && d->wait > (d->result ? 33u : 15u)) {
            training_input(p->stage, 0);
            if (!room_step(p, 0)) return false;
            if (!fighter_contest(p->stage, (uint16_t[2]){0})) return false;
            arena_snapshot(p->art, d);
        }
        if (--d->wait) return true;
        if (d->result) {
            d->phase = VS_FINISHED;
            return true;
        }
        Duel next = *d;
        duel_next(&next);
        return start_bout(p, p->current, next);
    }
    if (d->phase == VS_READY) {
        for (int i = 0; i < 2; i++) d->ignore[i] = key[i];
        if (!--d->wait) d->phase = VS_FIGHT;
        return true;
    }
    for (int i = 0; i < 2; i++) {
        d->ignore[i] &= key[i];
        key[i] &= ~d->ignore[i];
    }
    if (d->env.active) for (unsigned i = 0; i < 2; ++i)
        if (d->env.plunging & (1u << i)) key[i] = 0;
    /* Inventory is per fighter. Never open the campaign inventory. */
    training_input(p->stage, key[1] & ~0x102u);
    if (!room_step(p, key[0] & ~0x102u)) return false;
    if (!fighter_contest(p->stage, key)) return false;
    arena_snapshot(p->art, d);
    return true;
}

/* Both replay and live execution take the KO branch on the very same step. */
static bool training_tick(Play *p, const TrainingEdit *edit, uint32_t pad)
{
    if (p->versus) return versus_tick(p, edit, pad);
    const Fighters *state = play_fighters(p);
    const bool ko = state->since_ko >= 30 || stage_state(p->stage)->ended;
    if (edit || ko) {
        TrainingEdit next = edit ? *edit : p->current;
        next.reset |= ko;
        if (!prepare_room(p, &next)) return false;
    }
    if (p->current.lesson.behavior == PLAYER_TWO) {
        if (play_fighters(p)->training > TRAINING_V5) {
            uint16_t key[2] = {(uint16_t)pad, (uint16_t)(pad >> 16)};
            training_input(p->stage, key[1] & ~0x102u);
            if (!room_step(p, key[0] & ~0x102u)) return false;
            if (!fighter_contest(p->stage, key)) return false;
            return true;
        }
        training_input(p->stage, (uint16_t)(pad >> 16));
    }
    else if (pad >> 16) return SDL_SetError("Unexpected second input in replay");
    return room_step(p, (uint16_t)pad);
}

static bool rebuild(Play *p, const char *donor, const Roster *roster)
{
    Watch *w = p->watch;
    const ClipRules *r = &w->clip->rules;
    const PlayStart start = w->clip->info.start;
    p->save = w->clip->save;
    p->save.commit = memory_commit;
    p->save.context = NULL;
    if (start.mode == PLAY_STOCK) {
        p->stage = campaign_play(p->rom, ROM_SIZE, start.stage, start.retry, start.difficulty, &p->save, start.resume);
    } else if (start.mode == PLAY_PRACTICE) {
        p->stage = stage_start(p->rom, ROM_SIZE, start.retry, start.difficulty);
    } else {
        Extras x = r->extras;
        Character *hero = NULL, *rival = NULL;
        uint8_t *bank = r->donor && donor ? resources_load(donor, TRILOGY) : NULL;
        if (r->donor && !bank) return SDL_SetError("Install Trilogy in Options to watch");
        bool ok = installed_character(&r->hero, roster, &hero) && installed_character(&r->rival, roster, &rival);
        const bool story = start.mode == PLAY_STORY;
        if (ok) {
            char error[160] = "";
            x.donor = bank;
            x.character = hero;
            x.rival = rival;
            w->engine = randomizer_open(p->rom, story ? NULL : &r->options, &x, error, sizeof error);
            if (!w->engine) SDL_SetError("Cannot restore replay rules");
        }
        character_close(hero);
        character_close(rival);
        SDL_free(bank);
        if (!w->engine) return false;
        w->choices.value[CHOICE_MAP] = r->map;
        w->choices.value[CHOICE_NEWS] = r->news;
        w->map.stage = -1;
        p->source.image = randomizer_image(w->engine, &p->source.size);
        p->stage = story ? randomizer_tell_at(w->engine, start.stage, start.retry, start.difficulty, &p->save, start.resume)
                         : randomizer_play(w->engine, &r->progress, (int)start.stage);
    }
    if (!p->stage || *stage_error(p->stage)) return SDL_SetError("Cannot restore replay entry");
    p->visual = visual_open(p->stage);
    p->look = (QueueLook){.half_width = 160};
    return p->visual || SDL_SetError("Cannot prepare replay graphics");
}

Play *watch_open(const char *rom, const char *donor, const Roster *roster, const Clip *clip, bool muted)
{
    Play *p = SDL_calloc(1, sizeof *p);
    if (!p) return NULL;
    p->watch = SDL_calloc(1, sizeof *p->watch);
    p->rom = resources_load(rom, MYTHOLOGIES);
    if (p->watch) p->watch->clip = clip;
    p->versus = clip_versus(clip->info.simulation);
    if (p->versus) p->rules.versus = clip->rules.versus;
    bool training = clip->info.start.mode == PLAY_TRAINING;
    if (!p->rom) SDL_SetError("Install the game in Options to watch");
    if (!p->watch || !p->rom || !(training ? open_room(p, roster, muted) : rebuild(p, donor, roster))) {
        char error[256];
        SDL_strlcpy(error, SDL_GetError(), sizeof error);
        play_close(p);
        SDL_SetError("%s", error);
        return NULL;
    }
    p->check = 2166136261u;
    if (!muted && !training) {
        p->mixer = open_mixer(p, true);
        if (p->mixer) stage_listen(p->stage, audible, p->mixer);
    }
    return p;
}

static bool inject(Stage *stage, const ClipEvent *e)
{
    switch (e->kind) {
    case IN_ITEM:
        if (!randomizer_ready(stage)) return false;
        randomizer_receive(stage, (Reward)e->value, e->place);
        break;
    case IN_COUNT: randomizer_received(stage, e->value); break;
    case IN_CHECKS: randomizer_empty(stage, e->checks); break;
    case IN_CLEARS: randomizer_cleared(stage, (uint8_t)e->value); break;
    case IN_DEATH: randomizer_kill(stage); break;
    }
    return true;
}

bool watch_reach(Play *p, unsigned tick, double alpha, Frame *f)
{
    Watch *w = p->watch;
    const Clip *c = w->clip;
    const unsigned first = clip_first(c);
    if (tick > c->info.ticks || tick < w->tick) return SDL_SetError("Invalid replay time");
    if (!play_look(p, f)) return false;
    while (w->tick < tick) {
        if (w->tick == first && (!p->room || first) && p->mixer && !mixer_connect(p->mixer)) {
            stage_listen(p->stage, NULL, NULL);
            close_mixer(p);
            p->mixer = NULL;
        }
        const TrainingEdit *edit = NULL;
        while (w->event < c->count && c->events[w->event].tick == w->tick) {
            if (p->room) edit = &c->events[w->event++].edit;
            else if (!inject(p->stage, &c->events[w->event++])) return SDL_SetError("Replay event out of sync");
        }
        if (p->room) {
            if (!training_tick(p, edit, c->pad[w->tick])) return false;
        } else if (!stage_step(p->stage, (uint16_t)c->pad[w->tick])) return SDL_SetError("Replay simulation stopped");
        const StageState *v = stage_state(p->stage);
        if (w->tick + 1 >= first && !visual_sample(p->visual, p->stage)) return SDL_SetError("Replay graphics failed");
        p->check = fingerprint(p->check, p->stage);
        if (w->tick < first) mixer_drain(p->mixer, p->room ? p->audio_time / 2 : v->step, false);
        else if (p->check != c->check[w->tick % CLIP_WINDOW]) {
            diagnostics_event("replay diverged tick=%u stage=%d", w->tick, v->stage);
            return SDL_SetError("Replay out of sync at step %u", w->tick + 1);
        }
        ++w->tick;
    }
    if (tick <= first) return true;
    f->view.tick = tick - first;
    f->view.alpha = alpha;
    local_view(p, f);
    f->stage = visual_present(p->visual, alpha);
    f->view.cut = f->stage->cut;
    f->temple = f->stage->scene;
    if (w->engine) {
        int stage = stage_state(p->stage)->stage;
        if (w->choices.value[CHOICE_MAP] && w->map.stage != stage && world_stage(stage)) {
            map_close(&w->map);
            map_open(&w->map, p->rom, stage);
        }
        const Plan *plan = c->info.start.mode == PLAY_STORY ? NULL : randomizer_plan(w->engine);
        hud_take(&w->picture, p->stage, plan, p->rom, &w->map, &w->choices);
        f->run = &w->picture;
    }
    return true;
}

static bool advance(Play *p, Session *session, uint64_t now, bool blend, Frame *f)
{
    uint64_t target;
    if (!session_reach(session, now, &target)) return SDL_SetError("Clock moved backwards");
    Clock *clock = &session->clock;
    if (!play_look(p, f)) {
        diagnostics_event("visual sample failed");
        return false;
    }
    while (clock->tick < target) {
        unsigned pressed = 0;
        unsigned held = p->replay ? 0 : session_input(session, &pressed);
        uint32_t second = 0;
        if (p->room && (p->changed ? p->pending.lesson.behavior : p->current.lesson.behavior) == PLAYER_TWO) {
            unsigned edge;
            session->second.hz = clock->hz;
            session->second.tick = clock->tick;
            unsigned other = clock_latch(&session->second, &edge, NULL, NULL);
            second = (uint32_t)play_buttons(other | edge) << 16;
            pressed |= edge & (SAVE_REPLAY_BUTTON | QUICK_RESET_BUTTON);
        }
        if (pressed & SAVE_REPLAY_BUTTON) p->requested = true;
        uint16_t buttons = p->replay ? campaign_pad((unsigned)clock->tick) : play_buttons(held | pressed);
        /* The original turns pages with Use and Turn only. */
        if (!p->replay && (held | pressed) & (HIGH_PUNCH | LOW_PUNCH | HIGH_KICK | LOW_KICK) && stage_reading(p->stage))
            buttons |= play_buttons(USE_BUTTON);
        ++clock->tick;
        if (!p->room && ((pressed & RESTART_BUTTON) || (p->exit_step && (pressed & LOW_PUNCH)))) {
            if (!begin(p)) return false;
            session->digest = 2166136261u;
        }
        if (p->exit_step && !p->replay) continue;
        /* The audio device can already be pulling silence during window
         * and pipeline creation. Anchor deadlines to the first simulation
         * step, including the first step after an explicit restart. */
        if (!stage_state(p->stage)->step && p->mixer) {
            if (!mixer_reset(p->mixer)) {
                diagnostics_event("audio reset failed");
                return false;
            }
            stage_listen(p->stage, p->offline ? mixer_post : audible, p->mixer);
        }
        history_input(p->history, p->stage, buttons, session->digest);
        bool stepped;
        if (p->room) {
            if (!p->versus && (pressed & QUICK_RESET_BUTTON)) {
                if (!p->changed) p->pending = p->current;
                p->changed = p->pending.reset = true;
            }
            if (p->changed) clip_training(p->record, &p->pending);
            stepped = training_tick(p, p->changed ? &p->pending : NULL, buttons | second);
            p->changed = false;
            if (!stepped) return false;
        } else stepped = stage_step(p->stage, buttons);
        if (!stepped || !visual_sample(p->visual, p->stage)) {
            diagnostics_event("%s failed", stepped ? "visual sample" : "simulation");
            return SDL_SetError("%s", stage_error(p->stage));
        }
        if (p->source.stepped && !p->source.stepped(p->source.context, p->stage)) p->over = true;
        const StageState *v = stage_state(p->stage);
        if (p->offline && !check_sound(p->mixer, v->step, p->length)) return false;
        if (!p->room && (v->ended || (!p->campaign && v->stage)) && !p->exit_step) p->exit_step = v->step;
        if (v->player.action) ++p->active_steps;
        session->digest = stage_digest(session->digest, v);
        if (p->record) {
            p->check = fingerprint(p->check, p->stage);
            clip_tick(p->record, buttons | second, (unsigned)v->stage, p->check);
        }
    }
    f->view = session_view(session);
    local_view(p, f);
    f->stage = visual_present(p->visual, blend ? f->view.alpha : 1);
    f->view.cut = f->stage->cut;
    f->temple = f->stage->scene;
    f->run = p->source.picture ? p->source.picture(p->source.context, p->stage, blend) : NULL;
    if (p->campaign && p->replay && target == CAMPAIGN_LENGTH) {
        const StageState *v = f->stage->state;
        LiftStats stats = lift_stats(stage_machine(p->stage));
        printf("campaign ticks=%u stage=%d selector=%d xp=%d lives=%d textures=%u missing=%u "
               "calls=%llu mismatches=%llu unproven=%llu digest=%08" PRIx32 "\n",
               v->step, v->stage, v->selector, v->xp, v->lives, f->stage->decoded, f->stage->misses,
               stats.calls, stats.mismatches, stats.leftovers, session->digest);
        if (v->stage != 4 || v->selector != 2 || v->xp != 1589 || v->lives != 2 || stats.mismatches || stats.leftovers ||
            session->digest != 0x7dc16d36u || f->stage->misses)
            return SDL_SetError("Campaign replay diverged");
    }
    if (!p->campaign && p->replay && target == TAPE_LENGTH) {
        printf("C entries=%06x calls=%u\n", f->stage->state->entries, f->stage->state->projected);
        printf("temple ticks=%u exit=%u active=%u decoded=%u missed=%u digest=%08" PRIx32 "\n",
               f->stage->state->step, p->exit_step, p->active_steps, f->stage->decoded, f->stage->misses,
               session->digest);
        if (p->exit_step != STAGE_EXIT || session->digest != 0xb1087c80u || f->stage->misses ||
            lift_stats(stage_machine(p->stage)).leftovers)
            return SDL_SetError("Temple replay diverged");
    }
    return true;
}

/* Exercise both live binding paths against the entire held-input stream.
 * The virtual events don't require a window or a physical device. */
bool play_advance(Play *p, Session *session, uint64_t now, bool blend, Frame *f)
{
    if (advance(p, session, now, blend, f)) return true;
    char error[256];
    SDL_strlcpy(error, SDL_GetError(), sizeof error);
    history_error(p->history, p->stage, "gameplay");
    return SDL_SetError("%s", error);
}

static bool check_bindings(bool controller, unsigned length)
{
    static const struct {
        uint16_t mask;
        SDL_Scancode key;
        SDL_GamepadButton button;
    } pairs[] = {{0x8000, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT},
                 {0x2000, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
                 {0x1000, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},
                 {0x4000, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                 {16, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST},
                 {128, SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH},
                 {32, SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH},
                 {64, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST},
                 {1, SDL_SCANCODE_C, SDL_GAMEPAD_BUTTON_INVALID},
                 {2, SDL_SCANCODE_D, SDL_GAMEPAD_BUTTON_INVALID},
                 {4, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
                 {8, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
                 {256, SDL_SCANCODE_I, SDL_GAMEPAD_BUTTON_BACK}};
    Devices device = {.map = &game_controls};
    Session session;
    session_open(&session);
    Clock *clock = &session.clock;
    uint16_t previous = 0;
    for (unsigned i = 0; i < length + 2; i++) {
        uint16_t pad = i == length ? 0x100 : i < length ? campaign_pad(i) : 0;
        for (unsigned j = 0; j < SDL_arraysize(pairs); j++) {
            if (!((pad ^ previous) & pairs[j].mask)) continue;
            SDL_Event e = {0};
            bool down = (pad & pairs[j].mask) != 0;
            if (controller && pairs[j].button == SDL_GAMEPAD_BUTTON_INVALID) {
                e.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
                e.gaxis.axis = pairs[j].mask == 1 ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
                e.gaxis.value = down ? SDL_JOYSTICK_AXIS_MAX : 0;
            } else if (controller) {
                e.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
                e.gbutton.down = down;
                e.gbutton.button = (uint8_t)pairs[j].button;
            } else {
                e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
                e.key.down = down;
                e.key.scancode = pairs[j].key;
            }
            e.common.timestamp = clock_ns(clock, i);
            if (!route_input(&device, &e, clock)) return false;
        }
        unsigned pressed;
        unsigned held = session_input(&session, &pressed);
        if (play_buttons(held | pressed) != pad || clock->late) return false;
        previous = pad;
        ++clock->tick;
    }
    return true;
}

static bool verify(const char *path, bool campaign)
{
    unsigned length = campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
    if (!check_bindings(false, length) || !check_bindings(true, length))
        return SDL_SetError("Input mapping mismatch");
    Play *p = campaign_open(path, NULL, true, true, campaign ? 0 : UINT32_MAX, 0, 2, false);
    if (!p) return false;
    p->mixer = open_mixer(p, true);
    if (!p->mixer) {
        play_close(p);
        return false;
    }
    p->offline = true;
    Session session;
    session_open(&session);
    Frame frame = {0};
    bool ok = true;
    for (uint64_t tick = 1; ok && tick <= p->length; tick++) {
        ok = play_advance(p, &session, clock_ns(&session.clock, tick), true, &frame);
        if (ok && !campaign && frame.stage->state->player.action && !frame.temple)
            ok = SDL_SetError("No Temple geometry at step %u", (unsigned)tick);
    }
    play_close(p);
    return ok;
}

bool play_verify(const char *path)
{
    return verify(path, false);
}

bool campaign_verify(const char *path)
{
    return verify(path, true);
}
