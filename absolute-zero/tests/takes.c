/* Private driver: a character's moves one by one under equal conditions, told
 * step by step, for tools/trilogy/compare.py. Never run with media in CI.
 *   BYWARD_THREADS=off takes ROM PACKAGE < TAKES
 * A line of TAKES is NAME DISTANCE open|guard STEPS:PAD,... [PLACES] with PAD as in
 * campaign_pad. The enemy stands DISTANCE dots ahead of the player and does nothing by
 * himself until he is hit. Every take begins from the same moment. PLACES moves him while
 * nobody has touched him, as for a jump: X,Y;X,Y;... in dots from the player's place, one a step.
 *
 * For each take come a line "take NAME" and one line for each step:
 *   STEP me X Y ACTION PICTURE FACING ICE foe X Y ACTION STATE HEALTH FACING ground G
 *        [shot X Y PICTURE]... [effect X Y N]... [strike X,Y,W,H REACTION DAMAGE RESULT]...
 *        [sound N]... [hurt N]
 * Places are in dots, seen from where the player stood at first. */
#include "build.h"
#include "cartridge.h"
#include "character.h"
#include "extension.h"
#include "run.h"
#include "sound.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { WAIT = 200, WALK = 344, SETTLE = 6, STEPS_MOST = 400, ENEMIES = 4 };
enum { PLAYER_ACTOR = 0x802e73dc, PLAYER = 0x802c1ac0, CONTROLLERS = 0x80111eac, ACTORS = 0x80111c98, CURRENT = 0x802ece20 };
enum { STRIKE = 0x8002ba04, DAMAGE = 0x8002e1fc };
enum { C_HEALTH = 0x654, C_ICE = 0x656, C_ACTION = 0x6aa, C_AIRBORNE = 0x6b2, C_GROUND = 0x6b4, C_STATE = 0x6be, C_CLASS = 0x6d8, C_SLEEP = 0x6da, C_ACTOR = 0x6e0, C_CURSOR = 0x6e4 };
enum { A_GRAVITY = 0x10, A_XSPEED = 0x14, A_YSPEED = 0x18, A_X = 0x2c, A_Y = 0x30, A_Z = 0x34, A_DRAWN = 0x38, A_CLASS = 0x72, A_FRAME = 0x74, A_FLAGS = 0x8c, A_FILE = 0x98, A_PATH = 0xdc };
enum { LEFT = 0x10, REACTS = 4, SHOT = 0x700, EFFECT = 0x15, BLOCKS = 0x700 };

static const Extension *under;
static char events[4096];
static bool telling;
static Word guards; /* the process of an enemy who blocks */

static void tell(const char *format, int value)
{
    const size_t used = strlen(events);
    snprintf(events + used, sizeof events - used, format, value);
}
/* What the package calls a sound and a picture of a move, or the game's own number. */
static const Character *who;
static const Build *build;
static void tell_name(const char *what, const char *name, Word number)
{
    const size_t used = strlen(events);
    if (name) snprintf(events + used, sizeof events - used, " %s %s", what, name);
    else snprintf(events + used, sizeof events - used, " %s %x", what, number);
}
static void hear(void *context, const Sound *sound)
{
    (void)context;
    if (!telling || sound->kind != SOUND_PLAY) return;
    const char *name = NULL;
    for (unsigned i = 0; build && who && i < build->cast.sounds; ++i)
        for (unsigned k = 0; k < build->cast.sound[i].count && !who->sound[i].any_count; ++k)
            if (build->cast.sound[i].event[k] == sound->event) name = who->sound[i].name;
    for (int i = 0; build && who && !name && i < VOICES_OF_PLAYER; ++i)
        if (who->voice[i] >= 0 && character_voice(i) == sound->event) name = who->sound[who->voice[i]].name;
    tell_name("sound", name, sound->event);
}
static const char *drawn_in(Machine *s, Word script, const RowList *rows, Word file, Word frame)
{
    for (int i = 0; script && i < rows->count; ++i)
        for (int k = 0; k < who->row[rows->first + i].steps; ++k, script += 4)
            if (word_at(s, script) == frame || file + word_at(s, script) == frame) return who->picture[who->row[rows->first + i].picture].name;
    return NULL;
}
static const char *picture_of(Machine *s, Word file, Word frame)
{
    const char *name = NULL;
    if (!build || !who) return NULL;
    for (unsigned i = 0; !name && i < build->cast.arts; ++i) {
        name = drawn_in(s, build->cast.art[i].flight, &who->art[i].flight, file, frame);
        if (!name) name = drawn_in(s, build->cast.art[i].impact, &who->art[i].impact, file, frame);
        if (!name) name = drawn_in(s, build->cast.art[i].away, &who->art[i].away, file, frame);
        for (int k = 0; !name && k < ART_DIRECTIONS; ++k) name = drawn_in(s, build->cast.art[i].direction[k], &who->art[i].direction[k], file, frame);
    }
    for (unsigned i = 0; !name && i < build->cast.effects; ++i) name = drawn_in(s, build->cast.effect[i].script, &who->effect[i].frames, file, frame);
    return name;
}

static bool service(Machine *s, Word pc)
{
    if (telling && pc == STRIKE) {
        if (guards) put16(s, guards + C_ACTION, BLOCKS);
        const Word r = s->cpu.r[4];
        const size_t used = strlen(events);
        static Word last;
        static int width;
        const bool piece = r == last && r >= 0x80000000u && (int16_t)half_at(s, r + 4) < width; /* of the same box once more */
        if (!piece && r >= 0x80000000u) last = r, width = (int16_t)half_at(s, r + 4);
        if (r >= 0x80000000u && !piece)
            snprintf(events + used, sizeof events - used, " strike %d,%d,%d,%d %x %x %s", (int16_t)half_at(s, r), (int16_t)half_at(s, r + 2), (int16_t)half_at(s, r + 4),
                     (int16_t)half_at(s, r + 6), half_at(s, r + 8), half_at(s, r + 10), half_at(s, word_at(s, CURRENT) + C_CLASS) == 1 ? "him" : half_at(s, word_at(s, CURRENT) + C_CLASS) == SHOT ? "shot" : "enemy");
    } else if (telling && pc == DAMAGE)
        tell(" hurt %d", half_at(s, s->cpu.r[5]));
    return under->service && under->service(s, pc);
}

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

typedef struct {
    Registers cpu;
    Word bank;
    bool side;
    uint8_t *ram, *hooks, *state;
} Moment;

static void keep(Moment *m, const Machine *s)
{
    m->ram = malloc(RAM_SIZE);
    m->hooks = malloc(sizeof s->hooks);
    m->state = malloc(s->state_size);
    if (!m->ram || !m->hooks || !m->state) exit(1);
    m->cpu = s->cpu;
    m->bank = s->bank;
    m->side = s->side;
    memcpy(m->ram, s->ram, RAM_SIZE);
    memcpy(m->hooks, s->hooks, sizeof s->hooks);
    memcpy(m->state, s->state, s->state_size);
}
static void back_to(const Moment *m, Machine *s)
{
    s->cpu = m->cpu;
    s->bank = m->bank;
    s->side = m->side;
    memcpy(s->ram, m->ram, RAM_SIZE);
    memcpy(s->hooks, m->hooks, sizeof s->hooks);
    memcpy(s->state, m->state, s->state_size);
}

/* The nearest enemy's process. */
static Word enemy_of(Machine *s)
{
    Word best = 0;
    int32_t nearest = INT32_MAX;
    const Word me = word_at(s, PLAYER_ACTOR);
    for (Word node = word_at(s, CONTROLLERS); node; node = word_at(s, node)) {
        const unsigned class = half_at(s, node + C_CLASS);
        const Word a = word_at(s, node + C_ACTOR);
        if (class < 2 || class > ENEMIES || !a || !half_at(s, node + C_HEALTH)) continue;
        int32_t d = (int32_t)word_at(s, a + A_X) - (int32_t)word_at(s, me + A_X);
        if (d < 0) d = -d;
        if (d >= nearest) continue;
        nearest = d;
        best = node;
    }
    return best;
}

/* One dot is half of what the game's units have in their whole part. */
static double dots(int32_t units, int32_t from)
{
    return (units - from) / 512.0;
}

int main(int argc, char **argv)
{
    char reason[SOUL_REASON], error[96], line[8192];
    if (argc != 3) return 2;
    uint8_t *rom = load(argv[1], ROM_SIZE);
    Character *character = strcmp(argv[2], "-") ? character_open(argv[2], reason) : NULL;
    if (!character && strcmp(argv[2], "-")) return fprintf(stderr, "%s\n", reason), 1;
    RunOptions o = {.plan = {.powers = true, .required = REQUIRED_STOCK}, .difficulty = 2, .lives = 5, .continues = 3, .keep_health = true, .all_powers = true};
    const Extras x = {.outfit = {0, 60}, .character = character, .voice = -1};
    Progress run;
    seed_from_text("abc", o.plan.seed);
    Randomizer *r = randomizer_open(rom, &o, &x, error, sizeof error);
    if (!r) return fprintf(stderr, "%s\n", error), 1;
    run_new(&o, &run);
    Stage *first = randomizer_play(r, &run, 0);
    if (!first || *stage_error(first)) return fprintf(stderr, "open: %s\n", stage_error(first)), 1;
    under = stage_extension(stage_machine(first));
    static ExtensionHook hooks[256];
    Extension mine = *under;
    memcpy(hooks, under->hooks, under->hook_count * sizeof *hooks);
    for (unsigned i = 0; i < 2; ++i) hooks[mine.hook_count++] = (ExtensionHook){i ? DAMAGE : STRIKE, 0};
    mine.hooks = hooks;
    mine.service = service;
    stage_close(first);
    Stage *stage = campaign_extend(rom, ROM_SIZE, 0, 0, 2, NULL, false, &mine);
    if (!stage || *stage_error(stage)) return fprintf(stderr, "open: %s\n", stage_error(stage)), 1;
    Machine *s = stage_machine(stage);
    /* Everybody goes there at the pace of the game's own fighter, so that all find the same scene. */
    enum { PACES = (int)0x8009f87c, PACE = 0x00032ecc };
    const Word pace = word_at(s, (Word)PACES);
    for (int i = 0; i < WAIT + WALK + SETTLE; ++i) {
        if (i == WAIT) put32(s, (Word)PACES, PACE);
        if (!stage_step(stage, i >= WAIT && i < WAIT + WALK ? 0x2000 : 0)) return fprintf(stderr, "%s\n", stage_error(stage)), 1;
    }
    put32(s, (Word)PACES, pace);
    stage_listen(stage, hear, NULL);
    Moment moment;
    keep(&moment, s);
    build = randomizer_build(r);
    who = character;
    while (fgets(line, sizeof line, stdin)) {
        char name[80], how[16], *tape = line;
        int distance, used;
        if (sscanf(line, "%79s %d %15s %n", name, &distance, how, &used) != 3) continue;
        tape += used;
        back_to(&moment, s);
        const Word me = word_at(s, PLAYER_ACTOR), foe = enemy_of(s), on = foe ? word_at(s, foe + C_ACTOR) : 0;
        if (!on) return fprintf(stderr, "nobody is there\n"), 1;
        const Word c = word_at(s, PLAYER);
        const int32_t x0 = (int32_t)word_at(s, me + A_X), y0 = (int32_t)word_at(s, me + A_Y);
        put32(s, on + A_X, (Word)(x0 + distance * 512));
        put32(s, on + A_Z, word_at(s, me + A_Z));
        put32(s, on + A_Y, word_at(s, foe + C_GROUND));
        put16(s, on + A_FLAGS, half_at(s, on + A_FLAGS) | LEFT);
        for (Word i = 0; i < 12; i += 4) put32(s, on + A_DRAWN + i, word_at(s, on + A_X + i));
        put16(s, c + C_ICE, 0xa6);
        put16(s, foe + C_HEALTH, 200);
        /* The others stay away. */
        for (Word node = word_at(s, CONTROLLERS); node; node = word_at(s, node))
            if (half_at(s, node + C_CLASS) >= 2 && half_at(s, node + C_CLASS) <= ENEMIES && node != foe && word_at(s, node + C_ACTOR))
                put32(s, word_at(s, node + C_ACTOR) + A_X, (Word)(x0 + 900 * 512));
        printf("take %s\n", name);
        const char *places = strchr(tape, ' ');
        bool struck = false;
        int32_t stands = (int32_t)word_at(s, on + A_X);
        for (int step = 0; *tape && step < STEPS_MOST;) {
            unsigned steps, pad;
            if (sscanf(tape, "%u:%x%n", &steps, &pad, &used) != 2) break;
            tape += used;
            if (*tape == ',') ++tape;
            while (steps-- && step < STEPS_MOST) {
                const bool here = enemy_of(s) == foe;
                if (here && half_at(s, foe + C_STATE) & REACTS) struck = true;
                else if (struck && here && half_at(s, foe + C_ACTION) && half_at(s, foe + C_ACTION) < 0x500) {
                    struck = false; /* he has got over it, and waits again, whatever he was about to do */
                    stands = (int32_t)word_at(s, on + A_X);
                }
                guards = here && !struck && !strcmp(how, "guard") ? foe : 0;
                if (here && !struck) {
                    put16(s, foe + C_SLEEP, 100);
                    put32(s, on + A_XSPEED, 0);
                    put32(s, on + A_YSPEED, 0);
                    put32(s, on + A_GRAVITY, 0);
                    /* He had begun to walk, but he can only be pushed. */
                    if ((int32_t)word_at(s, on + A_X) < stands) put32(s, on + A_X, (Word)stands);
                    else stands = (int32_t)word_at(s, on + A_X);
                    double x, y;
                    if (places && sscanf(places, " %lf,%lf%n", &x, &y, &used) == 2) {
                        places += used + (places[used] == ';');
                        stands = x0 + (int32_t)(x * 512);
                        put32(s, on + A_X, (Word)stands);
                        put32(s, on + A_Y, word_at(s, foe + C_GROUND) + (Word)(int32_t)(y * 512));
                        put16(s, foe + C_AIRBORNE, y < -4);
                    }
                }
                *events = 0;
                telling = true;
                if (!stage_step(stage, (uint16_t)pad)) return fprintf(stderr, "step %d: %s\n", step, stage_error(stage)), 1;
                telling = false;
                if (guards && enemy_of(s) == foe && half_at(s, foe + C_ACTION) == BLOCKS && !(half_at(s, foe + C_STATE) & REACTS)) put16(s, foe + C_ACTION, 0x303);
                const int n = build ? build_shows(s, build, me) : SHOWS_THE_GAMES;
                printf("%d me %.2f %.2f %x %s %c %d", step++, dots((int32_t)word_at(s, me + A_X), x0), dots((int32_t)word_at(s, me + A_Y), y0), half_at(s, c + C_ACTION),
                       n >= 0 && character ? character->sprite[n].name : n == SHOWS_NOTHING ? "nothing" : n == SHOWS_AN_EFFECT ? "effect" : "game",
                       half_at(s, me + A_FLAGS) & LEFT ? 'L' : 'R', half_at(s, c + C_ICE));
                printf(" foe %.2f %.2f %x %x %d %c ground %.2f", dots((int32_t)word_at(s, on + A_X), x0), dots((int32_t)word_at(s, on + A_Y), y0), half_at(s, foe + C_ACTION),
                       half_at(s, foe + C_STATE), (int16_t)half_at(s, foe + C_HEALTH), half_at(s, on + A_FLAGS) & LEFT ? 'L' : 'R', dots((int32_t)word_at(s, c + C_GROUND), y0));
                for (Word a = word_at(s, ACTORS); a; a = word_at(s, a)) {
                    const int class = half_at(s, a + A_CLASS);
                    const char *picture = a == me || a == on ? NULL : picture_of(s, word_at(s, a + A_FILE), word_at(s, a + A_FRAME));
                    if (class != SHOT && class != EFFECT && !picture) continue;
                    printf(" %s %.2f %.2f", class == SHOT ? "shot" : class == EFFECT ? "effect" : "trail", dots((int32_t)word_at(s, a + A_X), x0), dots((int32_t)word_at(s, a + A_Y), y0));
                    if (picture) printf(" %s", picture);
                    else printf(" %x", word_at(s, a + A_FRAME) & 0xffffff);
                }
                puts(events);
            }
        }
    }
    stage_close(stage);
    randomizer_close(r);
    character_close(character);
    free(rom);
    return 0;
}
