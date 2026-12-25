#include "run.h"
#include "build.h"
#include "voice.h"
#include "cartridge.h"
#include "extension.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HOOKS = 19 }; /* the run's own */
struct Randomizer {
    const uint8_t *rom;
    RunOptions options;
    Plan plan;
    Image image;
    Progress run; /* where the next stage starts from */
    Extension extension;
    bool told; /* no run */
    Extras extras;
    Build build; /* of the character, if there is one */
    Rival rival; /* and whom he meets in Temple */
    Clothes clothes;
    ExtensionHook hooks[HOOKS + MOVE_HOOKS + ACT_HOOKS + RIVAL_HOOKS + 1];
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
    CONTROLLER_HEALTH = 0x654, CONTROLLER_MANA = 0x656, CONTROLLER_ARGS = 0x6f4,
    PICKUP_KIND = 0x10, KIND_WITHOUT_ROOM = 2, PICKUP_COLLECTED = 0x2c, PICKUP_AWARD = 0x18, PICKUP_SIZE = 0x30,

    START_PROCESS = 0x2830c,   /* controller_clone_alloc */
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

static const Randomizer *of(const Machine *s)
{
    return stage_extension(s)->context;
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

/* The effect of a reward. False if there is no room for it. */
static bool give(Machine *s, unsigned place, Reward reward, bool in_play)
{
    RunState *t = state(s);
    Progress *run = &t->run;
    int page = 0;
    switch (reward) {
    case EXTRA_LIFE:
        put32(s, LIVES, word_at(s, LIVES) + 1);
        ++run->lives;
        break;
    case MANA:
        if (run->sparks < SPARKS) ++run->sparks;
        if (in_play && word_at(s, PLAYER)) put16(s, word_at(s, PLAYER) + CONTROLLER_MANA, HEALTH_FULL);
        break;
    case POWER:
        if (run->powers < POWERS) ++run->powers;
        force_experience(s);
        if (in_play) {
            const Word tier = stage_call(s, VA(POWER_TIER), word_at(s, EXPERIENCE), 0, 0, 0);
            const Word note = stage_call(s, VA(START_PROCESS), 0x100, VA(POWER_NOTE), 0, 0);
            if (note) put32(s, note + 0x680, tier);
        }
        page = run->powers;
        break;
    default:
        if (reward >= FIRST_KEY) {
            /* The place is marked, and that is what holds a key. */
            show_page(s);
            prison_keys(s);
        } else if ((page = store(s, reward_info[reward].item)) < 0)
            return false;
    }
    tell(s, place, reward, page);
    return true;
}

static void find(Machine *s, unsigned place, bool in_play)
{
    const Randomizer *r = of(s);
    Progress *run = &state(s)->run;
    if (place >= r->plan.count || run_has(run, place)) return;
    run->collected[place / 8] |= (uint8_t)(1u << place % 8);
    if (give(s, place, r->plan.at[place], in_play)) return;
    run->owed[run->owed_count++] = (uint8_t)place;
    tell(s, place, r->plan.at[place], NEWS_NO_ROOM);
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
        if (reward >= FIRST_KEY || reward == POWER || reward == MANA || reward == EXTRA_LIFE)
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
        r[2] = page_with_room(run, &slot) < 0 ? SLOTS : 0;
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
        run->won = true;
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
    if (r->build.region) build_arrives(s, &r->build, address);
    if (r->rival.body.region) rival_arrives(s, &r->rival);
}

static void tale_opened(Machine *s)
{
    arrives(s, FIGHTER_FILE, 0, 0);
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
    for (unsigned i = 0; i < r->act_hooks; ++i)
        if (r->act_hook[i].pc == pc) return act_service(s, pc, &r->build.cast);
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
    t->stage = r->run.stage;
    t->carry = true;
    put16(s, START_LIVES, (Word)r->options.lives);
    put16(s, START_CONTINUES, (Word)r->options.continues);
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

static void stepped(Machine *s)
{
    dress(s);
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
    while (run->owed_count && give(s, run->owed[0], r->plan.at[run->owed[0]], false)) {
        --run->owed_count;
        memmove(run->owed, run->owed + 1, run->owed_count);
    }
}

/* ---- Opening ------------------------------------------------------------- */

Randomizer *randomizer_open(const uint8_t *rom, const RunOptions *options, const Extras *extras, char *error, size_t size)
{
    Randomizer *r = calloc(1, sizeof *r);
    const char *reason = "no memory";
    if (size) *error = 0;
    if (r) {
        r->rom = rom;
        r->told = !options;
        if (extras) r->extras = *extras;
        const Character *character = r->extras.character;
        r->clothes = character ? character->clothes : subzero_clothes;
        if (options) r->options = *options;
        reason = "no such run";
        if (!options || (options->difficulty >= 0 && options->difficulty <= 4 && options->lives >= 1 && options->lives <= 10 &&
            options->continues >= 0 && options->continues <= 5 && plan_make(&options->plan, &r->plan))) {
            r->image = image_open(rom);
            reason = "no memory";
            if (r->image.data) {
                if (options) image_plan(&r->image, &options->plan, &r->plan);
                if (character) {
                    if (!options) image_open_levels(&r->image);
                    character_build(&r->build, character, &r->image, rom);
                }
                /* Without an imported player the game has its own rival already. */
                if (character || r->extras.rival) rival_build(&r->rival, r->extras.rival, &r->image, rom);
                for (unsigned i = 0; r->rival.body.region && r->extras.everywhere && i < ENEMY_RECORDS; ++i) image_put(&r->image, enemy_records[i].record, 0x12);
                r->extras.toasty &= r->extras.donor && toasty_picture(r->extras.donor, r->toasty);
                if (r->extras.toasty) image_toasty(&r->image, rom, r->extras.donor);
                if (r->extras.donor && r->extras.voice >= 0) image_voice(&r->image, rom, r->extras.donor, r->extras.voice);
                image_outfit(&r->image, &r->extras.outfit, &r->clothes);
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
            count += r->act_hooks;
            if (r->rival.body.region) count += rival_hooks(r->hooks + count);
            if (r->extras.toasty) r->hooks[count++] = (ExtensionHook){VA(TOASTY_HOOK), 0};
            r->extension = (Extension){.context = r, .image = r->image.data, .image_size = IMAGE_SIZE, .hooks = r->hooks,
                                       .hook_count = count, .state_size = sizeof(RunState), .open = tale_opened, .service = tale_service, .loaded = arrives,
                                       .stepped = dress};
            if (!options) return r;
            r->extension = (Extension){.context = r, .image = r->image.data, .image_size = IMAGE_SIZE, .hooks = r->hooks,
                                       .hook_count = count, .state_size = sizeof(RunState),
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
    if (r->run.page > BOXES || r->run.page == KEY_PAGE) r->run.page = 1;
    return campaign_extend(r->rom, ROM_SIZE, (unsigned)stage, 0, (unsigned)r->options.difficulty, NULL, false, &r->extension);
}

Stage *randomizer_tell(Randomizer *r, unsigned difficulty, CampaignSave *save, bool resume)
{
    return r->told ? campaign_extend(r->rom, ROM_SIZE, 0, 0, difficulty, save, resume, &r->extension) : NULL;
}

const uint8_t *randomizer_image(const Randomizer *r, size_t *size)
{
    *size = IMAGE_SIZE;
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
