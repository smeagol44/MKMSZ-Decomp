/* Private driver: play a scripted stage with an extension and take pictures
 * without a window. Never run with media in CI.
 *   probe ROM [--image FILE] [--stage N] [--retry N] [--run STEPS:PAD,...]
 *         [--fill-sprites 1] enlarge both loaded bodies with unused poses
 *         [--memory 1] peak active lists, region bytes, host stacks and local rewind check
 *         [--digests 1] the pre-input digest for each tick [--difficulty 0-4]
 *         [--shot STEP,STEP,...] [--out FOLDER] [--state STEP,...] [--debris STEP,...]
 *         [--set STEP:ADDRESS=VALUE,...] a word of guest memory, for test setups
 *         [--dump STEP:ADDRESS=WORDS,...] guest memory before the step
 *         [--start STEP:FUNCTION,...] a process of the game's, such as a stage's end
 *         [--go STEP:PLACE,...] put the player at a pickup, with --seed
 *         [--heal STEPS] the player gets his health back every so many steps
 *         [--rewind STEPS] an experiment for playing over a network: every so many steps go on
 *              as many with another input, return and go on with the right one. The last line's
 *              digest of the memory has to stay what it is without. Needs BYWARD_THREADS=off
 *         [--weak STEP] from there on a hit is enough for each enemy
 *         [--put STEP:X:Y,...] put the player there, in the units that --state tells
 *         [--foe STEP:NUMBER:AWAY,...] put an enemy so far to the right of the player, on his
 *              level. They are counted from 0, as --state tells them
 *         [--changes STEP] tell each new action of the player from there on
 *         [--tape STEPS] the recorded way through the whole campaign, in place of --stage and --run
 *         [--poses STEP] tell each new picture of the player from there on: the name of
 *              the character's sprite, "nothing", "effect", such as blood, or "game" for the
 *              game's own fighter. Without
 *              a character, the state of the player's file whose script he is in
 *         [--extras turn,attack,specials,jump,run] other controls, with --seed
 *         [--outfit MODE] a value of the outfit's choice
 *         [--meters HERO:ENEMY:ENERGY] Training rules [--listen 1] print sound requests
 *         [--training HERO:ENEMY:POLICY] kinds in hex; [--drop STEP:REWARD,...] [--pad2 STEPS:PAD,...]
 *         [--character PACKAGE] with --seed
 *         [--rival PACKAGE] who stands in for Temple's Scorpion, with --seed
 *         [--everywhere 1] and for every other enemy
 *         [--seed TEXT] a Randomizer run, with [--options OPTION,...]
 *         [--lives 1-10] Randomizer starting lives, including the current one
 *         --options tale with a seed uses Story's extension instead
 *         (story on its own only enables story pages in Randomizer)
 * PAD is a hexadecimal mask as in campaign_pad. */
#include "build.h"
#include "cartridge.h"
#include "character.h"
#include "fill_sprites.h"
#include "extension.h"
#include "moment.h"
#include "stage_digest.h"
#include "run.h"
#include "sound.h"
#include "voice.h"
#include "visual.h"
#include <byward/lift.h>
#include <byward/context.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 640, H = 480 };

static uint8_t *load(const char *path, size_t size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *data = malloc(size + 1);
    if (!f || !data || fread(data, 1, size + 1, f) != size) {
        fprintf(stderr, "cannot read %s\n", path);
        exit(1);
    }
    fclose(f);
    return data;
}

/* On the console's screen. This picture is for looking at positions and
 * textures. How the game looks is the engine's scene pass. */
static void triangle(uint8_t *out, const QueueView *q, const SceneQuad *quad, const SceneCorner *a, const SceneCorner *b,
                     const SceneCorner *c)
{
    if (a->z < 1 || b->z < 1 || c->z < 1) return;
    const float zoom = 2 * q->focal;
    const float x[] = {W / 2 + zoom * a->x / a->z, W / 2 + zoom * b->x / b->z, W / 2 + zoom * c->x / c->z};
    const float y[] = {H / 2 + zoom * a->y / a->z, H / 2 + zoom * b->y / b->z, H / 2 + zoom * c->y / c->z};
    const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
    if (fabsf(area) < 1e-4f) return;
    int x0 = (int)fmaxf(0, floorf(fminf(x[0], fminf(x[1], x[2])))), x1 = (int)fminf(W - 1, ceilf(fmaxf(x[0], fmaxf(x[1], x[2]))));
    int y0 = (int)fmaxf(0, floorf(fminf(y[0], fminf(y[1], y[2])))), y1 = (int)fminf(H - 1, ceilf(fmaxf(y[0], fmaxf(y[1], y[2]))));
    for (int j = y0; j <= y1; ++j)
        for (int i = x0; i <= x1; ++i) {
            const float px = (float)i + .5f, py = (float)j + .5f;
            const float u = ((x[1] - px) * (y[2] - py) - (x[2] - px) * (y[1] - py)) / area;
            const float v = ((x[2] - px) * (y[0] - py) - (x[0] - px) * (y[2] - py)) / area, w = 1 - u - v;
            if (u < 0 || v < 0 || w < 0) continue;
            const int s = (int)fmaxf(quad->left, fminf(quad->right, floorf(u * a->u + v * b->u + w * c->u)));
            const int t = (int)fmaxf(quad->top, fminf(quad->bottom, floorf(u * a->v + v * b->v + w * c->v)));
            const uint32_t texel = quad->texture ? q->pixels[t * QUEUE_SIDE + s] : UINT32_MAX;
            const float alpha = (float)(texel >> 24) * (float)(a->tint >> 24) / 65025.f;
            if (alpha <= 0) continue;
            uint8_t *p = out + 3 * (j * W + i);
            for (int k = 0; k < 3; ++k) {
                const float shade = u * (float)(a->tint >> 8 * k & 255) + v * (float)(b->tint >> 8 * k & 255) +
                                    w * (float)(c->tint >> 8 * k & 255);
                p[k] = (uint8_t)fminf(255, (float)p[k] * (quad->light ? 1 : 1 - alpha) + alpha * (float)(texel >> 8 * k & 255) * shade / 255.f);
            }
        }
}

static void picture(const StageView *v, const char *folder, unsigned step)
{
    static uint8_t out[W * H * 3];
    char name[512];
    memset(out, 0, sizeof out);
    for (unsigned i = 0; i < v->queue->count; ++i) {
        const SceneQuad *q = &v->queue->quads[i];
        triangle(out, v->queue, q, &q->corner[1], &q->corner[0], &q->corner[3]);
        triangle(out, v->queue, q, &q->corner[1], &q->corner[3], &q->corner[2]);
    }
    snprintf(name, sizeof name, "%s/%06u.ppm", folder, step);
    FILE *f = fopen(name, "wb");
    if (!f) return;
    fprintf(f, "P6 %d %d 255\n", W, H);
    fwrite(out, 1, sizeof out, f);
    fclose(f);
}

static bool listed(const char *list, unsigned step)
{
    while (list && *list) {
        char *end;
        const unsigned long from = strtoul(list, &end, 10);
        if (*end == '/') { /* every nth */
            const unsigned long n = strtoul(end + 1, &end, 10);
            if (step >= from && n && (step - from) % n == 0) return true;
        } else if (step == from)
            return true;
        list = *end ? end + 1 : end;
    }
    return false;
}

static void poke(Machine *s, const char *list, unsigned step)
{
    unsigned at, address, value;
    int used;
    while (list && sscanf(list, "%u:%x=%x%n", &at, &address, &value, &used) == 3) {
        if (at == step) put32(s, address, value);
        list += used;
        if (*list++ != ',') break;
    }
}

static void dump(Machine *s, const char *list, unsigned step)
{
    unsigned at, address, count;
    int used;
    while (list && sscanf(list, "%u:%x=%u%n", &at, &address, &count, &used) == 3) {
        for (unsigned i = 0; at == step && i < count; ++i)
            printf("%s%08x%s", i % 8 ? " " : "    ", (unsigned)word_at(s, address + 4 * i), i % 8 == 7 || i + 1 == count ? "\n" : "");
        list += used;
        if (*list++ != ',') break;
    }
}

static void start(Machine *s, const char *list, unsigned step)
{
    unsigned at, function;
    int used;
    while (list && sscanf(list, "%u:%x%n", &at, &function, &used) == 2) {
        if (at == step) {
            /* As the stage does it between frames, with an argument of 0. */
            put32(s, 0x802ece20, 0x80111eac);
            put32(s, 0x80111eac + 0x6f4, 0);
            stage_call_idle(s, 0x8002830c, 0x15, function);
        }
        list += used;
        if (*list++ != ',') break;
    }
}

static void visit(Machine *s, const char *list, unsigned step)
{
    unsigned at, place;
    int used;
    while (list && sscanf(list, "%u:%u%n", &at, &place, &used) == 2) {
        const Word actor = word_at(s, 0x802e73dc);
        if (at == step && actor && place < PICKUPS) {
            const WorldStage *stage = world_stage(places[place].stage);
            const Word record = 0x802ece30 + places[place].record - stage->overlay_rom;
            put32(s, actor + 0x2c, word_at(s, record) - 0x1800);
            put32(s, actor + 0x30, word_at(s, record + 4) - 0x3000);
            put32(s, actor + 0x34, word_at(s, record + 8));
        }
        list += used;
        if (*list++ != ',') break;
    }
}

static void place(Machine *s, const char *list, unsigned step)
{
    unsigned at;
    int x, y, used;
    while (list && sscanf(list, "%u:%d:%d%n", &at, &x, &y, &used) == 3) {
        const Word actor = word_at(s, 0x802e73dc);
        if (at == step && actor) {
            put32(s, actor + 0x2c, (Word)x << 8);
            put32(s, actor + 0x30, (Word)y << 8);
        }
        list += used;
        if (*list++ != ',') break;
    }
}

static void gather(Machine *s, const char *list, unsigned step)
{
    unsigned at, wanted;
    int away, used;
    while (list && sscanf(list, "%u:%u:%d%n", &at, &wanted, &away, &used) == 3) {
        const Word actor = word_at(s, 0x802e73dc);
        unsigned n = 0;
        for (Word node = word_at(s, 0x80111eac); at == step && actor && node; node = word_at(s, node)) {
            const Word slot = half_at(s, node + 0x6d8), body = word_at(s, node + 0x6e0);
            if (slot < 2 || slot > 5 || n++ != wanted || !body) continue;
            put32(s, body + 0x2c, word_at(s, actor + 0x2c) + ((Word)away << 8));
            put32(s, body + 0x30, word_at(s, actor + 0x30));
        }
        list += used;
        if (*list++ != ',') break;
    }
}

/* The player's file: two tables of offsets, and what they lead to. */
static void told_state(Machine *s, Word base, Word at, char *out, size_t size)
{
    enum { SECOND = 0x2b, SECOND_AT = 0x104 };
    Word best = 0;
    snprintf(out, size, "?");
    for (Word i = 0; i < SECOND_AT / 4 + SECOND; ++i) {
        const Word start = word_at(s, base + 4 * i);
        if (!start || start > at - base || start < best) continue;
        if (start > best) *out = 0;
        best = start;
        const size_t used = strlen(out);
        snprintf(out + used, size - used, "%s%x:%x", used ? "=" : "", i >= SECOND_AT / 4, i >= SECOND_AT / 4 ? i - SECOND_AT / 4 : i);
    }
    const size_t used = strlen(out);
    snprintf(out + used, size - used, "+%x", at - base - best);
}

static unsigned long long digest(const Machine *s)
{
    unsigned long long h = 0xcbf29ce484222325;
    for (unsigned i = 0; i < RAM_SIZE; ++i) h = (h ^ s->ram[i]) * 0x100000001b3;
    for (const Region *r = s->regions.first; r; r = r->next) {
        h = ((h ^ r->base) * 0x100000001b3 ^ r->size) * 0x100000001b3;
        for (Word i = 0; i < r->size; ++i) h = (h ^ r->bytes[i]) * 0x100000001b3;
    }
    return h;
}

/* Count actual list members between ticks. Detached records and peaks
 * inside one tick are outside this measurement. */
static Word peak(Machine *s, Word head, Word old)
{
    Word n = 0;
    for (Word p = word_at(s, head); p; p = word_at(s, p)) {
        if (++n > 256) {
            fprintf(stderr, "bad list %08x\n", head);
            exit(1);
        }
    }
    return n > old ? n : old;
}

static void memory_report(Machine *s, Randomizer *r, Word actors, Word controllers)
{
    size_t bytes = 0, compared = s->lift.expected ? RAM_SIZE * sizeof(uint16_t) : 0;
    unsigned count = 0;
    for (Region *block = s->regions.first; block; block = block->next) {
        ++count;
        bytes += block->size;
        if (block->expected) compared += block->size * sizeof(uint16_t);
    }
    const Build *hero = r ? randomizer_build(r) : NULL, *rival = r ? randomizer_rival(r) : NULL;
    printf("core %u hooks %zu host state %zu regions %u bytes %zu comparison %zu hero %u rival %u\n",
           (unsigned)RAM_SIZE, sizeof s->hooks, s->state_size, count, bytes, compared,
           hero ? hero->size : 0, rival ? rival->size : 0);
    printf("peak linked actors %u controllers %u host stacks %u\n", actors, controllers, context_stats(s).stacks);
    if (hero && hero->region) {
        /* Local, same-build comparison only. No machine or host pointers. */
        const uint8_t *p = (const uint8_t *)act_notes(s);
        Word h = 2166136261u;
        for (size_t i = 0; i < sizeof(ActNotes); ++i) h = (h ^ p[i]) * 16777619u;
        printf("combat notes %08x\n", h);
    }
}

static void weaken(Machine *s)
{
    for (Word node = word_at(s, 0x80111eac); node; node = word_at(s, node)) {
        const unsigned slot = half_at(s, node + 0x6d8);
        if (slot >= 2 && slot <= 5 && (int16_t)half_at(s, node + 0x654) > 1) put16(s, node + 0x654, 1);
    }
}

/* What Temple's Scorpion shows, and in it the pictures of who stands in for him. */
static void told_rival(Stage *stage, const Build *build, const Character *c, unsigned step)
{
    static char was[120];
    Machine *s = stage_machine(stage);
    for (Word node = word_at(s, 0x80111eac); node; node = word_at(s, node)) {
        const unsigned slot = half_at(s, node + 0x6d8);
        const Word actor = word_at(s, node + 0x6e0);
        if (slot < 2 || slot > 5 || !actor || half_at(s, actor + 0x78) != 0x12) continue;
        const int n = build_shows(s, build, actor);
        const char *name = n >= 0 && c ? c->sprite[n].name : n == SHOWS_NOTHING ? "nothing" : n == SHOWS_AN_EFFECT ? "effect" : "game";
        char now[120];
        snprintf(now, sizeof now, "%s act %x", name, half_at(s, node + 0x6aa));
        if (strcmp(was, now)) printf("%u rival %s\n", step, now);
        snprintf(was, sizeof was, "%s", now);
    }
}

static void told_pose(Stage *stage, const Build *build, const Character *c, unsigned step, unsigned long pad, bool first)
{
    enum { A_X = 0x2c, A_Y = 0x30, A_BASE = 0x98, C_CURSOR = 0x6e4, FLIP = 0x10 };
    static Word last;
    static char was[120];
    Machine *s = stage_machine(stage);
    const Word actor = word_at(s, 0x802e73dc);
    if (!actor) return;
    char now[120];
    if (c) {
        const int n = build_shows(s, build, actor);
        snprintf(now, sizeof now, "%s", n >= 0 ? c->sprite[n].name : n == SHOWS_NOTHING ? "nothing" : n == SHOWS_AN_EFFECT ? "effect" : "game");
    } else
        snprintf(now, sizeof now, "%x", word_at(s, actor + 0x74) - word_at(s, actor + A_BASE));
    const Word shape = word_at(s, actor + 0x74);
    if (!first && shape == last && !strcmp(was, now)) return;
    last = shape;
    snprintf(was, sizeof was, "%s", now);
    const Word base = word_at(s, actor + A_BASE), cursor = word_at(s, word_at(s, 0x802C1AC0) + C_CURSOR);
    char state[80] = "";
    if (cursor >= base && cursor < base + FIGHTER_FILE_SIZE) told_state(s, base, cursor, state, sizeof state);
    printf("%u pose %s act %x pad %lx x %d y %d %s %s\n", step, now, stage_state(stage)->player.action, pad, (int)word_at(s, actor + A_X) >> 8,
           (int)word_at(s, actor + A_Y) >> 8, half_at(s, actor + 0x8c) & FLIP ? "<" : ">", state);
}

static bool option(const char *list, const char *name)
{
    const char *at = list ? strstr(list, name) : NULL;
    return at && (at == list || at[-1] == ',') && (!at[strlen(name)] || at[strlen(name)] == ',');
}

static void report(const Stage *s, const Plan *plan)
{
    const RunState *t = run_state(s);
    const Progress *run = &t->run;
    printf("  run: stage %d page %d powers %d sparks %d lives %d continues %d health %d owed %d cleared %x%s%s found", run->stage,
           run->page, run->powers, run->sparks, run->lives, run->continues, run->health, run->owed_count, run->cleared,
           run->over ? " over" : "", run->won ? " won" : "");
    for (unsigned i = 0; i < plan->count; ++i)
        if (run_has(run, i)) printf(" %u:%s", i, reward_info[plan->at[i]].key);
    for (int b = 0; b < BOXES; ++b) {
        printf(" |");
        for (int i = 0; i < SLOTS; ++i)
            if (run->box[b][i] != NO_ITEM) printf(" %d", run->box[b][i]);
    }
    puts("");
}

static void listen(void *context, const Sound *sound)
{
    (void)context;
    if (sound->kind == SOUND_PLAY) printf("%u sound %d\n", sound->step, sound->event);
}

int main(int argc, char **argv)
{
    const char *seed = NULL, *options = NULL, *visits = NULL, *spots = NULL, *foes = NULL, *starts = NULL, *extras = NULL, *donor = NULL;
    unsigned changes = UINT32_MAX, poses = UINT32_MAX, tape = 0, heal = 0, rewind_by = 0, weak = UINT32_MAX;
    Character *character = NULL, *rival = NULL;
    int outfit = 0, toasty_seen = 0;
    const char *package = NULL, *opponent = NULL;
    int doing = -1, facing = -1;
    Moment moment = {0};
    bool everywhere = false, training = false;
    const char *drops = NULL, *second = NULL;
    unsigned other_steps = 0, other_pad = 0;
    Lesson lesson = lesson_defaults();
    bool hear = false;
    const char *image = NULL, *run = "300:0", *shots = NULL, *out = ".", *states = NULL, *debris = NULL, *sets = NULL, *dumps = NULL;
    unsigned number = 0, retry = 0, difficulty = 2, lives = 5;
    uint32_t trace = 2166136261u;
    bool digests = false, memory = false, fill = false;
    Word actors = 0, controllers = 0;
    for (int i = 2; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--image")) image = argv[i + 1];
        else if (!strcmp(argv[i], "--fill-sprites")) fill = atoi(argv[i + 1]) != 0;
        else if (!strcmp(argv[i], "--memory")) memory = atoi(argv[i + 1]) != 0;
        else if (!strcmp(argv[i], "--digests")) digests = atoi(argv[i + 1]) != 0;
        else if (!strcmp(argv[i], "--difficulty")) difficulty = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--lives")) lives = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--stage")) number = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--retry")) retry = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--run")) run = argv[i + 1];
        else if (!strcmp(argv[i], "--shot")) shots = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) out = argv[i + 1];
        else if (!strcmp(argv[i], "--debris")) debris = argv[i + 1];
        else if (!strcmp(argv[i], "--state")) states = argv[i + 1];
        else if (!strcmp(argv[i], "--set")) sets = argv[i + 1];
        else if (!strcmp(argv[i], "--dump")) dumps = argv[i + 1];
        else if (!strcmp(argv[i], "--start")) starts = argv[i + 1];
        else if (!strcmp(argv[i], "--go")) visits = argv[i + 1];
        else if (!strcmp(argv[i], "--put")) spots = argv[i + 1];
        else if (!strcmp(argv[i], "--foe")) foes = argv[i + 1];
        else if (!strcmp(argv[i], "--seed")) seed = argv[i + 1];
        else if (!strcmp(argv[i], "--extras")) extras = argv[i + 1];
        else if (!strcmp(argv[i], "--character")) package = argv[i + 1];
        else if (!strcmp(argv[i], "--rival")) opponent = argv[i + 1];
        else if (!strcmp(argv[i], "--listen")) hear = atoi(argv[i + 1]) != 0;
        else if (!strcmp(argv[i], "--meters")) {
            unsigned a, b, c;
            if (sscanf(argv[i + 1], "%u:%u:%u", &a, &b, &c) != 3 || a >= METERS || b >= METERS || c >= METERS) return 2;
            lesson.player_health = (uint8_t)a;
            lesson.enemy_health = (uint8_t)b;
            lesson.second_energy = lesson.energy = (uint8_t)c;
        }
        else if (!strcmp(argv[i], "--pad2")) second = argv[i + 1];
        else if (!strcmp(argv[i], "--drop")) drops = argv[i + 1];
        else if (!strcmp(argv[i], "--training")) {
            unsigned hero, enemy, mode;
            if (sscanf(argv[i + 1], "%x:%x:%u", &hero, &enemy, &mode) != 3 || hero >= NATIVE_KINDS || enemy >= NATIVE_KINDS || mode >= BEHAVIORS) return 2;
            lesson.hero = (uint8_t)hero;
            lesson.enemy = (uint8_t)enemy;
            lesson.behavior = (uint8_t)mode;
            training = true;
            retry = 0;
            seed = "A";
        }
        else if (!strcmp(argv[i], "--everywhere")) everywhere = atoi(argv[i + 1]) != 0;
        else if (!strcmp(argv[i], "--donor")) donor = argv[i + 1];
        else if (!strcmp(argv[i], "--outfit")) outfit = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--changes")) changes = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--poses")) poses = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--heal")) heal = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--rewind")) rewind_by = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--weak")) weak = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--tape")) tape = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--options")) options = argv[i + 1];
        else return 2;
    }
    if (argc < 2 || difficulty > 4 || lives < 1 || lives > 10) return 2;
    uint8_t *rom = load(argv[1], ROM_SIZE), *other = image ? load(image, ROM_SIZE) : NULL;
    const Extension extension = {.image = other, .image_size = ROM_SIZE};
    Randomizer *r = NULL;
    Stage *s;
    if (seed) {
        RunOptions o = {.plan = {.powers = !option(options, "experience"), .clears = option(options, "clears"),
                                 .shuffle_powers = option(options, "order"), .enemies = option(options, "enemies"),
                                 .required = REQUIRED_STOCK},
                        .difficulty = (int)difficulty, .lives = (int)lives, .continues = 3, .keep_health = true, .story = option(options, "story"),
                        .all_keys = option(options, "keys"), .all_powers = option(options, "powers")};
        static char text[8192];
        char error[96];
        Progress run;
        seed_from_text(seed, o.plan.seed);
        char reason[SOUL_REASON];
        character = package ? character_open(package, reason) : NULL;
        if (package && !character) return fprintf(stderr, "%s\n", reason), 1;
        rival = opponent ? character_open(opponent, reason) : NULL;
        if (opponent && !rival) return fprintf(stderr, "%s\n", reason), 1;
        if (fill && (!fill_sprites(character) || !fill_sprites(rival)))
            return fprintf(stderr, "Need two imported fighters and space to expand both\n"), 1;
        const Extras x = {.training = training ? TRAINING_NOW : 0, .lesson = lesson, .independent = option(options, "independent"), .moves = {option(extras, "turn"), option(extras, "attack"), option(extras, "specials"), option(extras, "jump"),
                                    option(extras, "run")},
                          .outfit = {outfit, 60}, .character = character, .rival = rival, .everywhere = everywhere, .toasty = donor != NULL, .voice = donor && seed ? voice_of_seed(seed) : -1, .donor = donor ? load(donor, 12 << 20) : NULL};
        const bool tale = training || option(options, "tale");
        r = randomizer_open(rom, tale ? NULL : &o, &x, error, sizeof error);
        free((void *)(uintptr_t)x.donor);
        if (!r) return fprintf(stderr, "%s\n", error), 1;
        if (tale) s = randomizer_tell(r, difficulty, NULL, false);
        else {
            plan_describe(&o.plan, randomizer_plan(r), text, sizeof text);
            if (option(options, "spoil")) puts(text);
            run_new(&o, &run);
            s = randomizer_play(r, &run, (int)number);
        }
        if (s && (retry || (tale && number)) && !*stage_error(s)) { /* the same from a retry point, which a run doesn't have */
            const Extension *same = stage_extension(stage_machine(s));
            stage_close(s);
            s = campaign_extend(rom, ROM_SIZE, number, retry, difficulty, NULL, false, same);
        }
    } else if (tape)
        s = campaign_start(rom, ROM_SIZE, 0, 0, 2, CAMPAIGN_REFERENCE);
    else
        s = campaign_extend(rom, ROM_SIZE, number, retry, difficulty, NULL, false, &extension);
    if (!s || *stage_error(s)) {
        fprintf(stderr, "open: %s\n", stage_error(s));
        return 1;
    }
    if (hear) stage_listen(s, listen, NULL);
    Visual *v = visual_open(s);
    const LiftStats begin = lift_stats(stage_machine(s));
    printf("native functions %u of %u\n", begin.live, begin.functions);
    unsigned step = 0;
    int result = 0;
    while ((tape ? step < tape : *run) && !result) {
        char *end = NULL;
        unsigned long steps = tape ? 1 : strtoul(run, &end, 10), pad = tape ? campaign_pad(step) : strtoul(*end == ':' ? end + 1 : "0", &end, 16);
        if (end) run = *end ? end + 1 : end;
        while (steps--) {
            ++step;
            if (second) {
                if (!other_steps && *second) {
                    if (sscanf(second, "%u:%x", &other_steps, &other_pad) != 2 || !other_steps) return 2;
                    second = strchr(second, ',');
                    second = second ? second + 1 : "";
                }
                training_input(s, (uint16_t)(other_steps ? other_pad : 0));
                if (other_steps) --other_steps;
            }
            if (drops) {
                unsigned when, what;
                if (sscanf(drops, "%u:%u", &when, &what) != 2) return 2;
                if (when == step) {
                    if (!training_drop(s, what)) return fprintf(stderr, "cannot place item %u\n", what), 1;
                    drops = strchr(drops, ',');
                    if (drops) ++drops;
                }
            }
            poke(stage_machine(s), sets, step);
            if (step >= weak) weaken(stage_machine(s));
            const Word fighter = heal && step % heal == 0 ? word_at(stage_machine(s), 0x802c1ac0) : 0;
            if (fighter && (int16_t)half_at(stage_machine(s), fighter + 0x654) > 0) put16(stage_machine(s), fighter + 0x654, 166);
            dump(stage_machine(s), dumps, step);
            visit(stage_machine(s), visits, step);
            place(stage_machine(s), spots, step);
            gather(stage_machine(s), foes, step);
            start(stage_machine(s), starts, step);
            if (rewind_by && step % rewind_by == 0) {
                if (!keep(&moment, stage_machine(s))) return fprintf(stderr, "Cannot capture stage, rewind needs BYWARD_THREADS=off\n"), 1;
                for (unsigned i = 0; i < rewind_by; ++i)
                    if (!stage_step(s, (uint16_t)(pad ^ 0xa010))) printf("%u the wrong way: %s\n", step, stage_error(s));
                back_to(&moment, stage_machine(s));
            }
            if (digests) printf("tick %010u %04x %08x\n", step, (unsigned)pad, trace);
            if (!stage_step(s, (uint16_t)pad) || !visual_sample(v, s)) {
                fprintf(stderr, "step %u: %s\n", step, stage_error(s));
                result = 1;
                break;
            }
            const StageState *t = stage_state(s);
            if (memory) {
                actors = peak(stage_machine(s), 0x80111c98, actors);
                controllers = peak(stage_machine(s), 0x80111eac, controllers);
            }
            if (digests) trace = stage_digest(trace, t);
            int away = -1;
            if (r && randomizer_toasty(s, &away) && away == 0 && !toasty_seen++) printf("%u toasty\n", step);
            if (listed(debris, step)) {
                Machine *m = stage_machine(s);
                unsigned count = 0;
                for (Word c = word_at(m, 0x80111eac); c; c = word_at(m, c))
                    if (half_at(m, c + 0x6d8) == 0x207) ++count;
                printf("%u debris %u\n", step, count);
            }
            if (listed(states, step)) {
                printf("%u stage %d act %x x %d y %d hp %d mana %d xp %d lives %d lock %d", step, t->stage, t->player.action,
                       t->player.x, t->player.y, t->player.health, t->mana, t->xp, t->lives, t->lock);
                for (int k = 0; k < t->enemy_count; ++k)
                    printf(" [%d %d hp %d act %x y %d]", t->enemies[k].kind, t->enemies[k].x, t->enemies[k].health, t->enemies[k].action, t->enemies[k].y);
                puts("");
                if (training) {
                    const Fighters *pair = training_state(s);
                    Machine *m = stage_machine(s);
                    if (pair->lesson.behavior == PLAYER_TWO) {
                        const Fighter *f = pair->fighter+1;
                        printf("%u local %x:%x map %x flags %x face %u:%u request %u\n", step,
                            half_at(m, 0xbf2ee), half_at(m, 0xbf2ec), word_at(m, 0x291c08),
                            half_at(m, f->controller+0x6be), half_at(m, pair->fighter->actor+0x8c) >> 4 & 1,
                            half_at(m, f->actor+0x8c) >> 4 & 1, half_at(m, f->controller+0x6dc));
                    }
                    unsigned active[2] = {0}, shots[2] = {0};
                    for (unsigned j = 0; j < FIGHTER_PROCESSES; j++) {
                        const FighterBinding *b = &pair->child[j];
                        if (!b->process) continue;
                        active[b->side]++;
                        unsigned type = half_at(m, b->process + 0x6d8);
                        if (type == 0x700 || type == 0x800) shots[b->side]++;
                    }
                    printf("%u pair %u:%u shots %u:%u energy %u:%u hits %u xp %u floor %x slots", step,
                           active[0], active[1], shots[0], shots[1], t->mana,
                           half_at(m, pair->fighter[1].controller + 0x656), pair->last_hits, pair->last_xp, pair->items.occupied);
                    for (unsigned j = 0; j < 10; ++j) printf(" %d", t->slots[j]);
                    printf("\n%u room camera %d scale %u ko %u\n", step, (int32_t)word_at(m, 0x111e44) >> 8,
                           word_at(m, 0x2c1bb4), pair->since_ko);
                }
                if (r && run_state(s)) report(s, randomizer_plan(r));
            }
            if (step >= poses) told_pose(s, r ? randomizer_build(r) : NULL, character, step, pad, step == poses);
            if (step >= poses && r && randomizer_rival(r)) told_rival(s, randomizer_rival(r), rival, step);
            if (step >= changes) {
                Machine *m = stage_machine(s);
                const Word actor = word_at(m, 0x802e73dc);
                const int left = actor ? (int)(half_at(m, actor + 0x8c) >> 4 & 1) : -1;
                if (t->player.action != doing || left != facing)
                    printf("%u pad %lx act %x %s x %d vx %d mana %d\n", step, pad, t->player.action, left ? "<" : ">", t->player.x,
                           actor ? (int)word_at(m, actor + 0x18) >> 8 : 0, t->mana);
                doing = t->player.action;
                facing = left;
            }
            if (listed(shots, step)) picture(visual_present(v, 1), out, step);
        }
    }
    const LiftStats stats = lift_stats(stage_machine(s));
    if (memory) memory_report(stage_machine(s), r, actors, controllers);
    if (rewind_by || memory) printf("memory %016llx after going back every %u steps\n", digest(stage_machine(s)), rewind_by);
    printf("steps %u calls %llu unproven %llu missing %u\n", step, stats.calls, stats.leftovers, visual_present(v, 1)->misses);
    visual_close(v);
    stage_close(s);
    randomizer_close(r);
    character_close(character);
    character_close(rival);
    free(rom);
    free(other);
    forget(&moment);
    return result;
}
