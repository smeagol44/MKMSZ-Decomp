#include "run.h"
#include "build.h"
#include "voice.h"
#include "cartridge.h"
#include "drawn.h"
#include "extension.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HOOKS = 19 }; /* the run's own */
struct Randomizer {
    RunObserver observe;
    void *observer;
    const uint8_t *rom;
    RunOptions options;
    Plan plan;
    Image image;
    Progress run; /* where the next stage starts from */
    Extension extension;
    bool told; /* no run */
    Extras extras;
    Regions layout;
    Build build; /* of the character, if there is one */
    Match match;
    uint32_t pictures[REWARDS];
    Rival rival; /* and whom he meets in Temple */
    Clothes clothes;
    ExtensionHook hooks[HOOKS + MOVE_HOOKS + FIGHTER_HOOKS + 2 * ACT_HOOKS + RIVAL_HOOKS + POOL_KINDS + 1];
    const ExtensionHook *act_hook; /* the character's among them */
    unsigned act_hooks;
    uint32_t toasty[TOASTY_WIDTH * TOASTY_HEIGHT];
};

/* The game's own variables and functions, by the names in the repository, as
 * offsets in its memory. */
enum {
    LIVE_ITEMS = 0xa600c,       /* g_live_inventory */
    LIVES = 0x10bcfc,           /* lives, not counting the one in play */
    CONTINUES = 0x1ae45c,       /* continues_left */
    START_LIVES = 0xa5faa, START_CONTINUES = 0xa5fac,
    EXPERIENCE = 0x11200c,      /* player_experience */
    STAGE = 0x9a910,           /* stage_id */
    SELECTOR = 0x2c18f8,        /* g_stage_selector, the checkpoint */
    AWARDS = 0x2c0d54,          /* stage_awards */
    KEY_MASK = 0xc2406,        /* usable_key_mask */
    MODE = 0x2ece18,            /* game_mode */
    SCROLL = 0xeec22, SCROLL_TARGET = 0xbf2e6,
    CURRENT = 0x2ece20,         /* g_current_controller */
    PLAYER = 0x2c1ac0,          /* g_player_controller */
    PLAYER_ACTOR = 0x2e73dc,
    CONTROLLER_HEALTH = 0x654, CONTROLLER_MANA = 0x656, CONTROLLER_ACTION = 0x6aa, CONTROLLER_REQUEST = 0x6dc,
    CONTROLLER_ARGS = 0x6f4,
    PICKUP_KIND = 0x10, KIND_WITHOUT_ROOM = 2, PICKUP_COLLECTED = 0x2c, PICKUP_AWARD = 0x18, PICKUP_SIZE = 0x30,

    START_PROCESS = 0x2830c,   /* controller_clone_alloc */
    INSTALL_ACTION = 0x32cd4,  /* install_action */
    PLAYER_PROCESS = 0x28f3c,  /* player_process */
    CHECKPOINT_NOTE = 0x62d60, /* pickup_presentation_spawn */
    POWER_NOTE = 0x62ff0,      /* show_new_power */
    POWER_TIER = 0x74fbc,      /* evaluate_power_tier */
    SOUND = 0x64c18,           /* gameplay_sfx_wrapper */

    PICKUP_MANAGER = 0x38acc, PICKUP_MANAGER_END = 0x39564,
    ITEM_COUNT = 0x741b4, FIND_FIRST = 0x75320, SELECT_NEXT = 0x75370, SELECT_PREVIOUS = 0x753e0,
    INSERT = 0x75448, REMOVE_ALL = 0x7accc, SANITIZE = 0x7ad00, DEFAULT_ITEMS = 0x7ad4c,
    ITEM_MENU = 0x73588, ITEM_MENU_END = 0x73cec, COMBINE_ROW = 0x74520,
    CONTINUE_PANEL = 0x35578, STAGE_CLEARED = 0x35fc0, SAVE_MENU = 0x798a8, ENDING_SHOWN = 0xe06c,
    MANA_RESTART = 0x5c3d8, TEMPLE_MAP = 0x2eec54, TEMPLE_MAP_TEST = 0x2eec7c,

    AMULET = 0x23, WIND_BARS = 0xf, HEALTH_FULL = 166, MENU_OPEN = 0x16, PICKED_UP = 0x3b,
    PAD_LEFT = 0x8000, PAD_RIGHT = 0x2000, PAD_BLOCK = 8, PAD_USE = 2
};
/* The address of a function, where the game expects one. */
#define VA(offset) (0x80000000u | (offset))

/* ---- The run, without a machine ----------------------------------------- */

bool run_has(const Progress *run, unsigned place)
{
    return run->collected[place / 8] >> place % 8 & 1;
}

uint32_t run_keys(const Progress *run, const Plan *plan)
{
    uint32_t keys = 0;
    if (plan->network) return run->share.keys;
    for (unsigned i = 0; i < plan->count; ++i)
        if (plan->at[i] >= FIRST_KEY && run_has(run, i)) keys |= KEY(plan->at[i]);
    return keys;
}

unsigned run_open_places(const Progress *run, const Plan *plan, int stage)
{
    const uint32_t keys = run_keys(run, plan);
    unsigned n = 0;
    for (unsigned i = 0; i < plan->count; ++i) n += places[i].stage == stage && !run_has(run, i) && !(places[i].needs & ~keys);
    return n;
}

void run_new(const RunOptions *options, Progress *run)
{
    memset(run, 0, sizeof *run);
    memset(run->box, NO_ITEM, sizeof run->box);
    /* As in the reference: two Herbs and a Potion. */
    run->box[0][0] = run->box[0][1] = (int8_t)reward_info[HERBS].item;
    run->box[0][2] = (int8_t)reward_info[POTION].item;
    run->page = 1;
    run->stage = -1;
    run->lives = (int16_t)(options->lives - 1);
    run->continues = (int16_t)options->continues;
    run->xp = options->all_powers ? 20000 : 0;
    for (unsigned i = 0; i < POWERS; ++i) run->share.order[i] = options->plan.network ? options->plan.order[i] : 0;
}

bool run_enters(const Progress *run, const Plan *plan, int stage)
{
    for (unsigned i = 0; i < WORLD_STAGES; ++i)
        if (world_stages[i].number == stage) return !plan->network || run->share.stages >> i & 1;
    return true;
}

void run_empty(Progress *run, const uint8_t *collected)
{
    for (unsigned i = 0; i < sizeof run->collected; ++i) run->collected[i] |= collected[i];
}

void run_cleared(Progress *run, uint8_t stages)
{
    run->cleared |= stages;
    run->share.won |= stages >> (WORLD_STAGES - 1) & 1; /* the last one ends with Shinnok */
}

/* The page that takes one more item, preferring the shown one. */
static int page_with_room(const Progress *run, int *slot)
{
    for (unsigned i = 0; i <= BOXES; ++i) {
        const unsigned page = i ? i : run->page;
        if (page == KEY_PAGE) continue;
        for (*slot = 0; *slot < SLOTS; ++*slot)
            if (run->box[page - 1][*slot] == NO_ITEM) return (int)page;
    }
    return -1;
}

/* A single power moves to the end of those that he has. */
static void add_power(Progress *run, unsigned power)
{
    Share *h = &run->share;
    unsigned at = 0;
    if (h->have >> power & 1) return;
    h->have |= (uint16_t)(1u << power);
    while (at < POWERS - 1u && h->order[at] != power) ++at;
    for (; at > run->powers; --at) h->order[at] = h->order[at - 1];
    h->order[run->powers++] = (uint8_t)power;
}

/* A reward's part in what the run holds. The page or number for the news, or
 * -1 without room. */
static int take_in(Progress *run, const Plan *plan, Reward reward)
{
    const int code = reward;
    int slot, page = 0;
    if (code == EXTRA_LIFE) ++run->lives;
    else if (code == MANA) run->sparks += run->sparks < SPARKS;
    else if (code == POWER) page = run->powers += run->powers < POWERS;
    else if (code < FIRST_KEY) {
        if ((page = page_with_room(run, &slot)) >= 0) run->box[page - 1][slot] = (int8_t)reward_info[code].item;
    } else if (code < REWARDS) {
        /* In other runs the place is marked, and that is what holds a key. */
        if (plan->network) run->share.keys |= KEY(code);
    } else if (code >= FOREIGN) page = 0;
    else if (code >= TRAP_ITEM) run->share.traps[code - TRAP_ITEM] += run->share.traps[code - TRAP_ITEM] < 99;
    else if (code >= STAGE_ITEM) run->share.stages |= (uint8_t)(1u << (code - STAGE_ITEM));
    else {
        add_power(run, (unsigned)code - POWER_ITEM);
        page = run->powers;
    }
    return page;
}

/* True if the item from this place is new. */
static bool deliver(Progress *run, int place)
{
    if (place < 0 || place >= PLACES_WITH_CLEARS) return true;
    const uint8_t bit = (uint8_t)(1u << place % 8);
    if (run->share.given[place / 8] & bit) return false;
    run->share.given[place / 8] |= bit;
    run->collected[place / 8] |= bit;
    return true;
}

static void owe(Progress *run, Reward reward)
{
    if (run->share.owed[reward] < 999) ++run->share.owed[reward];
}

int run_receive(Progress *run, const Plan *plan, Reward reward, int place)
{
    if (!deliver(run, place)) return -1;
    const int page = take_in(run, plan, reward);
    if (page >= 0) return page;
    owe(run, reward);
    return NEWS_NO_ROOM;
}

bool run_find(Progress *run, const Plan *plan, unsigned place)
{
    if (place >= plan->count || run_has(run, place)) return false;
    run->collected[place / 8] |= (uint8_t)(1u << place % 8);
    if (plan->network && (int)plan->at[place] < FOREIGN) run->share.given[place / 8] |= (uint8_t)(1u << place % 8);
    if (take_in(run, plan, plan->at[place]) >= 0) return true;
    if (plan->network) owe(run, plan->at[place]);
    else run->owed[run->owed_count++] = (uint8_t)place;
    return true;
}

static bool page_empty(const RunState *t, const Plan *plan, const RunOptions *o, unsigned page)
{
    if (page != KEY_PAGE) {
        for (unsigned i = 0; i < SLOTS; ++i)
            if (t->run.box[page - 1][i] != NO_ITEM) return false;
        return true;
    }
    const uint32_t keys = o->all_keys ? ALL_KEYS : run_keys(&t->run, plan);
    for (int k = FIRST_KEY; k < REWARDS; ++k)
        if (keys & KEY(k) && reward_info[k].stage == t->stage) return false;
    return !t->amulet;
}

/* ---- In the machine ----------------------------------------------------- */

enum { RESIDENT = -0xc00 }; /* from places in the image to the game's memory */

static const Randomizer *of(const Machine *s)
{
    return stage_extension(s)->context;
}

/* The progress record retains its original shape. SOUL state is local
 * to one stage, never part of a profile, clip or network message. */
typedef struct {
    RunState run;
    Fighters fighters;
    ExtraPools pools;
} ExtensionState;

Fighters *fighters(Machine *s)
{
    if (!of(s)->match.independent) return NULL;
    ExtensionState *local = stage_extra(s);
    return &local->fighters;
}

static void tale_opened(Machine *s);

const Fighters *training_state(const Stage *stage)
{
    Machine *s = (Machine *)(void *)stage;
    if (!stage || !stage_extension(s) || stage_extension(s)->open != tale_opened || !of(s)->match.training) return NULL;
    return fighters(s);
}

/* Human play supplies a logical sample. Preserve the private policy driver
 * separately for the original combat regressions. */
void training_input(Stage *stage, uint16_t pad)
{
    if (!training_state(stage)) return;
    Machine *s = stage_machine(stage);
    if (fighters(s)->lesson.behavior == PLAYER_TWO) {
        fighters(s)->second = pad;
        return;
    }
    Fighter *f = &fighters(s)->fighter[1];
    const Match *match = &of(s)->match;
    const Word now = word_at(s, 0x2e7dc0) + 1;
    f->scripted = true;
    f->previous = f->pad;
    f->pad = pad;
    f->pressed = pad & ~f->previous;
    f->pending = 0;
    if (!f->actor) return;
    if (f->pressed & 0x10) f->notes.punch = now;
    const uint16_t directions[] = {0x1000, 0x4000, 0x8000, 0x2000};
    for (unsigned i = 0; i < 4; i++) {
        if (!(f->pressed & directions[i])) continue;
        for (unsigned j = TOKENS_IN_COMMAND - 1; j; j--) {
            f->direction[j] = f->direction[j - 1];
            f->when[j] = f->when[j - 1];
        }
        f->direction[0] = (uint8_t)(6 + i);
        f->when[0] = now;
    }
    const bool left = (half_at(s, f->actor + 0x8c) & 0x10) != 0;
    const uint16_t edges[] = {0x10, 0x80, 0x40, 0x20, 4, 0xf000, 0x10};
    for (unsigned i = 0; i < match->commands; i++) {
        const CharacterCommand *k = &match->command[i];
        const uint16_t edge = k->table == TABLE_RELEASE ? (uint16_t)(f->previous & ~pad) : f->pressed;
        if (!(edge & edges[k->table] & k->mask) || (pad & k->held) != k->held) continue;
        if (k->table == TABLE_RUN && !(pad & 8)) continue;
        if (k->count && (now - f->when[k->count - 1] > (unsigned)k->window ||
                         memcmp(f->direction, left ? k->left : k->right, k->count))) continue;
        f->pending = (unsigned)k->move + 1;
        break;
    }
}

ActNotes *act_notes(Machine *s)
{
    ExtensionState *local = stage_extra(s);
    return &local->fighters.fighter[local->fighters.acting].notes;
}

void act_request(Machine *s, PoolKind kind)
{
    ExtensionState *local = stage_extra(s);
    const Randomizer *r = of(s);
    if ((r->build.region || r->match.independent) && !r->extras.original_pools) pool_request(s, &local->pools, kind);
}

static RunState *state(Machine *s)
{
    return stage_extra(s);
}

static uint32_t keys_of(Machine *s)
{
    const Randomizer *r = of(s);
    return r->options.all_keys ? ALL_KEYS : run_keys(&state(s)->run, &r->plan);
}

/* Put the shown page into the game's ten slots. */
static void show_page(Machine *s)
{
    RunState *t = state(s);
    unsigned n = 0;
    if (t->run.page) {
        for (; n < SLOTS; ++n) put32(s, LIVE_ITEMS + 4 * n, (Word)(Signed)t->run.box[t->run.page - 1][n]);
        return;
    }
    const uint32_t keys = keys_of(s);
    for (int k = FIRST_KEY; k < REWARDS; ++k)
        if (keys & KEY(k) && reward_info[k].stage == t->stage) put32(s, LIVE_ITEMS + 4 * n++, (Word)reward_info[k].item);
    if (t->amulet) put32(s, LIVE_ITEMS + 4 * n++, AMULET);
    while (n < SLOTS) put32(s, LIVE_ITEMS + 4 * n++, (Word)NO_ITEM);
}

/* The menu uses and combines items in those slots itself. */
static void keep_page(Machine *s)
{
    Progress *run = &state(s)->run;
    if (run->page)
        for (unsigned i = 0; i < SLOTS; ++i) run->box[run->page - 1][i] = (int8_t)word_at(s, LIVE_ITEMS + 4 * i);
}

static void turn_to(Machine *s, unsigned page)
{
    keep_page(s);
    state(s)->run.page = (uint8_t)page;
    show_page(s);
}

/* The next page that holds anything. */
static bool turn(Machine *s, int direction)
{
    RunState *t = state(s);
    const Randomizer *r = of(s);
    keep_page(s);
    for (int i = 1; i <= BOXES; ++i) {
        const unsigned page = (unsigned)(t->run.page + i * direction + 2 * (BOXES + 1)) % (BOXES + 1);
        if (page_empty(t, &r->plan, &r->options, page)) continue;
        turn_to(s, page);
        return true;
    }
    return false;
}

static void tell(Machine *s, unsigned place, Reward reward, int page)
{
    RunState *t = state(s);
    t->news[t->news_count++ % NEWS] = (News){t->run.steps, (uint8_t)place, (uint8_t)reward, (uint8_t)page};
}

/* An item of the game's into a page with room. */
static int store(Machine *s, int item)
{
    RunState *t = state(s);
    int slot;
    keep_page(s);
    const int page = page_with_room(&t->run, &slot);
    if (page < 0) return -1;
    t->run.box[page - 1][slot] = (int8_t)item;
    show_page(s);
    return page;
}

/* Prison's lifts ask these bits and not the items. */
static void prison_keys(Machine *s)
{
    if (state(s)->stage != 4) return;
    const uint32_t keys = keys_of(s);
    Word bits = word_at(s, AWARDS);
    for (int k = PRISON_L1; k <= PRISON_L3; ++k)
        if (keys & KEY(k)) bits |= 1u << (k - PRISON_L1);
    put32(s, AWARDS, bits);
}

static void force_experience(Machine *s)
{
    const Randomizer *r = of(s);
    Progress *run = &state(s)->run;
    if (r->options.all_powers)
        put32(s, EXPERIENCE, 20000);
    else if (r->options.plan.powers)
        put32(s, EXPERIENCE, run->powers ? (Word)power_xp[run->powers - 1] : 0);
}

/* The order of single powers, where the game asks for it. */
static void write_powers(Machine *s)
{
    const Randomizer *r = of(s);
    const uint8_t *order = state(s)->run.share.order;
    PowerWord words[POWER_WORDS];
    if (!r->plan.single) return;
    image_power_words(order, words);
    for (unsigned i = 0; i < POWER_WORDS; ++i) put32(s, words[i].at + (Word)RESIDENT, words[i].now);
    for (unsigned i = 0; i < POWERS; ++i) {
        /* The image has them turned by one place (image_plan). */
        const unsigned from = (order[i] + 1u) % POWERS;
        put32(s, (Word)(POWER_ICONS + RESIDENT) + 4 * i, image_word(&r->image, POWER_ICONS + 4 * from));
        put32(s, (Word)(POWER_HELP + RESIDENT) + 4 * i, image_word(&r->image, POWER_HELP + 4 * from));
    }
}

/* From where a reward comes: a stage that ends, the game's own call, or
 * the application between two steps. */
typedef enum { AT_THE_END, IN_A_CALL, BETWEEN } Moment;

static Word ask(Machine *s, Moment when, Word entry, Word a0, Word a1)
{
    return when == BETWEEN ? stage_call_idle(s, entry, a0, a1) : stage_call(s, entry, a0, a1, 0, 0);
}

/* The effect of a reward. The page for the news, or -1 without room. */
static int give(Machine *s, Reward reward, Moment when)
{
    const Randomizer *r = of(s);
    RunState *t = state(s);
    Progress *run = &t->run;
    keep_page(s);
    const int page = take_in(run, &r->plan, reward);
    if (page < 0) return page;
    if (reward == EXTRA_LIFE) put32(s, LIVES, word_at(s, LIVES) + 1);
    if (reward == MANA && when != AT_THE_END && word_at(s, PLAYER)) put16(s, word_at(s, PLAYER) + CONTROLLER_MANA, HEALTH_FULL);
    if (reward == POWER || (reward >= (int)POWER_ITEM && reward < (int)POWER_ITEM + POWERS)) {
        write_powers(s);
        force_experience(s);
        if (when != AT_THE_END) {
            const Word tier = ask(s, when, VA(POWER_TIER), word_at(s, EXPERIENCE), 0);
            const Word note = ask(s, when, VA(START_PROCESS), 0x100, VA(POWER_NOTE));
            if (note) put32(s, note + 0x680, tier);
        }
    }
    show_page(s);
    prison_keys(s);
    return page;
}

static void find(Machine *s, unsigned place, bool in_play)
{
    const Randomizer *r = of(s);
    Progress *run = &state(s)->run;
    if (place >= r->plan.count || run_has(run, place)) return;
    run->collected[place / 8] |= (uint8_t)(1u << place % 8);
    const Reward reward = r->plan.at[place];
    if (r->plan.network && (int)reward < FOREIGN) run->share.given[place / 8] |= (uint8_t)(1u << place % 8);
    const int page = give(s, reward, in_play ? IN_A_CALL : AT_THE_END);
    tell(s, place, reward, page < 0 ? NEWS_NO_ROOM : page);
    if (page >= 0) return;
    if (r->plan.network) owe(run, reward);
    else run->owed[run->owed_count++] = (uint8_t)place;
}

static void reach(Machine *s, unsigned selector)
{
    put16(s, SELECTOR, selector);
    stage_call(s, VA(START_PROCESS), 0x15, VA(CHECKPOINT_NOTE), 0, 0);
}

/* What the stock pickup at a place does to its stage beyond the item: a
 * checkpoint, or something that its scripts wait for. Whatever lies there
 * now, that has to happen. `from` is the checkpoint that has to be there
 * before, or -1 for any lower one. */
static void act_on_place(Machine *s, unsigned place)
{
    static const struct {
        int8_t stage, index, from, to;
    } marks[] = {{1, 3, 2, 3}, {1, 4, 4, 5}, {2, 6, 1, 2}, {2, 7, 2, 3}, {2, 8, 4, 5}, {3, 0, -1, 2}, {4, 0, -1, 7},
                 {4, 1, -1, 8}, {4, 3, -1, 11}, {5, 4, -1, 2}, {5, 9, -1, 3}, {5, 14, -1, 4}};
    const int stage = places[place].stage, index = (int)(place - world_stage(stage)->first);
    if (stage == 1 && index == 5) put8(s, 0x802f60a0, 1);
    if (stage == 2 && index == 7) put8(s, 0x802f2980, byte_at(s, 0x802f2980) + 1);
    if (stage == 3 && index == 1) put8(s, 0x802f5520, 1);
    if (stage == 3 && index == 2) put16(s, 0x802f5e22, 1);
    for (unsigned i = 0; i < sizeof marks / sizeof *marks; ++i) {
        if (marks[i].stage != stage || marks[i].index != index) continue;
        const int now = (int16_t)half_at(s, SELECTOR);
        if (marks[i].from < 0 ? now < marks[i].to : now == marks[i].from) reach(s, (unsigned)marks[i].to);
    }
}

/* The stage's pickups are about to appear. Its own reset has just marked all
 * of them as there. */
static void remember_pickups(Machine *s)
{
    RunState *t = state(s);
    const Word args = word_at(s, CURRENT) + CONTROLLER_ARGS;
    const Word count = word_at(s, args), records = word_at(s, args + 4);
    for (Word i = 0; i < count; ++i) {
        const Word record = records + PICKUP_SIZE * i;
        if (word_at(s, record + PICKUP_AWARD) != VA(AWARD_PC)) continue;
        if (run_has(&t->run, word_at(s, record + 0x14) & 0x7fff)) put32(s, record + PICKUP_COLLECTED, 1);
    }
    prison_keys(s);
}

/* Only consumables need room. The game never asks for it for a record of the
 * urns' kind, which matters after the pictures were set up only here. */
static void without_room(Machine *s)
{
    const Randomizer *r = of(s);
    const Word args = word_at(s, CURRENT) + CONTROLLER_ARGS;
    const Word count = word_at(s, args), records = word_at(s, args + 4);
    for (Word i = 0; i < count; ++i) {
        const Word record = records + PICKUP_SIZE * i, place = word_at(s, record + 0x14) & 0x7fff;
        if (word_at(s, record + PICKUP_AWARD) != VA(AWARD_PC) || place >= r->plan.count) continue;
        const Reward reward = r->plan.at[place];
        if (r->plan.network || reward >= FIRST_KEY || reward == POWER || reward == MANA || reward == EXTRA_LIFE)
            put32(s, record + PICKUP_KIND, KIND_WITHOUT_ROOM);
    }
}

static bool struck(Machine *s, Word pc), beside(Machine *s, Word pc);

static bool service(Machine *s, Word pc)
{
    if (struck(s, pc)) return false;
    RunState *t = state(s);
    Progress *run = &t->run;
    Word *r = s->cpu.r;
    int slot;
    switch (pc - 0x80000000u) {
    case AWARD_PC: {
        const Word place = r[5];
        find(s, place, true);
        act_on_place(s, place);
        stage_call(s, VA(SOUND), PICKED_UP, 0, 0x40, 0);
        return true;
    }
    case TEMPLE_AWARD_PC:
        find(s, TEMPLE_CHECK, true);
        stage_call(s, VA(SOUND), PICKED_UP, 0, 0x40, 0);
        return true;
    case PICKUP_MANAGER:
        remember_pickups(s);
        return false;
    case TEMPLE_MAP:
        /* Without the map's actor its process only runs the elevator. */
        put32(s, TEMPLE_MAP_TEST, 0x30420000u | (run_has(run, TEMPLE_CHECK) ? 0 : 0x80));
        return false;
    case ITEM_COUNT:
        /* A pickup asks whether there is room, and any page will do. */
        if (r[31] < VA(PICKUP_MANAGER) || r[31] >= VA(PICKUP_MANAGER_END)) return false;
        keep_page(s);
        /* In a multiworld somebody may wait for what lies here, so it can
         * always be taken. What has no room comes later. */
        r[2] = !of(s)->plan.network && page_with_room(run, &slot) < 0 ? SLOTS : 0;
        without_room(s);
        return true;
    case INSERT:
        if (r[4] == AMULET) {
            t->amulet = true;
            show_page(s);
            r[2] = 1;
        } else
            r[2] = store(s, (int)r[4]) >= 0;
        return true;
    case REMOVE_ALL:
        /* Wind takes its last key back when the player falls before the
         * door. Keys stay, so only the amulet goes. */
        if (r[4] == AMULET) t->amulet = false;
        show_page(s);
        return r[4] == WIND_BARS || r[4] == AMULET;
    case SANITIZE: /* at the end of a stage: all but keys and maps */
        return true;
    case DEFAULT_ITEMS:
        show_page(s);
        return true;
    case ITEM_MENU:
        t->menu_slot = t->menu_row = 0;
        if (page_empty(t, &of(s)->plan, &of(s)->options, run->page)) turn(s, 1);
        return false;
    case FIND_FIRST:
        if (r[31] >= VA(ITEM_MENU) && r[31] < VA(ITEM_MENU_END)) t->menu_slot = r[4];
        return false;
    case SELECT_NEXT:
    case SELECT_PREVIOUS:
        if (r[4] == t->menu_slot) t->menu_row = r[5];
        return false;
    case COMBINE_ROW:
        t->combining = run->steps;
        return false;
    case CONTINUE_PANEL:
        ++run->falls;
        if (run->share.doomed) {
            run->share.doomed = false;
            ++run->share.mourned;
        }
        if (!word_at(s, LIVES) && (int16_t)half_at(s, CONTINUES) <= 0) run->over = true;
        return false;
    case STAGE_CLEARED: {
        const int stage = (int)word_at(s, STAGE);
        for (unsigned i = 0; i < WORLD_STAGES; ++i)
            if (world_stages[i].number == stage) run->cleared |= (uint8_t)(1u << i);
        if (clear_place(stage) >= 0) find(s, (unsigned)clear_place(stage), false);
        t->carry = true;
        return false;
    }
    case SAVE_MENU: /* the run keeps itself */
        return true;
    case ENDING_SHOWN:
        run->won = run->share.won = true;
        run->cleared |= 1u << (WORLD_STAGES - 1);
        return false;
    case MANA_RESTART:
        /* The wait before the next point of ice: 3 more turns, or fewer. */
        r[9] = (Word)(3 - run->sparks);
        return false;
    }
    return beside(s, pc);
}

/* What belongs to a character lies in no file of the game's, so it comes to
 * its place together with the one that it takes the player's from. That also
 * clears what his moves noted. */
static void arrives(Machine *s, Word file, Word address, Word size)
{
    const Randomizer *r = of(s);
    (void)size;
    if (file != FIGHTER_FILE) return;
    fighters_open(s, &r->match);
    if (r->build.region) {
        memset(act_notes(s), 0, sizeof(ActNotes));
        build_arrives(s, &r->build, address);
    }
    if (r->rival.body.region) rival_arrives(s, &r->rival);
}

static void tale_opened(Machine *s)
{
    const Randomizer *r = of(s);
    if (!regions_copy(&s->regions, &r->layout)) machine_fail(s, "fighter regions", 0);
    fighters_open(s, &r->match);
    if (r->build.region || r->match.independent) act_code(span(s, ACT_DISPATCH, ACT_SIZE), r->match.independent);
    if (r->rival.body.region) rival_arrives(s, &r->rival);
}

static bool struck(Machine *s, Word pc)
{
    if (pc != VA(TOASTY_HOOK)) return false;
    toasty_struck(&state(s)->toasty, s);
    return true;
}

/* What there is without a run, and after it has had its say. */
static bool beside(Machine *s, Word pc)
{
    const Randomizer *r = of(s);
    if (pc == VA(ACTOR_RESET) || pc == VA(CONTROLLER_RESET)) {
        ExtensionState *local = stage_extra(s);
        local->pools.pool[pc == VA(ACTOR_RESET) ? ACTOR_POOL : CONTROLLER_POOL].linked = false;
        return false; /* let the original replace both active and free lists */
    }
    if (r->match.training && pc == VA(AWARD_PC)) {
        /* Keys share the regular inventory, never a foreign overlay callback. */
        unsigned item = s->cpu.r[5];
        if (item == EXTRA_LIFE || item == MANA)
            stage_call(s, item == MANA ? VA(0x38a58) : VA(0x38a1c), 0, 0, 0, 0);
        else if (item < REWARDS && reward_info[item].item >= 0) {
            stage_call(s, VA(INSERT), (Word)reward_info[item].item, 0, 0, 0);
            stage_call(s, VA(SOUND), PICKED_UP, 0, 0x40, 0);
        }
        return true;
    }
    if (r->match.independent) {
        const bool stock_mirror = r->match.training && r->match.start.enemy == SUB_ZERO && r->build.region;
        const bool opponent = word_at(s, CURRENT) == fighters(s)->fighter[1].controller;
        if (opponent && stock_mirror && pc == VA(0x4d4c0)) {
            /* Imported P1 and a native Sub-Zero both occupy kind 4. The
             * original combo entry must still run on Sub-Zero's stack. */
            for (unsigned i = 0; i < 2; i++)
                if (r->build.cast.combo[i] && s->cpu.r[4] == r->build.cast.combo[i])
                    s->cpu.r[4] = i ? VA(0xb10f0) : VA(0xb10b0);
        }
        if (opponent && pc == VA(0x2ba04) && r->rival.normal[RIVAL_NORMALS]) {
            for (unsigned i = stock_mirror || r->rival.body.region ? 0 : RIVAL_NORMALS; i < RIVAL_STRIKES; i++) {
                if (s->cpu.r[4] != r->rival.original[i]) continue;
                s->cpu.r[4] = r->rival.normal[i];
                break;
            }
        }
        /* Scorpion has null combo roots. Giving the encounter a package
         * must not inject those chains into a human native Scorpion. */
        if (r->rival.body.region && pc == VA(0x4d4c0) && r->match.start.hero == SCORPION &&
            word_at(s, CURRENT) == fighters(s)->fighter[0].controller) return true;
        if (fighter_service(s, pc, &r->match)) return true;
    }
    for (unsigned i = 0; i < r->act_hooks; ++i) {
        if (r->act_hook[i].pc != pc) continue;
        if (!r->match.independent) return act_service(s, pc, &r->build.cast);
        Fighters *p = fighters(s);
        const unsigned before = p->acting;
        const unsigned side = fighter_owner(s, word_at(s, CURRENT), act_kind(s, pc));
        if (side == 2) {
            s->cpu.r[31] = VA(0x28564);
            return true;
        }
        p->acting = side;
        const bool handled = act_service(s, pc, side ? &r->rival.body.cast : &r->build.cast);
        p->acting = before;
        return handled;
    }
    if (r->rival.body.region && rival_service(s, pc, &r->rival)) return true;
    return moves_service(s, pc, &r->extras.moves);
}

static bool tale_service(Machine *s, Word pc)
{
    return !struck(s, pc) && beside(s, pc);
}

static const ExtensionHook hooks[HOOKS] = {
    {VA(AWARD_PC), 0},       {VA(TEMPLE_AWARD_PC), 0}, {VA(PICKUP_MANAGER), 0}, {VA(TEMPLE_MAP), 0xa0}, {VA(ITEM_COUNT), 0},
    {VA(INSERT), 0},         {VA(REMOVE_ALL), 0},      {VA(SANITIZE), 0},       {VA(DEFAULT_ITEMS), 0}, {VA(ITEM_MENU), 0},
    {VA(FIND_FIRST), 0},     {VA(SELECT_NEXT), 0},     {VA(SELECT_PREVIOUS), 0}, {VA(COMBINE_ROW), 0},  {VA(CONTINUE_PANEL), 0},
    {VA(STAGE_CLEARED), 0},  {VA(SAVE_MENU), 0},       {VA(ENDING_SHOWN), 0},         {VA(MANA_RESTART), 0},
};

static void opened(Machine *s)
{
    const Randomizer *r = of(s);
    RunState *t = state(s);
    tale_opened(s);
    t->run = r->run;
    t->run.share.doomed = false;
    t->stage = r->run.stage;
    t->carry = true;
    put16(s, START_LIVES, (Word)r->options.lives);
    put16(s, START_CONTINUES, (Word)r->options.continues);
    if (!r->plan.network) return;
    write_powers(s);
    for (int d = 0; d < DRAWN_COUNT; ++d) {
        uint16_t colors[DRAWN_COLORS];
        const Word at = DRAWN_PALETTES + DRAWN_PALETTE_SIZE * (Word)d;
        drawn_palette((Drawn)d, colors);
        put32(s, at, DRAWN_COLORS);
        for (unsigned i = 0; i < DRAWN_COLORS; ++i) put16(s, at + 4 + 2 * i, colors[i]);
    }
}

static void started(Machine *s)
{
    const RunState *t = state(s);
    put32(s, LIVES, (Word)t->run.lives);
    put16(s, CONTINUES, (Word)t->run.continues);
    put32(s, EXPERIENCE, (Word)t->run.xp);
    force_experience(s);
    /* Temple begins with the story and the walk to the gate, unless it is
     * entered at a checkpoint. */
    if (!t->stage && !of(s)->options.story) put16(s, SELECTOR, 1);
}

static uint16_t pad(Machine *s, uint16_t now)
{
    RunState *t = state(s);
    if (t->reversed && half_at(s, MODE) != MENU_OPEN)
        now = (uint16_t)((now & ~(PAD_LEFT | PAD_RIGHT)) | (now & PAD_LEFT ? PAD_RIGHT : 0) | (now & PAD_RIGHT ? PAD_LEFT : 0));
    const uint16_t pressed = (uint16_t)(now & ~t->held);
    const bool menu = half_at(s, MODE) == MENU_OPEN;
    const StageState *seen = stage_state((const Stage *)(const void *)s);
    t->held = now;
    const int direction = pressed & PAD_RIGHT ? 1 : pressed & PAD_LEFT ? -1 : 0;
    if (menu) {
        /* Left and right belong to the list of powers on its page only. */
        const bool items = seen->inventory && !seen->power_page && t->combining + 1 < t->run.steps;
        if (items && direction && t->menu_slot && turn(s, direction)) {
            unsigned first = 0;
            while (first < SLOTS - 1 && word_at(s, LIVE_ITEMS + 4 * first) == (Word)NO_ITEM) ++first;
            put32(s, t->menu_slot, first);
            if (t->menu_row) put32(s, t->menu_row, 0);
        }
        return now;
    }
    /* In play: hold Block and Use. The stage sees neither until both are
     * released, so that the direction doesn't make Sub-Zero walk. */
    if ((now & (PAD_BLOCK | PAD_USE)) != (PAD_BLOCK | PAD_USE)) {
        t->chord = false;
        return now;
    }
    if (direction) {
        t->chord = true;
        turn(s, direction);
    }
    return (uint16_t)(now & ~(PAD_LEFT | PAD_RIGHT | (t->chord ? PAD_USE : 0)));
}

/* Which of the stage's keys fit here. The other stages set a mask near a
 * door. Fortress instead looks at where the player stands when a crystal is
 * used. */
static unsigned doors(Machine *s)
{
    if (state(s)->stage != 9) return half_at(s, KEY_MASK);
    const Word actor = word_at(s, PLAYER_ACTOR);
    if (!actor || (Signed)word_at(s, actor + 0x30) > -0x151a00) return 0;
    const Word x = word_at(s, actor + 0x2c);
    return (x - 0x9b800 <= 0x19000 ? 1 : 0) | (x - 0x3b3800 <= 0x19000 ? 2 : 0) | (x - 0x233400 <= 0x19000 ? 4 : 0);
}

/* Where a key fits, show the keys, and go back to the items afterwards. */
static void offer_keys(Machine *s)
{
    static const uint8_t bit[STAGE_KEYS] = {1, 4, 2, 1, 2, 4, 2, 1, 4, 7, 7, 7, 0, 0, 0, 7, 7, 7, 1, 2, 4};
    RunState *t = state(s);
    const unsigned mask = doors(s);
    const uint32_t keys = mask ? keys_of(s) : 0;
    bool fits = false;
    for (int k = 0; k < STAGE_KEYS; ++k)
        fits |= keys >> k & 1 && reward_info[FIRST_KEY + k].stage == t->stage && bit[k] & mask;
    if (fits && !t->keys_shown && t->run.page != KEY_PAGE) {
        t->page_before = t->run.page;
        t->keys_shown = true;
        turn_to(s, KEY_PAGE);
    } else if (!fits && t->keys_shown) {
        t->keys_shown = false;
        if (t->run.page == KEY_PAGE) turn_to(s, t->page_before);
    }
}

static void dress(Machine *s)
{
    const Randomizer *r = of(s);
    if (r->extras.toasty) toasty_step(&state(s)->toasty, s);
    if (r->extras.outfit.mode == OUTFIT_RAINBOW) outfit_step(s, &r->image, &r->clothes);
}

/* One trap at a time, half a second apart. */
static void spring_traps(Machine *s, Word player)
{
    enum { REVERSED_STEPS = 600 };
    RunState *t = state(s);
    uint8_t *traps = t->run.share.traps;
    if (t->run.steps % 15) return;
    if (traps[TRAP_REVERSED]) {
        /* Several are one long one, up to a minute. */
        if (t->reversed > 2 * REVERSED_STEPS) return;
        --traps[TRAP_REVERSED];
        t->reversed += REVERSED_STEPS;
    } else if (traps[TRAP_VITALITY]) {
        --traps[TRAP_VITALITY];
        const int left = t->run.health / 2;
        put16(s, player + CONTROLLER_HEALTH, (Word)(left > 1 ? left : 1));
    } else if (traps[TRAP_ICE]) {
        --traps[TRAP_ICE];
        put16(s, player + CONTROLLER_MANA, 0);
    }
}

static bool lives(const RunState *t, Machine *s)
{
    return t->player && t->run.health > 0 && half_at(s, MODE) != MENU_OPEN;
}

/* Without health the player's own process lets him fall where it goes on
 * after a move, but not while he only stands there. Then it begins again at
 * that place, as it does when a move ends. */
static void fall(Machine *s, Word player)
{
    enum { STANDS = 0x303, MOVE_ENDED = 1 };
    put16(s, player + CONTROLLER_HEALTH, 0);
    if (half_at(s, player + CONTROLLER_ACTION) != STANDS) return;
    put16(s, player + CONTROLLER_REQUEST, MOVE_ENDED);
    stage_call_idle(s, VA(INSTALL_ACTION), player, VA(PLAYER_PROCESS));
}

static void stepped(Machine *s)
{
    dress(s);
    if (of(s)->match.independent) fighter_step(s);
    RunState *t = state(s);
    Progress *run = &t->run;
    const Randomizer *r = of(s);
    const int stage = (int)word_at(s, STAGE);
    ++run->steps;
    if (stage >= 0 && stage != t->stage && world_stage(stage)) {
        t->stage = stage;
        t->keys_shown = false;
        if (run->page == KEY_PAGE) turn_to(s, 1);
    }
    if (world_stage(t->stage)) run->stage = (int8_t)t->stage;
    force_experience(s);
    run->xp = (int32_t)word_at(s, EXPERIENCE);
    run->lives = (int16_t)word_at(s, LIVES);
    run->continues = (int16_t)half_at(s, CONTINUES);
    keep_page(s);

    const Word player = word_at(s, PLAYER);
    if (player && player != t->player) {
        if (t->carry && r->options.keep_health && run->health > 0) put16(s, player + CONTROLLER_HEALTH, (Word)run->health);
        t->carry = false;
    }
    t->player = player;
    if (!player) return;
    /* A fall is followed by full health, whether in this stage or the next. */
    const int health = (int16_t)half_at(s, player + CONTROLLER_HEALTH);
    run->health = (int16_t)(health > 0 ? health : 0);
    if (half_at(s, MODE) == MENU_OPEN) return;
    offer_keys(s);
    int page;
    while (run->owed_count && (page = give(s, r->plan.at[run->owed[0]], AT_THE_END)) >= 0) {
        tell(s, run->owed[0], r->plan.at[run->owed[0]], page);
        --run->owed_count;
        memmove(run->owed, run->owed + 1, run->owed_count);
    }
    if (!r->plan.network) return;
    for (int i = 0; i < FIRST_KEY; ++i)
        while (run->share.owed[i] && give(s, (Reward)i, AT_THE_END) >= 0) --run->share.owed[i];
    if (t->reversed) --t->reversed;
    if (run->share.doomed) fall(s, player);
    if (!lives(t, s)) return;
    if (!run->share.doomed) spring_traps(s, player);
}

bool randomizer_ready(const Stage *stage)
{
    Machine *s = (Machine *)(uintptr_t)stage;
    return stage_extension(s) && !of(s)->told && !stage_state(stage)->ended && lives(state(s), s);
}

void randomizer_observe(Randomizer *r, RunObserver observe, void *context)
{
    r->observe = observe;
    r->observer = context;
}

static void incoming(Stage *stage, InKind kind, uint32_t value, int place, const uint8_t *checks)
{
    const Randomizer *r = of((Machine *)(void *)stage);
    if (r->observe) r->observe(r->observer, kind, value, place, checks);
}

int randomizer_receive(Stage *stage, Reward reward, int place)
{
    Machine *s = (Machine *)(void *)stage;
    Progress *run = &state(s)->run;
    incoming(stage, IN_ITEM, (uint32_t)reward, place, NULL);
    if (!deliver(run, place)) return -1;
    const int page = give(s, reward, BETWEEN);
    if (page < 0) owe(run, reward);
    s->cpu.r[6] = 0x40; /* in the middle */
    stage_call_idle(s, VA(SOUND), PICKED_UP, 0);
    return page < 0 ? NEWS_NO_ROOM : page;
}

void randomizer_received(Stage *stage, uint32_t count)
{
    incoming(stage, IN_COUNT, count, -1, NULL);
    state((Machine *)(void *)stage)->run.share.received = count;
}

void randomizer_empty(Stage *stage, const uint8_t *collected)
{
    Progress *run = &state((Machine *)(void *)stage)->run;
    for (unsigned i = 0; i < sizeof run->collected; ++i) {
        if (collected[i] & ~run->collected[i]) {
            incoming(stage, IN_CHECKS, 0, -1, collected);
            break;
        }
    }
    run_empty(run, collected);
}

void randomizer_cleared(Stage *stage, uint8_t stages)
{
    Progress *run = &state((Machine *)(void *)stage)->run;
    if ((stages & ~run->cleared) || ((stages >> (WORLD_STAGES - 1) & 1) && !run->share.won))
        incoming(stage, IN_CLEARS, stages, -1, NULL);
    run_cleared(run, stages);
}

void randomizer_kill(Stage *stage)
{
    incoming(stage, IN_DEATH, 0, -1, NULL);
    state((Machine *)(void *)stage)->run.share.doomed = true;
}

/* ---- Opening ------------------------------------------------------------- */

/* A floor slot owns one reusable manager. Re-enter only after the stock
 * manager has removed its actor, released its texture and marked collection. */
bool training_drop(Stage *stage, unsigned item)
{
    if (!training_state(stage) || item >= REWARDS || item == POWER) return false;
    Machine *s = stage_machine(stage);
    Fighters *p = fighters(s);
    RoomItems *pool = &p->items;
    unsigned i = 0;
    while (i < ROOM_ITEMS && (pool->occupied & (1u << i))) ++i;
    if (i == ROOM_ITEMS || !p->fighter[0].actor) return false;
    const Randomizer *r = of(s);
    const RewardInfo *look = reward_info + item;
    Word record = pool->records + i * PICKUP_SIZE;
    Word donor = places[world_stage(look->donor_stage)->first + look->donor_index].record;
    Word hero = p->fighter[0].actor;
    const int32_t x = (int32_t)word_at(s, hero + 0x2c);
    int offset = (32 + 16 * (int)i) * 256;
    if (half_at(s, hero + 0x8c) & 0x10) offset = -offset;
    if (x + offset < ROOM_LEFT * 256 || x + offset > room_right(p->training) * 256) offset = -offset;
    put32(s, record, (Word)(x + offset));
    put32(s, record + 4, word_at(s, p->fighter[0].controller + 0x6b4) + 0x3200);
    put32(s, record + 8, word_at(s, hero + 0x34));
    put32(s, record + 12, image_word(&r->image, places[0].record + 12));
    put32(s, record + 16, look->item < 0 ? 2 : 1);
    put32(s, record + 20, item);
    put32(s, record + 24, VA(AWARD_PC));
    put32(s, record + 28, image_word(&r->image, donor + 28));
    put32(s, record + 32, image_word(&r->image, donor + 32));
    put32(s, record + 36, r->pictures[item]);
    put32(s, record + 40, image_word(&r->image, donor + 40));
    put32(s, record + 44, 0);
    Word c = pool->manager[i];
    if (c) stage_call_idle(s, VA(INSTALL_ACTION), c, VA(PICKUP_MANAGER));
    else {
        act_request(s, CONTROLLER_POOL);
        const Word before = word_at(s, CURRENT);
        put32(s, CURRENT, p->fighter[0].controller);
        c = stage_call_idle(s, VA(START_PROCESS), 0x15, VA(PICKUP_MANAGER));
        put32(s, CURRENT, before);
        if (!c) return false;
        pool->manager[i] = c;
    }
    put32(s, c + CONTROLLER_ARGS, 1);
    put32(s, c + CONTROLLER_ARGS + 4, record);
    pool->occupied |= 1u << i;
    p->drops++;
    return true;
}

static void training_start(Machine *s)
{
    put16(s, SELECTOR, 1);
}

static void fighter_stepped(Machine *s)
{
    dress(s);
    fighter_step(s);
}

Randomizer *randomizer_open(const uint8_t *rom, const RunOptions *options, const Extras *extras, char *error, size_t size)
{
    Randomizer *r = calloc(1, sizeof *r);
    const char *reason = "no memory";
    if (size) *error = 0;
    if (r) {
        size_t image_size = IMAGE_SIZE;
        r->rom = rom;
        r->told = !options;
        if (extras) r->extras = *extras;
        const Character *character = r->extras.character;
        r->match.training = r->extras.training;
        r->match.imported_enemy = r->extras.rival != NULL;
        r->match.independent = r->extras.training || (r->extras.independent && r->extras.rival);
        r->match.start = r->extras.training ? r->extras.lesson : (Lesson){.hero = SUB_ZERO, .enemy = SCORPION, .behavior = ATTACKING};
        r->clothes = character ? character->clothes : subzero_clothes;
        if (options) r->options = *options;
        reason = "no such run";
        if (!options || (options->difficulty >= 0 && options->difficulty <= 4 && options->lives >= 1 && options->lives <= 10 &&
            options->continues >= 0 && options->continues <= 5 && plan_make(&options->plan, &r->plan))) {
            r->image = image_open(rom);
            reason = "no memory";
            if (r->image.data) {
                if (r->match.training) {
                    image_open_levels(&r->image);
                    image_training(&r->image, rom, r->pictures);
                    Region *records = region_new(&r->layout, ROOM_ITEMS * PICKUP_SIZE);
                    if (records) r->match.records = records->base;
                    else image_fail(&r->image, "Training pickups", 0);
                    const Lesson t = r->match.start;
                    const bool ledge = r->match.training == ARENA_REVISION;
                    if (options || !native_fighter(t.hero) || !native_fighter(t.hero)->human || !native_fighter(t.enemy) ||
                        (t.behavior == PLAYER_TWO && !native_fighter(t.enemy)->human) ||
                        (character && t.hero != SUB_ZERO) || (r->extras.rival && t.enemy != SCORPION) ||
                        (t.hero != SUB_ZERO && !native_build(&r->match.body[0], &r->layout, &r->image, t.hero,
                                                             r->match.training >= TRAINING_V4, ledge)) ||
                        (!r->extras.rival && !native_build(&r->match.body[1], &r->layout, &r->image, t.enemy, t.behavior == PLAYER_TWO, ledge)))
                        image_fail(&r->image, "Training roster", t.hero);
                }
                if (r->match.start.behavior == PLAYER_TWO && r->match.start.enemy == SUB_ZERO) {
                    r->match.input[0] = VA(0xb1028);
                    r->match.input[1] = VA(0xb0f0c);
                    r->match.input[3] = VA(0xb0f98);
                    r->match.input[4] = VA(0xb0f68);
                    /* The stock kind-4 directional handlers are null.
                     * The unused double-tap turn tables break commands
                     * which end in two back inputs. Preserve the pilot. */
                    if (r->match.training == TRAINING_V5) {
                        r->match.input[8] = VA(0xb0ff8);
                        r->match.input[9] = VA(0xb0fc8);
                    }
                }
                if (options) image_plan(&r->image, &options->plan, &r->plan);
                if (character) {
                    if (!options) image_open_levels(&r->image);
                    if (r->match.training && !r->extras.rival) {
                        /* Preserve the shared finisher and any stock kind 4
                         * geometry before applying P1's custom strike boxes. */
                        const unsigned first = r->match.start.enemy == SUB_ZERO ? 0 : RIVAL_NORMALS;
                        Region *normal = region_new(&r->layout, RIVAL_STRIKES * 16);
                        if (!normal) image_fail(&r->image, "Training strikes", 0);
                        for (unsigned i = first; normal && i < RIVAL_STRIKES; i++) {
                            const Word at = i == RIVAL_NORMALS ? VA(KNOCKBACK_RECORD) :
                                            image_word(&r->image, 0xaf484 + 0xc00 + 4 * i);
                            r->rival.original[i] = at;
                            r->rival.normal[i] = normal->base + i * 16;
                            memcpy(normal->bytes + i * 16, rom + (at - 0x7ffff400u), 16);
                        }
                    }
                    character_build(&r->build, &r->layout, character, &r->image, rom);
                }
                if (r->match.training > TRAINING_V5 && r->match.start.behavior == PLAYER_TWO) {
                    const Lesson t = r->match.start;
                    const bool ledge = r->match.training == ARENA_REVISION;
                    for (unsigned back = 0; back < 2; ++back) {
                        const Word table = back ? 0xa04e4 : 0xa046c;
                        r->match.walk[0][back] = image_word(&r->image, table + 4u * t.hero);
                        r->match.walk[1][back] = r->extras.rival || t.enemy == SUB_ZERO ?
                            character_walk(r->extras.rival, back) : image_word(&r->image, table + 4u * t.enemy);
                    }
                }
                /* Without an imported player the game has its own rival already. */
                if (!*r->image.error && ((character && !r->match.training) || r->extras.rival)) {
                    if (r->match.independent && r->extras.rival) {
                        const bool human = r->match.start.behavior == PLAYER_TWO;
                        if (rival_fighter(&r->rival, &r->layout, r->extras.rival, &r->image, rom, human)) {
                            if (human) {
                                const Cast *cast = &r->rival.body.cast;
                                r->match.input[0] = cast->attacks[TABLE_HIGH_PUNCH];
                                r->match.input[1] = cast->attacks[TABLE_LOW_PUNCH];
                                r->match.input[3] = cast->attacks[TABLE_HIGH_KICK];
                                r->match.input[4] = cast->attacks[TABLE_LOW_KICK];
                                r->match.input[5] = cast->run_table;
                                for (unsigned k = 6; k < 10; ++k) r->match.input[k] = cast->stick_table;
                                r->match.release = cast->release_table;
                            }
                            rival_bind(&r->rival, &r->image);
                            r->match.commands = r->extras.rival->commands;
                            memcpy(r->match.command, r->extras.rival->command, sizeof r->match.command);
                        } else image_fail(&r->image, "Cannot allocate opponent", 0);
                    } else if (rival_build(&r->rival, &r->layout, r->extras.rival, rom)) rival_bind(&r->rival, &r->image);
                    else image_fail(&r->image, "Cannot allocate rival data", 0);
                }
                for (unsigned i = 0; r->rival.body.region && r->extras.everywhere && i < ENEMY_RECORDS; ++i) image_put(&r->image, enemy_records[i].record, 0x12);
                r->extras.toasty &= r->extras.donor && toasty_picture(r->extras.donor, r->toasty);
                if (r->extras.toasty) image_toasty(&r->image, rom, r->extras.donor);
                if (r->extras.donor && r->extras.voice >= 0) image_voice(&r->image, rom, r->extras.donor, r->extras.voice);
                image_outfit(&r->image, &r->extras.outfit, &r->clothes);
                if (r->match.independent && r->extras.rival && !*r->image.error)
                    image_size = rival_sounds(&r->rival.body, r->extras.rival, &r->image);
                r->extras.donor = NULL;
                r->extras.character = r->extras.rival = NULL;
                reason = r->image.error;
            }
        }
        if (!*reason) {
            const unsigned first = options ? HOOKS : 0;
            memcpy(r->hooks, hooks, first * sizeof *hooks);
            unsigned count = first + moves_hooks(&r->extras.moves, r->hooks + first);
            r->act_hook = r->hooks + count;
            r->act_hooks = character ? act_hooks(&r->build.cast, r->hooks + count) : 0;
            if (r->match.independent) {
                ExtensionHook more[ACT_HOOKS];
                const unsigned n = act_hooks(&r->rival.body.cast, more);
                for (unsigned i = 0; i < n; i++) {
                    unsigned j = 0;
                    while (j < r->act_hooks && r->act_hook[j].pc != more[i].pc) ++j;
                    if (j == r->act_hooks) r->hooks[count + r->act_hooks++] = more[i];
                }
            }
            count += r->act_hooks;
            if (r->match.training) r->hooks[count++] = (ExtensionHook){VA(AWARD_PC), 0};
            if (r->match.independent) count += fighter_hooks(r->hooks + count, &r->match);
            if ((character || r->match.independent) && !r->extras.original_pools) {
                r->hooks[count++] = (ExtensionHook){VA(ACTOR_RESET), 0};
                r->hooks[count++] = (ExtensionHook){VA(CONTROLLER_RESET), 0};
            }
            if (r->rival.body.region) count += rival_hooks(r->hooks + count);
            if (r->extras.toasty) r->hooks[count++] = (ExtensionHook){VA(TOASTY_HOOK), 0};
            r->extension = (Extension){.context = r, .image = r->image.data, .image_size = image_size, .hooks = r->hooks,
                                       .sound_module = image_size > IMAGE_SIZE ? IMAGE_SIZE : 0,
                                       .hook_count = count, .state_size = sizeof(ExtensionState), .open = tale_opened, .started = r->match.training ? training_start : NULL, .service = tale_service, .loaded = arrives,
                                       .pad = r->match.training ? fighter_pad : NULL,
                                       .stepped = r->match.independent ? fighter_stepped : dress};
            if (!options) return r;
            r->extension = (Extension){.context = r, .image = r->image.data, .image_size = image_size, .hooks = r->hooks,
                                       .sound_module = image_size > IMAGE_SIZE ? IMAGE_SIZE : 0,
                                       .hook_count = count, .state_size = sizeof(ExtensionState),
                                       .open = opened, .started = started, .service = service, .loaded = arrives,
                                       .pad = pad, .stepped = stepped};
            return r;
        }
    }
    snprintf(error, size, "%s", reason);
    randomizer_close(r);
    return NULL;
}

const Build *randomizer_build(const Randomizer *r)
{
    return &r->build;
}

const Build *randomizer_rival(const Randomizer *r)
{
    return r->rival.body.region ? &r->rival.body : NULL;
}

void randomizer_close(Randomizer *r)
{
    if (!r) return;
    free(r->image.data);
    build_free(&r->build);
    rival_free(&r->rival);
    regions_clear(&r->layout);
    free(r);
}

const Plan *randomizer_plan(const Randomizer *r)
{
    return &r->plan;
}

Stage *randomizer_play(Randomizer *r, const Progress *run, int stage)
{
    r->run = *run;
    r->run.stage = (int8_t)stage;
    r->run.over = r->run.won = false;
    /* Left at the question whether to continue: that is a yes. */
    if (!r->run.lives && r->run.falls && !r->run.health && r->run.continues > 0) {
        r->run.lives = (int16_t)(r->options.lives - 1);
        --r->run.continues;
    }
    /* In a multiworld others wait for this player, so it never ends for good. */
    if (r->plan.network && run->over) {
        r->run.lives = (int16_t)(r->options.lives - 1);
        r->run.continues = (int16_t)r->options.continues;
        r->run.health = 0;
    }
    if (r->run.page > BOXES || r->run.page == KEY_PAGE) r->run.page = 1;
    return campaign_extend(r->rom, ROM_SIZE, (unsigned)stage, 0, (unsigned)r->options.difficulty, NULL, false, &r->extension);
}

Stage *randomizer_tell(Randomizer *r, unsigned difficulty, CampaignSave *save, bool resume)
{
    return randomizer_tell_at(r, 0, 0, difficulty, save, resume);
}

Stage *randomizer_tell_at(Randomizer *r, unsigned stage, unsigned retry, unsigned difficulty, CampaignSave *save, bool resume)
{
    return r->told ? campaign_extend(r->rom, ROM_SIZE, stage, retry, difficulty, save, resume, &r->extension) : NULL;
}

const uint8_t *randomizer_image(const Randomizer *r, size_t *size)
{
    *size = r->extension.image_size;
    return r->image.data;
}

const uint32_t *randomizer_toasty(const Stage *stage, int *away)
{
    Machine *s = (Machine *)(uintptr_t)stage;
    if (!stage_extension(s) || !of(s)->extras.toasty) return NULL;
    *away = toasty_away(&state(s)->toasty);
    return of(s)->toasty;
}

const RunState *run_state(const Stage *stage)
{
    Machine *s = (Machine *)(uintptr_t)stage;
    return stage_extension(s) && !of(s)->told ? stage_extra(s) : NULL;
}

bool run_lies(const Stage *stage, unsigned place)
{
    Machine *s = (Machine *)(uintptr_t)stage;
    const WorldStage *w = world_stage(places[place].stage);
    const Word record = 0x2ece30 + places[place].record - w->overlay_rom;
    return s->bank == w->overlay && !word_at(s, record + PICKUP_COLLECTED);
}
