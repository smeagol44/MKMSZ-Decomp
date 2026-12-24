/* Media-free stack, scheduler and ownership regression. With a local image
 * argument, additionally run one repeated solo input tape and three seeded
 * mixed-input sequences against both real animation banks. */
#include "cartridge.h"
#include "scheduler.h"
#include "route.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { STEPS = 20000 };
typedef struct {
    FighterMedia *media;
    unsigned tick, limit, rounds, digest, seed, random, buttons;
    unsigned acquired, released, uploads, spawns, removed, waits, dispatches, damage;
    unsigned hits, blocks;
    int line;
} Run;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "encounter check at %d\n", __LINE__); return 1; } } while (0)
#define EXPECT(x) do { if (!(x)) { r->line = __LINE__; return false; } } while (0)

static void report(void *context, uint32_t address, const char *name, unsigned calls)
{
    Run *r = context;
    (void)name;
    switch (address) {
    case 0x8001C528: r->acquired = calls; break;
    case 0x8001C64C: r->released = calls; break;
    case 0x8001C6D0: r->uploads = calls; break;
    case 0x800245A4: r->spawns = calls; break;
    case 0x80024B00: r->removed = calls; break;
    case 0x80028610: r->dispatches = calls; break;
    case 0x80028794: r->waits = calls; break;
    case 0x8002E1FC: r->damage = calls; break;
    }
}

static unsigned controls(Run *r, unsigned n)
{
    if (!r->seed) return n < 70 ? KEY_BLOCK : 0;
    if (r->seed == 1) return route_at(n % ROUTE_TICKS);
    static const unsigned dirs[] = {0,0,0,KEY_RIGHT,KEY_DOWN,KEY_LEFT,KEY_UP,KEY_RIGHT|KEY_UP,
        KEY_LEFT|KEY_UP,KEY_DOWN|KEY_LEFT,KEY_DOWN|KEY_RIGHT,KEY_RUN|KEY_RIGHT,KEY_RUN|KEY_LEFT};
    static const unsigned buttons[] = {0,0,0,0,KEY_HP,KEY_LP,KEY_HK,KEY_LK,KEY_BLOCK,
                                      KEY_TURN,KEY_HP|KEY_LP,KEY_HK|KEY_TURN};
    if (n % (r->random % 6 + 1)) return r->buttons;
    r->random = r->random*1664525u + 1013904223u;
    return dirs[(r->random>>16)%13] | buttons[(r->random>>8)%12];
}

static bool observe(void *context, const PlayerPose *p, PlayerInput *next)
{
    Run *r = context;
    EXPECT(p->tick == r->tick++);
    EXPECT(p->references == 4 && p->processes == 2);
    EXPECT(p->hp[0] <= ROUND_HP && p->hp[1] <= ROUND_HP);
    EXPECT(p->retirements == 2*(p->round-1));
    if (p->round != r->rounds) {
        EXPECT(p->round == r->rounds + 1);
        EXPECT(p->hp[0] == ROUND_HP && p->hp[1] == ROUND_HP);
        EXPECT(!p->impact[0] && !p->impact[1]);
        r->rounds = p->round;
    }
    if (r->seed) {
        static uint32_t pixels[MAX_SIDE*MAX_SIDE];
        const OpponentPose *q = &p->opponent;
        EXPECT(media_frame(r->media, p->image, p->width, p->height, pixels));
        EXPECT(media_frame(r->media->opponent, q->image, q->width, q->height, pixels));
    }
    r->hits = p->hits[0] + p->hits[1];
    r->blocks = p->guards[0] + p->guards[1];
    r->digest = p->digest;
    if (p->tick == r->limit) return false;
    next->buttons = (uint16_t)controls(r, p->tick);
    next->pressed = next->buttons & ~r->buttons;
    r->buttons = next->buttons;
    return true;
}

static Coroutine *open_stack(void (*entry)(void *), void *arg)
{
    return coroutine_open(512 << 10, entry, arg);
}

static int run(FighterMedia *m, unsigned seed, unsigned *digest, StrikeProbe probe)
{
    Run r = {.media = m, .seed = seed, .random = seed, .limit = seed ? STEPS : 750};
    const char *error = observe_encounter(m, open_stack, observe, report, &r, probe);
    if (error || r.line) {
        fprintf(stderr,"tick %u line %d %s\n",r.tick,r.line,error ? error : "pose");
        return 1;
    }
    CHECK(r.tick == r.limit+1 && r.dispatches == r.tick && r.waits > r.tick);
    CHECK(r.rounds >= 2 && r.spawns == r.rounds*2 && r.spawns == r.removed);
    CHECK(r.uploads == 2 && r.acquired == r.spawns+2 && r.released == r.acquired);
    CHECK(r.damage == r.hits + r.blocks && r.hits && r.blocks);
    CHECK(!controller_count && !palette_refs() && !m->bound_colors && !m->opponent->bound_colors);
    if (!probe) printf("seed=%u ticks=%u rounds=%u hits=%u guards=%u digest=%08x\n",
           seed,r.limit,r.rounds,r.hits,r.blocks,r.digest);
    if (*digest) CHECK(*digest == r.digest);
    *digest = r.digest;
    return 0;
}

static bool fixture(FighterMedia *m)
{
    m->size = 0x600;
    m->words = calloc(1, m->size);
    if (!m->words) return false;
    m->floor_min = -700;
    m->floor_max = 700;
    m->idle_rate = 4;
    m->forward = (Locomotion){3,12000};
    for (int i = 0; i < 8; ++i) m->moves[i] = 0x80033384;
    for (int i = 0; i < 4; ++i) m->near_actions[i] = 0x80006B7C;
    m->records[0] = (Strike){84,0,84,65,0,0x3201,1,0};
    m->maps[4][2] = 11;
    uint32_t *w = m->words;
    for (int i = 0; i < 65; ++i) w[i] = 0x200;
    /* Two finite phases. Idle and approach have their own loop. */
    w[0] = w[1] = 0x300;
    for (int i = 0; i < 6; ++i) w[0x300/4+i] = 0x400;
    w[0x318/4] = 1; w[0x31c/4] = 0x300;
    w[0x200/4] = w[0x204/4] = w[0x20c/4] = w[0x210/4] = 0x400;
    w[0x400/4] = 0x408; w[0x408/4] = 0x500; w[0x40c/4] = 0x300050;
    w[0x410/4] = 0x18fffc;
    return true;
}

static int starts;
static Coroutine *fail_second(void (*entry)(void *), void *arg)
{
    return ++starts == 2 ? NULL : open_stack(entry, arg);
}

/* Numeric records go directly to contacts.py in the private test only.
 * Sample the transforms at the strike call, before either actor resumes. */
static void contact(unsigned tick, int attack, const Controller *source,
                    const Controller *target, u16 hp, u16 result)
{
    printf("%u %u %u %u %u %u", tick, source->type, (unsigned)attack, hp, result, target->health);
    const Controller *pair[] = {source, target};
    for (int i = 0; i < 2; ++i) {
        const Controller *c = pair[i];
        const Actor *a = c->actor;
        printf(" %d %d %u %u %u %u %d %d %u %u %d %u", a->x, a->y, a->render, a->flags,
               a->width, a->height, a->bounds->dx, a->bounds->dy, c->action,
               c->trait_flags, c->floor_y, *c->input);
    }
    putchar('\n');
}

static bool tape(void *context, const PlayerPose *p, PlayerInput *next)
{
    (void)context;
    if (p->tick == 4*ROUTE_TICKS) return false;
    next->buttons = p->tick < ROUTE_TICKS ? duel_at(p->tick) : route_at(p->tick % ROUTE_TICKS);
    next->pressed = next->buttons & ~p->buttons;
    return true;
}

int main(int argc, char **argv)
{
    FighterMedia m = {0};
    if (argc == 2 || (argc == 3 && !strcmp(argv[2], "--contacts"))) {
        FILE *file = fopen(argv[1], "rb");
        uint8_t *rom = malloc(ROM_SIZE);
        CHECK(file && rom && fread(rom,1,ROM_SIZE,file) == ROM_SIZE && fgetc(file) == EOF);
        fclose(file);
        CHECK(media_open(&m, rom, ROM_SIZE));
        free(rom);
        if (argc == 3) CHECK(!observe_encounter(&m, open_stack, tape, NULL, NULL, contact));
        unsigned seeds[] = {1,2,3,1234};
        for (int i = 0; i < 4; ++i) {
            unsigned digest = 0;
            CHECK(!run(&m, seeds[i], &digest, argc == 3 ? contact : NULL));
        }
    } else {
        m.opponent = calloc(1,sizeof(*m.opponent));
        CHECK(m.opponent && fixture(&m) && fixture(m.opponent));
        Run r = {0};
        const char *err = observe_encounter(&m, fail_second, observe, NULL, &r, NULL);
        CHECK(err && !strcmp(err,"stack allocation") && !r.tick && !controller_count && !palette_refs());
        unsigned digest = 0;
        CHECK(!run(&m, 0, &digest, NULL) && !run(&m, 0, &digest, NULL));
    }
    media_close(&m);
    return 0;
}
