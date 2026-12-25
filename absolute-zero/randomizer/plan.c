#include "plan.h"
#include "catalog.h"
#include <byward/sha256.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* The order of the stock game, with the experience for each. */
const char *const power_names[POWERS] = {"Ice Blast",   "Slide",       "Directional Ice",   "Air Ice Blast", "Ice Clone",
                                         "Ice Shatter", "Super Slide", "Freeze on Contact", "Polar Blast"};
const int power_xp[POWERS] = {85, 258, 834, 1410, 2323, 3315, 4503, 5911, 7354};
enum { ICE_BLAST = 0, DIRECTIONAL = 2, AIR_ICE = 3, SHATTER = 5, STOCK_GATE = 5100, ATTEMPTS = 1000 };

const EnemyRecord enemy_records[ENEMY_RECORDS] = {
    /* Temple */
    {0xb396c, 0, 0x01, false}, {0xb3998, 0, 0x01, false}, {0xb39c0, 0, 0x01, false}, {0xb39e4, 0, 0x02, false},
    {0xb3a10, 0, 0x02, false}, {0xb3a38, 0, 0x02, false}, {0xb3a5c, 0, 0x02, false}, {0xb3a80, 0, 0x02, false},
    {0xb3aa8, 0, 0x12, true},
    /* Wind */
    {0xb3d04, 1, 0x03, false}, {0xb3d2c, 1, 0x03, false}, {0xb3d54, 1, 0x03, false}, {0xb3d7c, 1, 0x03, false},
    {0xb3da4, 1, 0x03, false}, {0xb3dcc, 1, 0x03, false}, {0xb3df4, 1, 0x03, false}, {0xb3e1c, 1, 0x03, false},
    {0xb3e44, 1, 0x03, false}, {0xb3e6c, 1, 0x03, false}, {0xb3e9c, 1, 0x03, false}, {0xb3ec4, 1, 0x03, false},
    {0xb3ef8, 1, 0x03, false}, {0xb3f20, 1, 0x03, false}, {0xb3f48, 1, 0x03, false}, {0xb3f70, 1, 0x03, false},
    {0xb3f98, 1, 0x03, false},
    /* Water */
    {0xb3bb4, 2, 0x1a, false}, {0xb3bd8, 2, 0x1a, false}, {0xb3bfc, 2, 0x05, false}, {0xb3c20, 2, 0x1a, false},
    {0xb3c44, 2, 0x05, false}, {0xb3c68, 2, 0x1a, false}, {0xb3c8c, 2, 0x05, false}, {0xb3cb0, 2, 0x1a, false},
    {0xb3cd4, 2, 0x05, false},
    /* Earth */
    {0xb3ac8, 3, 0x00, false}, {0xb3ae4, 3, 0x00, false}, {0xb3b00, 3, 0x00, false}, {0xb3b1c, 3, 0x00, false},
    {0xb3b38, 3, 0x00, false}, {0xb3b54, 3, 0x00, false}, {0xb3b70, 3, 0x00, false}, {0xb3b8c, 3, 0x00, false},
    /* Prison */
    {0xb4240, 4, 0x15, false}, {0xb4260, 4, 0x15, false}, {0xb4280, 4, 0x15, false}, {0xb42a0, 4, 0x15, false},
    {0xb42c0, 4, 0x15, false}, {0xb42e0, 4, 0x15, false}, {0xb4300, 4, 0x0e, false}, {0xb4320, 4, 0x0e, false},
    {0xb4340, 4, 0x15, false}, {0xb4360, 4, 0x15, false}, {0xb4380, 4, 0x11, true}, {0xb43a0, 4, 0x16, false},
    {0xb43bc, 4, 0x16, false}, {0xb43d8, 4, 0x16, false}, {0xb43f4, 4, 0x14, false}, {0xb4410, 4, 0x16, false},
    {0xb442c, 4, 0x14, false}, {0xb4448, 4, 0x14, false}, {0xb4464, 4, 0x16, false}, {0xb4480, 4, 0x16, false},
    /* Fire */
    {0xb44a8, 5, 0x0a, false}, {0xb44cc, 5, 0x09, false}, {0xb44f0, 5, 0x0a, false}, {0xb4514, 5, 0x09, false},
    {0xb4538, 5, 0x0a, false}, {0xb4564, 5, 0x09, false}, {0xb4590, 5, 0x09, false}, {0xb45b4, 5, 0x0a, false},
    {0xb45d8, 5, 0x09, false}, {0xb45fc, 5, 0x0a, false}, {0xb4620, 5, 0x0a, false}, {0xb4644, 5, 0x0a, false},
    /* Bridge */
    {0xb4698, 8, 0x14, false}, {0xb46c0, 8, 0x14, false}, {0xb46e8, 8, 0x14, false}, {0xb4710, 8, 0x17, false},
    {0xb4738, 8, 0x14, false}, {0xb4760, 8, 0x17, false}, {0xb4788, 8, 0x14, false}, {0xb47b0, 8, 0x17, false},
    {0xb47d8, 8, 0x14, false}, {0xb4800, 8, 0x17, false}, {0xb4828, 8, 0x17, false}, {0xb4850, 8, 0x14, false},
    {0xb4878, 8, 0x17, false},
    /* Fortress */
    {0xb3fd0, 9, 0x0d, true}, {0xb3ffc, 9, 0x13, true}, {0xb4028, 9, 0x1c, true}, {0xb4054, 9, 0x0e, false},
    {0xb4078, 9, 0x0e, false}, {0xb409c, 9, 0x0e, false}, {0xb40c0, 9, 0x0e, false}, {0xb40e4, 9, 0x0e, false},
    {0xb4108, 9, 0x0e, false}, {0xb4134, 9, 0x0f, false}, {0xb4158, 9, 0x0f, false}, {0xb417c, 9, 0x0f, false},
    {0xb41a0, 9, 0x0f, false}, {0xb41c4, 9, 0x0f, false}, {0xb41e8, 9, 0x0f, false}, {0xb420c, 9, 0x0f, false},
};

/* ---- Draws: the first eight bytes of a digest over a named domain ------ */


static void add32(Sha *s, uint32_t n)
{
    const uint8_t b[4] = {(uint8_t)(n >> 24), (uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n};
    sha_add(s, b, 4);
}

static uint64_t first(Sha *s)
{
    uint8_t digest[32];
    uint64_t n = 0;
    sha_end(s, digest);
    for (int i = 0; i < 8; ++i) n = n << 8 | digest[i];
    return n;
}

static void add_text(Sha *s, const char *text, size_t size)
{
    sha_add(s, (const uint8_t *)text, (uint32_t)size);
}

static unsigned required_by_seed(const char *seed)
{
    static const char domain[] = "MKMSZR:REQUIRED-POWERS:V1";
    Sha s;
    sha_init(&s);
    add_text(&s, domain, sizeof domain);
    add_text(&s, seed, SEED_LENGTH);
    return (unsigned)(first(&s) % 10);
}

/* Breaking ice needs something that freezes first. */
static bool usable(const uint8_t *order)
{
    unsigned at[POWERS];
    for (unsigned i = 0; i < POWERS; ++i) at[order[i]] = i;
    return at[SHATTER] > at[ICE_BLAST] || at[SHATTER] > at[DIRECTIONAL] || at[SHATTER] > at[AIR_ICE];
}

static bool order_powers(const char *seed, uint8_t *order)
{
    /* The separators are a backslash and a digit there, not a zero byte. */
    static const char domain[] = "MKMSZR:POWER-ORDER:V1\\0", separator[] = "\\0";
    for (uint32_t attempt = 0; attempt < ATTEMPTS; ++attempt) {
        for (unsigned i = 0; i < POWERS; ++i) order[i] = (uint8_t)i;
        for (unsigned i = POWERS - 1; i; --i) {
            Sha s;
            sha_init(&s);
            add_text(&s, domain, sizeof domain - 1);
            add_text(&s, seed, SEED_LENGTH);
            add_text(&s, separator, 2);
            add32(&s, attempt);
            add32(&s, POWERS - 1 - i);
            const unsigned j = (unsigned)(first(&s) % (i + 1));
            const uint8_t swap = order[i];
            order[i] = order[j];
            order[j] = swap;
        }
        if (usable(order)) return true;
    }
    return false;
}

/* ---- Enemies ------------------------------------------------------------
 * Which kinds a stage can hold is a matter of memory and of what its scripts
 * load. The Randomizer established these groups one by one in the running
 * game, so a stage draws one of them and then who stands where. */

typedef struct {
    uint8_t type, count;
} Kind;
typedef struct {
    const char *key;
    uint8_t stage, groups;
    bool offered; /* one that is drawn but refused, to keep the draws equal */
    uint8_t water;
    Kind kinds[4][2]; /* one group, or one per part of the stage */
} Roster;
static const Roster rosters[] = {
    {"temple-native", 0, 1, true, 0, {{{0x01, 3}, {0x02, 5}}}},
    {"wind-native", 1, 1, true, 0, {{{0x03, 17}}}},
    {"water-native", 2, 1, true, WATER_STOCK, {{{0x05, 4}, {0x1a, 5}}}},
    {"water-hulk", 2, 1, true, WATER_HULK, {{{0x09, 9}}}},
    {"water-fast", 2, 1, true, WATER_FAST, {{{0x0a, 9}}}},
    {"water-pris15", 2, 1, true, WATER_15, {{{0x15, 9}}}},
    {"water-pris16", 2, 1, true, WATER_16, {{{0x16, 9}}}},
    {"water-pris17", 2, 1, true, WATER_17, {{{0x17, 9}}}},
    {"water-pris14-16", 2, 1, true, WATER_14_16, {{{0x14, 5}, {0x16, 4}}}},
    {"earth-native", 3, 1, true, 0, {{{0x00, 8}}}},
    {"prison-native", 4, 4, true, 0, {{{0x15, 6}}, {{0x0e, 2}}, {{0x15, 2}}, {{0x14, 3}, {0x16, 6}}}},
    {"prison-fast-phase", 4, 4, true, 0, {{{0x0a, 6}}, {{0x0e, 2}}, {{0x0a, 2}}, {{0x14, 3}, {0x16, 6}}}},
    {"fire-native", 5, 1, true, 0, {{{0x09, 5}, {0x0a, 7}}}},
    {"fire-monk2-proof", 5, 1, false, 0, {{{0x09, 5}, {0x01, 7}}}},
    {"bridge-native", 8, 1, true, 0, {{{0x14, 7}, {0x17, 6}}}},
    {"fortress-native", 9, 1, true, 0, {{{0x0e, 6}, {0x0f, 7}}}},
};
enum { ROSTERS = sizeof rosters / sizeof *rosters };

static uint64_t enemy_draw(const char *seed, uint8_t stage, uint32_t attempt, uint32_t counter, const char *label,
                           const char *key, int group)
{
    static const char domain[] = "MKMSZR:ENEMIES:RESOURCE-PLANNER:V1";
    Sha s;
    sha_init(&s);
    add_text(&s, domain, sizeof domain);
    add_text(&s, seed, SEED_LENGTH + 1);
    sha_add(&s, &stage, 1);
    add32(&s, attempt);
    add32(&s, counter);
    add_text(&s, label, strlen(label));
    if (key) {
        add_text(&s, "", 1);
        add_text(&s, key, strlen(key));
    }
    if (group >= 0) {
        const uint8_t index[2] = {0, (uint8_t)group};
        add_text(&s, "\0group", 7);
        sha_add(&s, index, 2);
    }
    return first(&s);
}

static bool place_enemies(const char *seed, const WorldStage *stage, Plan *plan)
{
    const Roster *mine = rosters;
    unsigned choices = 0;
    while (mine->stage != stage->number) ++mine;
    while (mine + choices < rosters + ROSTERS && mine[choices].stage == stage->number) ++choices;
    const uint8_t number = (uint8_t)stage->number;
    for (uint32_t attempt = 0; attempt < ATTEMPTS; ++attempt) {
        const Roster *roster = mine + enemy_draw(seed, number, attempt, 0, "profile", NULL, -1) % choices;
        if (!roster->offered) continue;
        uint8_t types[32];
        unsigned total = 0;
        for (unsigned g = 0; g < roster->groups; ++g) {
            uint8_t *list = types + total;
            unsigned n = 0;
            for (unsigned k = 0; k < 2; ++k)
                for (unsigned i = 0; i < roster->kinds[g][k].count; ++i) list[n++] = roster->kinds[g][k].type;
            for (unsigned i = n - 1; i; --i) {
                const unsigned j = (unsigned)(enemy_draw(seed, number, attempt, n - 1 - i, "types", roster->key,
                                                         roster->groups > 1 ? (int)g : -1) % (i + 1));
                const uint8_t swap = list[i];
                list[i] = list[j];
                list[j] = swap;
            }
            total += n;
        }
        unsigned next = 0;
        for (unsigned i = 0; i < ENEMY_RECORDS; ++i)
            if (enemy_records[i].stage == number && !enemy_records[i].fixed) plan->enemy[i] = types[next++];
        if (number == 2) plan->water = (WaterEnemies)roster->water;
        if (number == 4) plan->fast_prison = roster->kinds[0][0].type == 0x0a;
        return next == total;
    }
    return false;
}

/* ---- The run ------------------------------------------------------------ */

static int tiers_for(int xp)
{
    int tier = 0;
    while (tier < POWERS && (tier ? power_xp[tier - 1] : 0) < xp) ++tier;
    return tier;
}

static bool place_all_enemies(const PlanOptions *o, Plan *plan)
{
    for (unsigned i = 0; i < ENEMY_RECORDS; ++i) plan->enemy[i] = enemy_records[i].stock;
    for (unsigned i = 0; o->enemies && i < WORLD_STAGES; ++i)
        if (!place_enemies(o->seed, &world_stages[i], plan)) return false;
    return true;
}

/* All from the options. Only the enemies come from the seed. */
static bool plan_network(const PlanOptions *o, Plan *plan)
{
    unsigned seen = 0;
    plan->powers = o->powers;
    plan->network = true;
    plan->single = o->single;
    plan->count = PLACES_WITH_CLEARS;
    if (o->required < 0 || o->required > POWERS) return false;
    plan->required_powers = o->required;
    plan->required_xp = o->required ? power_xp[o->required - 1] : 0;
    for (unsigned i = 0; i < plan->count; ++i) {
        if (!reward_known(o->at[i])) return false;
        plan->at[i] = (Reward)o->at[i];
    }
    for (unsigned i = 0; i < POWERS; ++i) {
        if (o->order[i] >= POWERS || seen >> o->order[i] & 1) return false;
        seen |= 1u << o->order[i];
        plan->order[i] = o->order[i];
    }
    return place_all_enemies(o, plan);
}

bool plan_make(const PlanOptions *o, Plan *plan)
{
    memset(plan, 0, sizeof *plan);
    if (o->network) return plan_network(o, plan);
    plan->powers = o->powers;
    plan->count = o->clears ? PLACES_WITH_CLEARS : PLACES;
    if (o->required == REQUIRED_STOCK) {
        plan->required_powers = -1;
        plan->required_xp = STOCK_GATE;
    } else {
        plan->required_powers = o->required == REQUIRED_BY_SEED ? (int)required_by_seed(o->seed) : o->required;
        if (plan->required_powers < 0 || plan->required_powers > POWERS) return false;
        plan->required_xp = plan->required_powers ? power_xp[plan->required_powers - 1] : 0;
    }

    /* The pool is what the stock game holds, and Herbs for the clears. */
    Catalog catalog = {.count = (uint16_t)plan->count};
    unsigned powers = o->powers ? POWERS : 0;
    Reward pool[PLACES_WITH_CLEARS];
    for (unsigned i = 0; i < plan->count; ++i) {
        pool[i] = places[i].stock;
        if (pool[i] == HERBS && powers) {
            pool[i] = POWER;
            --powers;
        }
        catalog.requires_tokens[i] = places[i].needs;
        catalog.items[i] = (Item){.id = (uint16_t)pool[i], .grants = pool[i] >= FIRST_KEY ? KEY(pool[i]) : 0, .power = pool[i] == POWER};
    }
    /* Experience is earned everywhere, so the solver counts only pickups. */
    const Policy policy = {.required_tokens = o->beatable ? ALL_KEYS : 0,
                           .required_powers = (uint8_t)(!o->powers ? 0
                                                        : plan->required_powers < 0 ? tiers_for(STOCK_GATE)
                                                                                    : plan->required_powers),
                           .all = !o->beatable,
                           .powers_as_pickups = o->powers};
    Placement placement;
    if (!generate(&catalog, policy, o->seed, 10000, &placement)) return false;
    for (unsigned i = 0; i < plan->count; ++i) plan->at[i] = pool[placement.index[i]];
    memcpy(plan->sphere, placement.result.sphere, plan->count);
    plan->spheres = placement.result.passes;
    plan->attempt = placement.attempt;

    for (unsigned i = 0; i < POWERS; ++i) plan->order[i] = (uint8_t)i;
    if (o->shuffle_powers && !order_powers(o->seed, plan->order)) return false;
    return place_all_enemies(o, plan);
}

void seed_from_text(const char *text, char seed[SEED_LENGTH + 1])
{
    unsigned n = 0;
    while (isxdigit((unsigned char)text[n])) ++n;
    if (n == SEED_LENGTH && !text[n]) {
        for (unsigned i = 0; i < SEED_LENGTH; ++i) seed[i] = (char)toupper((unsigned char)text[i]);
    } else {
        Sha s;
        uint8_t digest[32];
        sha_init(&s);
        add_text(&s, text, strlen(text));
        sha_end(&s, digest);
        for (unsigned i = 0; i < SEED_LENGTH / 2; ++i) snprintf(seed + 2 * i, 3, "%02X", digest[i]);
    }
    seed[SEED_LENGTH] = 0;
}

typedef struct {
    char *text;
    unsigned size, used;
} Out;

static void say(Out *out, const char *format, ...)
{
    va_list list;
    va_start(list, format);
    const int n = vsnprintf(out->used < out->size ? out->text + out->used : NULL,
                            out->used < out->size ? out->size - out->used : 0, format, list);
    va_end(list);
    if (n > 0) out->used += (unsigned)n;
}

unsigned plan_describe(const PlanOptions *o, const Plan *plan, char *text, unsigned size)
{
    Out out = {text, size, 0};
    char name[40];
    say(&out, "Seed %s\n%u checks, %u steps\n", o->seed, plan->count, plan->spheres);
    if (plan->required_powers >= 0)
        say(&out, "The end asks for %d powers\n", plan->required_powers);
    else
        say(&out, "The end asks for the stock experience\n");
    if (o->shuffle_powers) {
        say(&out, "\nPowers\n");
        for (unsigned i = 0; i < POWERS; ++i) say(&out, "  %u  %s\n", i + 1, power_names[plan->order[i]]);
    }
    for (unsigned s = 1; s <= plan->spheres; ++s) {
        say(&out, "\nStep %u\n", s);
        for (unsigned i = 0; i < plan->count; ++i) {
            if (plan->sphere[i] != s) continue;
            place_name(i, name, sizeof name);
            say(&out, "  %-18s %s\n", name, reward_info[plan->at[i]].name);
        }
    }
    bool title = false;
    for (unsigned i = 0; i < plan->count; ++i) {
        if (plan->sphere[i]) continue;
        if (!title) say(&out, "\nOut of reach\n");
        title = true;
        place_name(i, name, sizeof name);
        say(&out, "  %-18s %s\n", name, reward_info[plan->at[i]].name);
    }
    return out.used;
}
