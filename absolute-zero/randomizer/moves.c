#include "moves.h"

/* The game's variables and functions, by the names in the repository, as
 * offsets in its memory. After the MKMSZ-Randomizer's control options, whose
 * places and rules these are. */
#define VA(offset) (0x80000000u | (offset))
enum {
    INPUT = 0xbf2ee,       /* the player's buttons */
    CURRENT = 0x2ece20,    /* g_current_controller */
    PLAYER = 0x2c1ac0,     /* g_player_controller */
    INPUT_MAP = 0x2e7dfc,  /* which attacks the buttons mean now */
    MAP_STANDING = 0x9f9e8, MAP_JUMP = 0x9fa00, MAP_SOMERSAULT = 0x9f9a0,
    /* In a controller. */
    C_INPUT = 0x638, C_ACTION = 0x6aa, C_ROPE = 0x6b0, C_ACTOR = 0x6e0, C_WALK = 0x6fc, C_BACKWARD = 0x704,
    ACTOR_FLAGS = 0x8c, FACES_LEFT = 0x10,

    TURN = 1, USE = 2, RUN = 4, BLOCK = 8, HIGH_PUNCH = 0x10, LOW_PUNCH = 0x80, KICKS = 0x60, LOW_KICK = 0x40,
    UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, LEFT = 0x8000, SIDEWAYS = LEFT | RIGHT, YES = 0x8000, NO = 0x4000,

    /* Turning. */
    WALK_CHOICE = 0x293b0, BACKWARD_WALK = 0x294e4, HELD_FACING = 0x4a6e8, FLIP = 0x3188c,
    /* A pressed button: its event, what the player will do, and the special
     * move that its history has led to. */
    BUTTON_EVENT = 0x155c0, EVENT_ACTION = 0x15754, EVENT_NO_ACTION = 0x15768, EVENT_SPECIAL = 0x1585c, EVENT_FRAME = 52,
    FROM_HIGH_PUNCH = 0x14b40, FROM_LOW_PUNCH = 0x14b98, FROM_HIGH_KICK = 0x14c48, FROM_LOW_KICK = 0x14ca0,
    COMBO_EVENT = 0x4d7ac,
    /* Blocking, and the low punch out of it. */
    PHASE_LOOP = 0x310b8, PHASE_END = 0x310e8, PHASE_FRAME = 32, BLOCK_STARTED = 0x32870, BLOCK_FRAME = 16,
    FROM_BLOCK = 0x29c30, BLOCK_LOOP = 0x29c48, PUNCH = 0x2a0b4, BLOCKING = 0x700,
    /* Jumping. */
    STANDING = 0x291dc, JUMP = 0x2983c, JUMP_DIRECTION = 0x2b1f8, LEDGE_LOOP = 0x2ae6c, ON_LEDGE = 0x30f,
    /* Running. */
    RUN_TEST = 0x2eafc, RUN_LOOP_END = 0x29778, WALK_AGAIN = 0x293a8,

    INSTALL = 0x49d14, MATCH = 0x49e60, RELEASE = 0x32af8, POWER_TIER = 0x74fbc,
    SLIDE = 0x3cfac, SUPER_SLIDE = 0x5a5c0, SPECIAL_LOCK = 0xbf308, EXPERIENCE = 0x11200c, CLOCK = 0x2c0ce8, SLID_AT = 0x2e7230,
    C_HEALTH = 0x654, C_MANA = 0x656
};

unsigned moves_hooks(const Moves *m, ExtensionHook *hooks)
{
    const struct {
        Word pc;
        bool wanted;
    } all[] = {{WALK_CHOICE, m->turn},
               {BACKWARD_WALK, m->turn},
               {BUTTON_EVENT, m->attack || m->specials},
               {EVENT_ACTION, m->turn || m->attack || m->specials || m->jump},
               {EVENT_SPECIAL, m->specials},
               {COMBO_EVENT, m->attack},
               {PHASE_LOOP, m->attack || m->specials},
               {BLOCK_STARTED, m->attack || m->specials},
               {BLOCK_LOOP, m->attack || m->specials},
               {STANDING, m->jump},
               {JUMP_DIRECTION, m->jump},
               {LEDGE_LOOP, m->jump},
               {RUN_TEST, m->run},
               {RUN_LOOP_END, m->run}};
    unsigned n = 0;
    for (unsigned i = 0; i < sizeof all / sizeof *all; ++i)
        if (all[i].wanted) hooks[n++] = (ExtensionHook){VA(all[i].pc), 0};
    return n;
}

/* Go on at another instruction of the same function. Its own return address
 * lies in its frame by then. */
static bool go(Machine *s, Word to)
{
    s->cpu.r[31] = VA(to);
    return true;
}

static bool players(Machine *s)
{
    const Word player = word_at(s, PLAYER);
    return player && word_at(s, CURRENT) == player;
}

/* Bosses and the like can hold the player's facing towards them. */
static bool held_facing(Machine *s)
{
    return (stage_call(s, VA(HELD_FACING), 0, 0, 0, 0) & 0xffff) == YES;
}

static bool in_the_air(Machine *s)
{
    const Word map = word_at(s, INPUT_MAP);
    return map == VA(MAP_JUMP) || map == VA(MAP_SOMERSAULT);
}

/* High punch as the one attack button: 0 high punch, 1 low punch, 3 high
 * kick, which is the roundhouse when walking back, 4 low kick or sweep. */
static Word attack_event(Machine *s, const Moves *m)
{
    const Word input = half_at(s, INPUT);
    if (input & BLOCK) return 1;
    if (!m->attack) return 0;
    if (in_the_air(s)) return input & DOWN ? 3 : 0;
    if (word_at(s, INPUT_MAP) != VA(MAP_STANDING) || !(input & SIDEWAYS)) return 0;
    if (!word_at(s, word_at(s, PLAYER) + C_BACKWARD)) return 0;
    return input & RUN ? 3 : 4;
}

typedef enum { ICE_BLAST, ICE_CLONE, ICE_UP, ICE_DOWN, SPINE, POLAR, FREEZE } Special;

/* Start one as the game does when its buttons were pressed in order: if its
 * own test says yes, which knows about powers, ice and the surroundings. */
static void special(Machine *s, Special which)
{
    static const struct {
        Word test, process, selector;
    } specials[] = {[ICE_BLAST] = {0x4a304, 0x49c34, 1}, [ICE_CLONE] = {0x4a22c, 0x3cf8c, 1}, [ICE_UP] = {0x4a434, 0x49c84, 0},
                    [ICE_DOWN] = {0x4a4a4, 0x49cb0, 0},  [SPINE] = {0x4a514, 0x49be8, 0},     [POLAR] = {0x4a684, 0x4bd28, 0},
                    [FREEZE] = {0x5a9ac, 0x5a7b4, 0}};
    if ((stage_call(s, VA(specials[which].test), 0, 0, 0, 0) & 0xffff) != YES) return;
    stage_call(s, VA(INSTALL), specials[which].selector, VA(specials[which].process), 0, 0);
}

/* special_try_slide and special_try_super_slide without their buttons, which
 * both of them test too. */
static void slide(Machine *s, bool super)
{
    const Word player = word_at(s, PLAYER), action = half_at(s, player + C_ACTION);
    if ((int32_t)stage_call(s, VA(POWER_TIER), word_at(s, EXPERIENCE), 0, 0, 0) < (super ? 7 : 2)) return;
    if (action == (super ? 0x215 : 0x210) || action == 0x1e || action == 0x1f || action == ON_LEDGE) return;
    if (half_at(s, SPECIAL_LOCK) == 1 || (int32_t)(word_at(s, CLOCK) - word_at(s, SLID_AT)) < 0x40) return;
    if (super ? half_at(s, player + C_MANA) < 0x60 : !half_at(s, player + C_HEALTH)) return;
    stage_call(s, VA(RELEASE), word_at(s, CURRENT), 0, 0, 0);
    stage_call(s, VA(INSTALL), 0, VA(super ? SUPER_SLIDE : SLIDE), 0, 0);
}

static void choose_special(Machine *s)
{
    const Word player = word_at(s, PLAYER), input = half_at(s, INPUT);
    if (!player || !(input & LOW_PUNCH)) return;
    if ((input & (RUN | BLOCK)) == (RUN | BLOCK)) {
        special(s, SPINE);
        return;
    }
    const bool chord = (input & (LOW_KICK | BLOCK)) == (LOW_KICK | BLOCK) || (input & (HIGH_PUNCH | BLOCK)) == (HIGH_PUNCH | BLOCK);
    if (chord && input & SIDEWAYS && word_at(s, player + C_BACKWARD)) return;
    /* The classic motions for the blast and the clone end in the same button
     * and still count. */
    static const Word classic[] = {0xb0f38, 0xb0f0c};
    for (unsigned i = 0; i < 2; ++i)
        if ((stage_call(s, VA(MATCH), LOW_PUNCH, LOW_PUNCH, VA(classic[i] + 0x10), 0) & 0xffff) == YES) return;

    const bool left = half_at(s, word_at(s, player + C_ACTOR) + ACTOR_FLAGS) & FACES_LEFT;
    const bool aside = input & SIDEWAYS, forward = input & RIGHT ? !left : left;
    if (half_at(s, player + C_ACTION) == ON_LEDGE && !(input & USE) && input & BLOCK && aside && forward) special(s, ICE_UP);
    else if (in_the_air(s)) special(s, aside && !forward ? ICE_CLONE : ICE_BLAST);
    else if (input & USE) special(s, FREEZE);
    else if (input & BLOCK) special(s, !aside ? POLAR : forward ? ICE_UP : ICE_DOWN);
    else if (!aside) special(s, ICE_BLAST);
    else if (!forward) special(s, ICE_CLONE);
    else slide(s, input & RUN);
}

bool moves_service(Machine *s, Word pc, const Moves *m)
{
    Word *r = s->cpu.r;
    switch (pc - 0x80000000u) {
    case WALK_CHOICE: /* v1: the controller */
        if (r[3] != word_at(s, PLAYER) || !word_at(s, r[3] + C_BACKWARD) || half_at(s, INPUT) & TURN || held_facing(s)) return false;
        stage_call(s, VA(FLIP), word_at(s, r[3] + C_ACTOR), 0, 0, 0);
        put32(s, r[3] + C_BACKWARD, 0);
        return false;
    case BACKWARD_WALK: /* a0: the controller, v1: its buttons */
        if (r[4] == word_at(s, PLAYER) && word_at(s, r[4] + C_WALK) == 2 && !(r[3] & TURN) && !held_facing(s)) r[3] = 0;
        return false;

    case BUTTON_EVENT:
        if (r[31] == VA(FROM_HIGH_PUNCH)) r[4] = attack_event(s, m);
        return false;
    case EVENT_ACTION: { /* s1: the controller, a0: its next action */
        const Word from = word_at(s, r[29] + EVENT_FRAME);
        if (word_at(s, r[17] + C_INPUT) != VA(INPUT)) return false;
        if (from == VA(FROM_LOW_PUNCH) && (m->attack || m->specials)) return go(s, EVENT_NO_ACTION);
        if ((from == VA(FROM_HIGH_KICK) || from == VA(FROM_LOW_KICK)) && (m->attack || m->jump)) return go(s, EVENT_NO_ACTION);
        /* Turning around, standing or crouched. */
        if (m->turn && (r[4] == 23 || r[4] == 24) && !held_facing(s)) return go(s, EVENT_NO_ACTION);
        return false;
    }
    case EVENT_SPECIAL: /* v0: the test for what was pressed, s2: the button */
        if (r[18] == 1) choose_special(s);
        r[2] = 0;
        return false;
    case COMBO_EVENT: /* every hit of a combo comes from the one button */
        if (r[5] == word_at(s, PLAYER)) r[2] = 0;
        return false;

    case PHASE_LOOP: /* raising the arms can be cut short */
        if (word_at(s, r[29] + PHASE_FRAME) != VA(BLOCK_STARTED) || !players(s)) return false;
        return (half_at(s, INPUT) & (BLOCK | HIGH_PUNCH)) == (BLOCK | HIGH_PUNCH) && go(s, PHASE_END);
    case BLOCK_STARTED:
        if (word_at(s, r[29] + BLOCK_FRAME) == VA(FROM_BLOCK) && players(s) &&
            (half_at(s, INPUT) & (BLOCK | HIGH_PUNCH)) == (BLOCK | HIGH_PUNCH))
            put32(s, r[29] + BLOCK_FRAME, VA(PUNCH));
        return false;
    case BLOCK_LOOP: /* v1: the buttons */
        return players(s) && (r[3] & (BLOCK | HIGH_PUNCH)) == (BLOCK | HIGH_PUNCH) && go(s, PUNCH);

    case STANDING: /* v1: the buttons, and the controller for the jump */
        if (!players(s)) return false;
        if (r[3] & KICKS) {
            r[3] = word_at(s, CURRENT);
            return go(s, JUMP);
        }
        if (!half_at(s, word_at(s, CURRENT) + C_ROPE)) r[3] &= ~(Word)UP;
        return false;
    case JUMP_DIRECTION: {
        const Word input = half_at(s, INPUT);
        if (!players(s)) return false;
        r[2] = !(input & KICKS) ? 0 : input & RIGHT ? 1 : input & LEFT ? 2 : 0;
        return true;
    }
    case LEDGE_LOOP: /* v1: the buttons */
        if (r[3] & KICKS && players(s)) r[3] |= UP;
        return false;

    case RUN_TEST:
        if (r[31] < VA(0x293a8) || r[31] >= VA(0x2a000) || !players(s)) return false;
        r[2] = half_at(s, INPUT) & RUN ? NO : YES;
        return true;
    case RUN_LOOP_END:
        return players(s) && half_at(s, INPUT) & RUN && go(s, WALK_AGAIN);
    }
    return false;
}
