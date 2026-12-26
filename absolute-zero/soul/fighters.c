/* The game still schedules both fighters. Control policy is consulted only
 * when the opponent is free to make a decision. Reactions, recovery and
 * throws keep their real waits and can replace that decision at any time. */
#include "fighters.h"
#include <string.h>

enum {
    CURRENT = 0x2ece20, HERO = 0x2c1ac0, PLAYER_ACTOR = 0x2e73dc,
    CLASS = 0x6d8, ACTOR = 0x6e0, ACTION = 0x6aa, HP = 0x654, ENERGY = 0x656,
    KIND = 0x78, X = 0x2c, Y = 0x30, PREVIOUS_Y = 0x3c,
    VX = 0x14, VY = 0x18, ACTOR_FLAGS = 0x8c,
    CLONE = 0x2830c, FREE = 0x111dc8, INSTALL = 0x32cd4, DECIDE = 0x3b54,
    SPAWN = 0x71b20, ENTER = 0x39ac, CREATE = 0x2fcdc, PALETTE = 0x34658,
    FINISH = 0x32d28, DAMAGE = 0x2e1fc, EXIT = 0x28564, REMOVE = 0x28408
};
#define VA(x) (0x80000000u | (Word)(x))

/* Specific enemy routines read g_player_controller directly, even while
 * standing on the player side. Intercept only the consumer of each known
 * load. The global and unrelated processes keep the original player.
 * These functions run through the interpreter in the affected room. */
typedef struct { unsigned kind; Word load; } TargetRead;
static const TargetRead target_read[] = {
    {0x0b, 0x3db78}, {0x0b, 0x3f3f8}, {0x0b, 0x3f410}, {0x0b, 0x3f4d4}, {0x0b, 0x3f4ec},
    {0x0c, 0x40470}, {0x0c, 0x40490},
    {0x11, 0x4110c}, {0x11, 0x41124}, {0x11, 0x4113c},
    {0x11, 0x41638}, {0x11, 0x41650}, {0x11, 0x416dc}, {0x11, 0x416f4}, {0x11, 0x41888}, {0x11, 0x419f0},
    {0x13, 0x42ca0}, {0x13, 0x42cb8},
    {0x1b, 0x44dc0}, {0x1b, 0x44dd4}, {0x1b, 0x4515c}, {0x1b, 0x4517c},
    {0x1b, 0x458bc}, {0x1b, 0x458d4}, {0x1b, 0x45de0}, {0x1b, 0x4640c}, {0x1b, 0x464c4},
    {0x1b, 0x45f74}, {0x1b, 0x466fc}, {0x1b, 0x46714},
    {0x1d, 0x47c48}, {0x1d, 0x47c60}, {0x1d, 0x48424}, {0x1d, 0x4843c},
    {9, 0x3d0ac}, {9, 0x3d0e4}, {9, 0x3d0f8}, {9, 0x3d138}, {9, 0x3d14c}, {9, 0x3d168},
    {9, 0x3d188}, {9, 0x3d1b4}, {9, 0x3d1dc}, {9, 0x3d204}, {9, 0x3d22c}, {9, 0x3d254}, {9, 0x3d2b8},
    {9, 0x3d4b8}, {9, 0x3d52c}, {9, 0x3d554}, {9, 0x3d588}, {9, 0x3d5d8}, {9, 0x3d604},
    {9, 0x3d6dc}, {9, 0x3d79c}, {9, 0x3d7d4}
};
#define READS (sizeof target_read / sizeof *target_read)

unsigned fighter_hooks(ExtensionHook *out, const Match *match)
{
    static const Word shared[] = {CLONE, INSTALL, DECIDE, ENTER, EXIT, REMOVE, 0x2ba04, 0x4d4c0};
    static const Word room[] = {SPAWN, CREATE, PALETTE, FINISH, DAMAGE, 0x62908, 0x2e538, 0x2e884, 0xb8a0, 0x2fe54, 0x2696c};
    _Static_assert(44 + READS + (sizeof shared + sizeof room) / sizeof(Word) <= FIGHTER_HOOKS, "fighter hooks");
    unsigned n = 0;
    for (unsigned i = 0; i < sizeof shared / sizeof *shared; i++) out[n++] = (ExtensionHook){VA(shared[i]), 0};
    for (unsigned i = 0; match->training && i < sizeof room / sizeof *room; i++) out[n++] = (ExtensionHook){VA(room[i]), 0};
    if (match->training >= TRAINING_V4) {
        for (unsigned i = 0; i < READS; ++i)
            if (target_read[i].kind == match->start.hero)
                out[n++] = (ExtensionHook){VA(target_read[i].load + 4), 0};
        out[n++] = (ExtensionHook){VA(0x1c2b4), 0};
        out[n++] = (ExtensionHook){VA(0x4b71c), 0};
        out[n++] = (ExtensionHook){VA(0x24ba8), 0};
        if (match->start.hero == 9 || match->start.enemy == 9)
            out[n++] = (ExtensionHook){VA(0x3d5ec), 0};
        if (match->start.hero == 0x1b || match->start.enemy == 0x1b) {
            out[n++] = (ExtensionHook){VA(0x4600c), 0};
            /* Pulse has a second contact window. Use the original routine
             * for either side, including its late hit and miss branches. */
            if (match->start.hero != 0x1b) out[n++] = (ExtensionHook){VA(0x46410), 0};
        }
        if (match->start.hero == 0x11 || match->start.enemy == 0x11)
            out[n++] = (ExtensionHook){VA(0x412a0), 0};
        if (match->start.hero == 0x11) out[n++] = (ExtensionHook){VA(0x328fc), 0};
        out[n++] = (ExtensionHook){VA(0x3e68), 0};
        if (match->start.hero == 0x1d || match->start.enemy == 0x1d)
            out[n++] = (ExtensionHook){VA(0x53028), 0};
    }
    if (match->start.behavior == PLAYER_TWO) {
        if (match->training > TRAINING_V5) {
            out[n++] = (ExtensionHook){VA(0x30178), 0};
            out[n++] = (ExtensionHook){VA(0x30208), 0};
            /* Full mana, ice clone and slide originally debit P1. */
            const Word costs[] = {0x4a234, 0x4a288, 0x4a2dc, 0x4a68c, 0x4a6c8, 0x5a204, 0x5a600};
            for (unsigned i = 0; i < sizeof costs / sizeof *costs; i++) out[n++] = (ExtensionHook){VA(costs[i]), 0};
            /* Consumers of the owner, package, button and target reads
             * inside special_polar_blast. */
            static const Word polar[] = {0x4bfc0, 0x4c194, 0x4c224, 0x4c23c, 0x4c254, 0x4c2e4,
                                         0x4c368, 0x4c380, 0x4c398, 0x4c430, 0x4c5fc, 0x4c64c};
            for (unsigned i = 0; i < sizeof polar / sizeof *polar; i++) out[n++] = (ExtensionHook){VA(polar[i]), 0};
            /* actor_run_airborne_motion reads player_actor and its map
             * separately for each direction. Only redirect those reads. */
            const Word air[] = {0x32324, 0x32334, 0x32364, 0x32374, 0x323b8, 0x323c8};
            for (unsigned i = 0; i < sizeof air / sizeof *air; i++) out[n++] = (ExtensionHook){VA(air[i]), 0};
        }
        const Word local[] = {0x15df4, 0x155c0, 0x49d14, 0x31d00, 0x2e300, 0x2e41c, 0x5c3b4};
        for (unsigned i = 0; i < sizeof local / sizeof *local; i++) out[n++] = (ExtensionHook){VA(local[i]), 0};
    }
    return n;
}

void fighters_open(Machine *s, const Match *match)
{
    Fighters *p = fighters(s);
    if (!p) return;
    for (unsigned i = 0; i < 2; i++) {
        Fighter *f = p->fighter + i;
        const Word generation = f->generation + 1;
        *f = (Fighter){.generation = generation};
    }
    memset(p->child, 0, sizeof p->child);
    p->items.records = match->records;
    p->training = match->training;
    p->lesson = match->start;
    p->acting = 0;
}

static void forget(Fighters *p, Word c)
{
    if (!c) return;
    for (unsigned i = 0; i < 2; i++) {
        Fighter *f = p->fighter + i;
        if (f->controller == c) *f = (Fighter){.generation = f->generation + 1};
    }
    for (unsigned i = 0; i < FIGHTER_PROCESSES; i++) if (p->child[i].process == c) p->child[i].process = 0;
}

static void bind(Fighter *f, Word c, Word actor, uint16_t hp)
{
    if (c != f->controller || actor != f->actor)
        *f = (Fighter){.controller = c, .actor = actor, .generation = f->generation + 1, .health = hp};
}

void fighter_child(Machine *s, Word child)
{
    Fighters *p = fighters(s);
    if (!p || !child) return;
    for (unsigned i = 0; i < FIGHTER_PROCESSES; i++) {
        FighterBinding *b = &p->child[i];
        if (b->process) continue;
        *b = (FighterBinding){child, p->fighter[p->acting].generation, p->acting};
        return;
    }
    machine_fail(s, "fighter binding capacity", child);
}

bool act_rival(Machine *s)
{
    const Fighters *p = fighters(s);
    return p && p->acting == 1;
}

unsigned fighter_owner(Machine *s, Word c, ActKind kind)
{
    const Fighters *p = fighters(s);
    if (!p || !c) return 0;
    if (p->lesson.behavior == PLAYER_TWO && (half_at(s, c + CLASS) & 0xffc0) == 0x340) return 1;
    /* A victim runs the attacker's reaction program on its own stack.
     * An animation sound, in contrast, belongs to the body being animated. */
    if (c == p->fighter[0].controller || c == p->fighter[1].controller) {
        const unsigned side = c == p->fighter[1].controller;
        if (kind == ACT_REACTION || kind == ACT_GRABBED || kind == ACT_RELEASED) return 1 - side;
        return side;
    }
    for (unsigned i = 0; i < FIGHTER_PROCESSES; i++) {
        const FighterBinding *b = &p->child[i];
        if (b->process == c) return b->generation == p->fighter[b->side].generation ? b->side : 2;
    }
    return 0;
}

/* Hand off the command-script process to the game's usual spawning path.
 * The inherited parameter layout is the one used by test_arena_create_opponent. */
static void room_job(Word *r)
{
    switch (r[5]) {
    case VA(0x71500): r[4] = 0x71; r[5] = VA(SPAWN); break;
    case VA(0x63c3c): /* offscreen culling */
    case 0x802efcc4: case 0x802ed55c: case 0x802ef890: case 0x802edfbc:
    case 0x802eec54: case 0x802ef9bc: case 0x802eef28:
    case VA(0x38acc): /* no placed pickups */
        r[5] = VA(EXIT);
        break;
    }
}

/* The Temple texture stack can run out with two simultaneous partner
 * attacks. The stock effect exits on a failed allocation, leaving its
 * parent with no attachment. Back an unused slot exactly like a fixed
 * 8-bit reservation when the stack cannot fit this request. The normal
 * acquire, upload and release paths own it thereafter, including reuse. */
static void room_texture(Machine *s, unsigned width, unsigned height)
{
    if (!width || !height || width > 512 || height > 512) return;
    const Word pitch = (width + 31) & ~31u, size = pitch * height;
    const Word top = word_at(s, 0xbf2fc), floor = word_at(s, 0x1ae478);
    if (top >= floor && top - floor >= size) return;
    Word slot = 0;
    for (unsigned i = 0x200; i < 0x300; ++i) {
        const Word t = 0x2e83f0 + i * 16;
        if (half_at(s, t + 14)) continue;
        if (half_at(s, t + 12)) {
            if (half_at(s, t + 4) >= width && half_at(s, t + 6) >= height) return;
        } else if (!slot) slot = i;
    }
    if (!slot || s->lift.shadow) machine_fail(s, "Training texture slot", size);
    Region *r = region_new(&s->regions, size);
    if (!r) machine_fail(s, "Training texture backing", size);
    const Word t = 0x2e83f0 + slot * 16;
    put32(s, 0xed940 + slot * 4, r->base);
    put16(s, t, (word_at(s, 0x9a5f0) << 5) | 0x80);
    put32(s, t + 4, (pitch << 16) | height);
    put32(s, t + 8, (pitch << 16) | height);
    put16(s, t + 12, 2);
}

/* The resident dispatcher already keeps a second action map, three
 * histories and paired combo stamps. Encode the event in the transient
 * process class, bypassing the second pad's development callbacks. */
static void second_player(Machine *s, const Fighter *f)
{
    put16(s, f->actor + ACTOR_FLAGS, half_at(s, f->actor + ACTOR_FLAGS) | 0x10);
    put32(s, 0x2ecd90, f->controller);
    put32(s, 0x2e83dc, f->actor);
    put32(s, 0x291c08, VA(0x9f988));
    put32(s, 0x2c0cf8, 1);
    put32(s, 0xeebc0, 1);
    put32(s, 0x2ecda0, 1);
    for (unsigned i = 0; i < 16; i++) {
        if (i >= 8 && i < 12) continue;
        for (unsigned j = 0; j <= 32; j += 32) {
            Word row = 0x9a9d4 + 8 * (i + j);
            if (!word_at(s, row + 4)) continue;
            put16(s, row + 128, 0x340 + i + j);
            put32(s, row + 132, VA(0x155c0));
        }
    }
}

static bool human_service(Machine *s, Word pc, const Match *m, Fighters *p, Word c)
{
    Word *r = s->cpu.r;
    Fighter *a = p->fighter, *b = a + 1;
    /* The square of light in Polar Blast references the suspended
     * controller stack. Release its two attachments before a forced
     * action can reuse that stack, including an opponent's capture. */
    if (pc == VA(INSTALL) && m->training > TRAINING_V5 && r[4] &&
        (r[4] == a->controller || r[4] == b->controller) && half_at(s, r[4] + ACTION) == 0x1f &&
        word_at(s, r[4] + 0x64c)) {
        put32(s, CURRENT, r[4]);
        stage_call(s, VA(0x34578), 0, 0, 0, 0);
        put32(s, CURRENT, c);
    }
    /* An earlier contact must not preempt the other fighter's strike
     * or projectile launch on the very same tick. Resolve actual hits,
     * then install the reactions once both jobs ran. Capture and rope
     * scripts require the immediate victim transition. */
    if (m->training > TRAINING_V5 && pc == VA(INSTALL) && r[31] == VA(0x2e0dc) &&
        !p->settling && c && a->controller && b->controller &&
        (r[4] == a->controller || r[4] == b->controller)) {
        Fighter *target = r[4] == a->controller ? a : b;
        Fighter *source = target == a ? b : a;
        const unsigned from = half_at(s, source->controller + ACTION);
        const unsigned to = half_at(s, target->controller + ACTION);
        const bool strike = c == source->controller && (from >> 8) == 1 && (to >> 8) == 1;
        const bool shot = m->training > TRAINING_V7 && from == 0x603 && to == 0x603 &&
                          source->notes.rope_pending != (int32_t)c &&
                          half_at(s, c + CLASS) == (source == a ? 0x700 : 0x800) &&
                          fighter_owner(s, c, ACT_SHOT) == (unsigned)(source == b);
        if (strike || shot) {
            target->reaction = r[5];
            return true;
        }
    }
    /* The recovered step builders consume the row synchronously before
     * yielding. Resolve it for the current owner even if two different
     * bodies share a kind. This table belongs to the transient room. */
    if ((pc == VA(0x30178) || pc == VA(0x30208)) && c && (c == a->controller || c == b->controller)) {
        const unsigned side = c == b->controller, back = pc == VA(0x30208);
        const unsigned kind = side ? m->start.enemy : m->start.hero;
        put32(s, (back ? 0x9f8e4 : 0x9f86c) + 4u * kind, m->walk[side][back]);
        return false;
    }
    /* gameplay_hud increments the first player's energy every five
     * passes. Use precisely the same pass even if one meter is full. */
    if (pc == VA(0x5c3b4) && b->controller && half_at(s, b->controller + ENERGY) < 166)
        put16(s, b->controller + ENERGY, half_at(s, b->controller + ENERGY) + 1);
    if (m->training > TRAINING_V5 && c && b->controller &&
        (c == b->controller || (half_at(s, c + CLASS) & 0xffc0) == 0x340)) {
        switch (pc) {
        case VA(0x4a234): r[2] = b->actor; return false;
        case VA(0x4a288): case VA(0x4a68c): r[2] = b->controller; return false;
        case VA(0x4a2dc): case VA(0x4a6c8): r[4] = b->controller; return false;
        case VA(0x5a204): case VA(0x5a600): r[3] = b->controller; return false;
        }
    }
    /* Pad remapping runs once per side, before the original edge filter.
     * This sample already uses the game's logical button bits. */
    if (pc == VA(0x15df4) && r[5] == VA(0xc1250)) {
        r[2] = b->controller && !p->since_ko ? p->second : 0;
        return true;
    }
    /* input_install_owner_action uses a boolean motion test only for
     * player_actor. Its other branch returns 4000 or 8000, both nonzero.
     * Apply the player branch to this owner before the original transfer. */
    if (pc == VA(0x49d14) && c && (half_at(s, c + CLASS) & 0xffc0) == 0x340 && r[4] == 0) {
        const Word owner = b->controller;
        if (!owner || (!(half_at(s, owner + 0x69c) & 0x100) && word_at(s, owner + 0x6b0))) {
            r[31] = VA(EXIT);
            return true;
        }
        r[4] = 2; /* unconditional install after the owner test */
        return false;
    }
    if (pc == VA(0x155c0) && c && (half_at(s, c + CLASS) & 0xffc0) == 0x340) {
        const unsigned event = half_at(s, c + CLASS) - 0x340;
        const uint8_t token[] = {11, 10, 5, 2, 0, 3, 4, 1, 0, 0, 0, 0, 6, 9, 7, 8};
        const unsigned id = token[event & 15];
        const bool down = event >= 32;
        const Word owner = b->controller;
        r[31] = VA(EXIT);
        if (id >= 12 || !owner || !a->controller || !half_at(s, owner + HP) || p->since_ko) return true;
        const Word history = !down ? 0x2ecda0 : id < 6 || id >= 10 ? 0x2c0cf8 : 0xeebc0;
        stage_call(s, VA(0x15898), id, VA(history), 0, 0);
        put32(s, c + 0x68c, owner);
        put32(s, c + 0x638, VA(0xbf2ec));
        put32(s, c + ACTOR, b->actor);
        put32(s, c + 0x63c, a->actor);
        put32(s, c + 0x640, a->controller);
        if (down) {
            const Word map = word_at(s, 0x291c08);
            const Word request = map ? half_at(s, map + 2 * id) : 0;
            if (request && (!b->slide || b->slide != word_at(s, 0x2c0ce8)) && !(p->second & 2) && half_at(s, owner + ACTION) != 0x502) {
                put16(s, owner + 0x6dc, request);
                stage_call(s, VA(INSTALL), owner, VA(0x28f3c), 0, 0);
            }
            const Word time = word_at(s, 0x2c0ce8);
            put16(s, word_at(s, 0x9af94 + id * 8) + 2, time);
            put16(s, word_at(s, 0x9af98 + id * 8) + 2, time);
        }
        if (down && m->training > TRAINING_V5 && p->lesson.enemy == SUB_ZERO) {
            /* These masks use the native LP, block, LK or HP buttons.
             * Check the owner rather than running P1's command table. */
            const unsigned back = half_at(s, b->actor + ACTOR_FLAGS) & 0x10 ? 0x2000 : 0x8000;
            const unsigned action = half_at(s, owner + ACTION), keys = p->second & 0xfc;
            const bool slide = keys == 0xc8 && action != 0x210;
            const bool super = keys == 0x98 && action != 0x215 && half_at(s, owner + ENERGY) >= 96;
            if ((p->second & back) && (slide || super) && id <= 4 &&
                action != 0x1e && action != 0x1f && action != 0x30f &&
                !(half_at(s, owner + 0x6be) & 0x1c) && !word_at(s, owner + 0x6b0) &&
                word_at(s, 0x2c0ce8) - b->slide >= 0x40) {
                b->slide = word_at(s, 0x2c0ce8);
                stage_call(s, VA(INSTALL), owner, slide ? VA(0x3cfac) : VA(0x5a5c0), 0, 0);
                return true;
            }
        }
        if (down && !id) {
            /* Revisions 5–7 used the history timestamp for release commands. */
            if (m->training > TRAINING_V7) act_press_punch(s, &b->notes);
            else b->notes.punch = word_at(s, 0x2c0ce8);
        }
        if (down && id == 5 && !(p->second & 8)) return true;
        const Word table = down ? m->input[id] : id == 0 ? m->release : 0;
        if (table) {
            r[4] = table;
            r[31] = VA(0x4a0e0);
        }
        return true;
    }
    /* The enemy branch of throw_find_target can fall through to its own
     * class when P1 is out of reach. Apply the flat room's player checks
     * to the other live fighter, never to the caller's own body. */
    if (pc == VA(0x2e538) && a->controller && b->controller &&
        (c == b->controller || (m->training > TRAINING_V5 && c == a->controller))) {
        const bool first = c == a->controller;
        const unsigned kind = first ? p->lesson.hero : p->lesson.enemy;
        const unsigned other = first ? p->lesson.enemy : p->lesson.hero;
        Fighter *target = first ? b : a, *self = first ? a : b;
        const int dx = ((int32_t)word_at(s, target->actor + X) >> 8) - ((int32_t)word_at(s, self->actor + X) >> 8);
        const int reach = (int)(r[5] & 0xffff);
        r[2] = 0x4000;
        if (m->training > TRAINING_V5 && (half_at(s, c + 0x6d2) != half_at(s, target->controller + 0x6d2) ||
            half_at(s, target->controller + ACTION) == 0x502)) return true;
        if (!word_at(s, 0xa1540 + 4 * kind) || kind == 9 || kind == 0x1b ||
            other == 11 || other == 29 || half_at(s, 0x2c0c7c) ||
            dx > reach || dx < -reach || !half_at(s, target->controller + HP) ||
            half_at(s, target->controller + ACTION) == 0x304 || half_at(s, target->controller + 0x6c4) == 0x504 ||
            (word_at(s, target->actor + 0x64) & 0x108) || word_at(s, target->controller + 0x6b4) != word_at(s, self->controller + 0x6b4) ||
            word_at(s, target->actor + Y) != word_at(s, target->controller + 0x6b4) ||
            stage_call(s, VA(0x52788), c, 200, 1, 0) == 0x8000 ||
            stage_call(s, VA(0x34498), self->actor, target->actor, 0, 0) != 0x8000 ||
            stage_call(s, VA(0x34498), target->actor, self->actor, 0, 0) != 0x8000) return true;
        put32(s, 0x2c194c, target->controller);
        put16(s, target->controller + 0x6c4, 0x504);
        r[2] = 0x8000;
        return true;
    }
    if (!b->controller || c != b->controller || !a->controller) return false;
    if (pc >= VA(0x4bfc0) && pc <= VA(0x4c64c)) {
        switch (pc) {
        case VA(0x4bfc0): r[3] = b->actor; break;
        case VA(0x4c194): r[6] = word_at(s, b->actor + 0x98); break;
        case VA(0x4c254): case VA(0x4c398): r[3] = c; break;
        case VA(0x4c224): case VA(0x4c23c): case VA(0x4c368): case VA(0x4c380):
        case VA(0x4c64c): r[2] = c; break;
        case VA(0x4c2e4): case VA(0x4c430): r[2] = VA(0xbf2ec); break;
        case VA(0x4c5fc):
            /* The original enumerates encounter classes 2..5. In this
             * room just the opposing fighter is a valid recipient. */
            if (r[4] == 2) r[4] = 1;
            break;
        }
        return false;
    }
    if (pc == VA(0x32324) || pc == VA(0x32334) || pc == VA(0x32364) || pc == VA(0x32374) || pc == VA(0x323b8) || pc == VA(0x323c8)) {
        const bool actor = pc == VA(0x32324) || pc == VA(0x32364) || pc == VA(0x323b8);
        if (word_at(s, pc - 4) != (actor ? 0x8c4273dc : 0x8c427dfc))
            machine_fail(s, "airborne owner", pc);
        r[2] = actor ? b->actor : word_at(s, 0x291c08);
        return false;
    }
    if (pc == VA(0x31d00)) {
        r[2] = a->controller;
        return true;
    }
    if (pc == VA(0x2e300) || pc == VA(0x2e41c)) {
        const int dx = ((int32_t)word_at(s, a->actor + X) >> 8) - ((int32_t)word_at(s, b->actor + X) >> 8);
        const int dy = ((int32_t)word_at(s, a->actor + Y) >> 8) - ((int32_t)word_at(s, b->actor + Y) >> 8);
        r[2] = dx >= -80 && dx <= 80 && dy >= -128 && dy <= 128 &&
               (int32_t)word_at(s, a->actor + Y) >= (int32_t)word_at(s, a->controller + 0x6b4) &&
               stage_call(s, VA(0x34498), b->actor, a->actor, 0, 0) == 0x8000 ? 0x8000 : 0x4000;
        return true;
    }
    return false;
}

bool fighter_service(Machine *s, Word pc, const Match *m)
{
    Fighters *p = fighters(s);
    Word *r = s->cpu.r;
    const Word c = word_at(s, CURRENT);
    Fighter *a = p->fighter, *b = a + 1;
    const Lesson *t = &p->lesson;
    if (m->training >= TRAINING_V4 && pc >= VA(0x3c000) && pc < VA(0x49000)) {
        for (unsigned i = 0; i < READS; ++i) {
            if (target_read[i].kind != t->hero || pc != VA(target_read[i].load + 4)) continue;
            const Word instruction = word_at(s, pc - 4);
            const unsigned reg = (instruction >> 16) & 31u;
            const bool actor = (instruction & 0xffff) == 0x73dc;
            if ((instruction >> 26) != 35 || (!actor && (instruction & 0xffff) != 0x1ac0) ||
                !reg || r[reg] != word_at(s, actor ? PLAYER_ACTOR : HERO))
                machine_fail(s, "Unexpected native target load", pc);
            /* The grab temporarily steps the victim's stream, retaining
             * the attacker in s0. Pulse reads facing in the victim's job. */
            const bool victim = pc == VA(0x45f78);
            const bool paired = pc == VA(0x3d13c) || pc == VA(0x3d150);
            const bool player = paired ? r[16] == a->controller : victim ? c == b->controller :
                                c == a->controller || (c && half_at(s, c + CLASS) == 0x700);
            if (b->controller && player)
                r[reg] = actor ? b->actor : b->controller;
            return false;
        }
    }
    if (t->behavior == PLAYER_TWO && human_service(s, pc, m, p, c)) return true;
    switch (pc) {
    case VA(0x412a0): { /* enemy_teleport_dive_tick */
        /* The campaign wraps across 700 units after leaving the player's
         * padded view (320 + 112). The Training camera follows the pair.
         * Measure against the target and wrap at an earlier room edge too. */
        if (!a->controller || !b->controller || (c != a->controller && c != b->controller)) break;
        const Word actor = word_at(s, c + ACTOR);
        const int x = (int32_t)word_at(s, actor + X);
        const int target = (int32_t)word_at(s, (c == a->controller ? b : a)->actor + X);
        const int sign = (int32_t)word_at(s, actor + VX) < 0 ? -1 : 1;
        if ((x - target) * sign >= 432 * 256 || x <= ROOM_LEFT * 256 || x >= room_right(p->training) * 256) {
            put32(s, actor + X, (Word)(target - sign * (700 - 432) * 256));
            put32(s, c + 0x68c, VA(0x41094)); /* original hit, block and landing */
        }
        return true;
    }
    case VA(0x1c2b4):
        /* The flying effect requests 80 by 80, then uploads an 88 by
         * 90 frame. Reserve for the animation, including a partial row. */
        if ((t->hero == 0x1b || t->enemy == 0x1b) && r[31] == VA(0x4708c) &&
            r[4] == 80 && r[5] == 80)
            r[4] = r[5] = 128;
        room_texture(s, (uint16_t)r[4], (uint16_t)r[5]);
        break;
    case VA(0x2696c):
        /* actor_resolve_floor_contact, after the player_actor load.
         * Allow the unmodified grab path for the second human as well.
         * s1 is the candidate actor, independent of the running job. */
        if (p->duel.env.active && p->duel.rules.value[V_ARENA] == VS_GARDENS && r[17] == b->actor)
            r[2] = b->actor;
        break;
    case VA(0x24ba8): /* actor_update_stage_contacts */
        /* A hit can reverse velocity after integration crossed Temple's
         * flat floor but before contact. Rising actors skip the floor
         * test. Start the launch at the crossing, keeping its velocity. */
        if (!p->duel.round && r[4] && (r[4] == a->actor || r[4] == b->actor) &&
            (int32_t)word_at(s, r[4] + Y) > 0 && (int32_t)word_at(s, r[4] + PREVIOUS_Y) <= 0 &&
            (int32_t)word_at(s, r[4] + VY) < 0)
            put32(s, r[4] + Y, 0);
        break;
    case VA(0x4b71c):
        /* A landing may cross y=0 just before a spear or lift connects.
         * Sample the actual floor rather than searching below it. */
        if ((c == a->controller || c == b->controller) && r[4] == 48 && (int32_t)r[6] > 0)
            r[6] = 0;
        break;
    case VA(0x3d5ec):
        /* A rising victim has a temporary floor sentinel. The slam
         * places both fighters on the thrower's landing surface. */
        if (r[2] == 0x7d0000 || r[2] == 0x7fbc00) r[2] = word_at(s, c + 0x6b4);
        break;
    case VA(0x4600c):
        /* Pulse pulls to 60 units. Ordinary push boxes can hold the
         * fighters farther apart indefinitely. Allow the paired motion
         * to finish, as in the original close throws. */
        if (half_at(s, 0x2e83e0) < 3) put16(s, 0x2e83e0, 3);
        break;
    case VA(0x3e68):
        /* Spear and Pulse can tail-call another enemy decision after
         * contact. Return both participants to their actual input policy. */
        if (m->training >= TRAINING_V4 && c && (c == a->controller || c == b->controller)) {
            r[4] = word_at(s, c + ACTOR);
            r[31] = VA(0x328fc);
            return true;
        }
        break;
    case VA(CLONE):
        /* An ice shatter removes the actor, independent of the HP
         * meter. Water God is the sole surviving grid owner. */
        if (m->training >= TRAINING_V4 && c == b->controller && r[5] == VA(0x61700) &&
            half_at(s, b->actor + KIND) != 11) p->since_ko = 1;
        forget(p, word_at(s, FREE));
        if (m->training && c && r[4] == 0x800 && native_count_moves(t->hero, m->training == TRAINING_V3) &&
            ((c == a->controller && (m->training >= TRAINING_V4 || half_at(s, c + ACTION) == 0x603)) ||
             (m->training >= TRAINING_V4 && half_at(s, c + CLASS) == 0x700))) r[4] = 0x700;
        if (m->training && s->bank == 0xa0 && s->step < 42) room_job(r);
        break;
    case VA(0x53028): /* Shinnok has only two valid reaction callbacks. */
        if (m->training >= TRAINING_V4 && (r[6] == 3 || r[6] == 4) &&
            half_at(s, word_at(s, c + ACTOR) + KIND) == 0x1d)
            r[6] = 2; /* his existing push reaction */
        break;
    case VA(0x328fc):
        if (c == b->controller && a->controller) put32(s, c + 0x640, a->controller);
        break;
    case VA(INSTALL):
        /* Several enemy-only hits assume the victim already has a full
         * unarmed file. Disarm Staff Monk before the paired contact, even
         * when his policy has kept him stationary since spawn. */
        if (m->training >= TRAINING_V4 && t->enemy == 2 && b->controller && r[4] == b->controller &&
            half_at(s, b->actor + KIND) == 2 && c != b->controller) {
            put32(s, CURRENT, b->controller);
            stage_call(s, VA(0x572c4), b->actor, 0, 0, 0);
            put32(s, CURRENT, c);
        }
        /* A player hit records the player as the opponent. The spear
         * victim must instead track the moving spear until its action
         * leaves 11A. action_exit restores the normal opponent above. */
        if (m->training >= TRAINING_V4 && t->hero == 0x11 && r[4] == b->controller &&
            r[5] == VA(0x594a8) && half_at(s, c + CLASS) == 0x700)
            put32(s, b->controller + 0x640, c);
        /* Descheduling an interrupted action consumes any pending edge.
         * Existing projectiles retain their own process and lifetime. */
        if (b->controller && r[4] == b->controller) b->pending = 0;
        break;
    case VA(EXIT):
        if (m->training && c && (c == b->controller || c == a->controller) && !half_at(s, c + HP))
            p->since_ko = 1;
        forget(p, c);
        break;
    case VA(REMOVE): if (c != r[4]) forget(p, r[4]); break;
    case VA(SPAWN): {
        const Word hero = word_at(s, PLAYER_ACTOR);
        const NativeBody *body = &m->body[1];
        if (body->file) {
            put32(s, body->slot, body->file);
            if (body->extra) put32(s, body->extra_slot, body->extra);
        }
        put32(s, c + ACTOR, 0x21);
        put32(s, c + 0x6e4, 0);
        put32(s, c + 0x6f4, word_at(s, hero + 0x34));
        put32(s, c + 0x6f8, 0);
        put32(s, c + 0x6fc, t->enemy == SUB_ZERO ? SCORPION : t->enemy);
        put32(s, c + 0x700, 0);
        put32(s, c + 0x704, 0);
        put32(s, c + 0x714, word_at(s, hero + X) + 160 * 256);
        put32(s, c + 0x718, word_at(s, hero + 0x30));
        break;
    }
    case VA(CREATE):
        if (r[4] == SUB_ZERO && m->body[0].file) {
            r[4] = t->hero;
            r[7] = m->body[0].file;
            put32(s, m->body[0].slot, r[7]);
            if (m->body[0].extra) put32(s, m->body[0].extra_slot, m->body[0].extra);
        } else if (r[4] == SCORPION && t->enemy == SUB_ZERO) r[4] = SUB_ZERO;
        break;
    case VA(PALETTE): {
        const Word hero = word_at(s, PLAYER_ACTOR);
        if (hero && hero == word_at(s, c + ACTOR) && !a->actor) {
            put16(s, hero + KIND, t->hero);
            const uint16_t health = (uint16_t)half_at(s, 0xa5f54 + 2 * t->hero);
            bind(a, word_at(s, HERO), hero, health);
            put16(s, a->controller + HP, health);
            /* input_append_history uses entry zero as its cursor. The
             * test entry bypasses the title's first button transitions. */
            put32(s, 0x2c0c20, 1);
            put32(s, 0x1af3b0, 1);
            put32(s, 0x11200c, 7354); /* every power, still below the extended award cap */
        }
        break;
    }
    case VA(ENTER): {
        const Word actor = word_at(s, c + ACTOR);
        if (!m->training && half_at(s, actor + KIND) != SCORPION) break;
        if (!a->controller) bind(a, word_at(s, HERO), word_at(s, PLAYER_ACTOR), 166);
        bind(b, c, actor, (uint16_t)half_at(s, c + HP));
        put16(s, c + ENERGY, 166);
        if (m->training) {
            b->next = 60;
            if (t->behavior == PLAYER_TWO) {
                b->health = (uint16_t)half_at(s, 0xa5f54 + 2 * (m->imported_enemy ? SUB_ZERO : t->enemy));
                put16(s, c + HP, b->health);
                second_player(s, b);
            }
            /* Keep traits, omit the boss camera and auxiliary encounter jobs. */
            r[31] = VA(0x3a3c);
            return true;
        }
        break;
    }
    case VA(DECIDE):
        if (c && c == b->controller && half_at(s, c + HP)) {
            if (t->behavior == PLAYER_TWO) {
                put32(s, c + 0x638, VA(0xbf2ec));
                put16(s, c + 0x6dc, 0);
                put16(s, c + 0x6be, 1);
                r[31] = VA(0x28f3c);
            } else r[31] = act_start(ACT_DRIVE, 0);
            return true;
        }
        break;
    case VA(0x2fe54): /* animation_select_stream */
        if (p->duel.env.active && (c == a->controller || c == b->controller) && !r[4] && r[5] == 0x46) {
            const Word hang = m->body[c == b->controller].hang;
            if (hang) {
                r[2] = word_at(s, word_at(s, c + ACTOR) + 0x98) + hang;
                put32(s, c + 0x6e4, r[2]);
                return true;
            }
        }
        /* Burst and the vertical launch request player-only air poses.
         * Use the victim's ordinary airborne knockdown at the same rate. */
        if (m->training >= TRAINING_V4 && !r[4] && (r[5] == 0x2e || r[5] == 0x31)) {
            const unsigned k = half_at(s, word_at(s, c + ACTOR) + KIND);
            if (k != SUB_ZERO && k != SCORPION) r[5] = 0x1e;
        }
        /* Sustained body contact asks for a player-file-only secondary
         * walk. Keep the real separation, velocity and input logic and
         * use this body's forward walk. Shinnok also lacks a run loop. */
        const unsigned kind = c == a->controller ? t->hero : t->enemy;
        if ((c == a->controller || (t->behavior == PLAYER_TWO && c == b->controller)) &&
            kind != SUB_ZERO && kind != SCORPION &&
            ((r[4] == 1 && r[5] == 0x27 && half_at(s, c + ACTION) == 0x305) ||
             (kind == 0x1d && !r[4] && r[5] == 0x2b))) {
            r[4] = 0;
            r[5] = 1;
        }
        break;
    case VA(0xb8a0): /* boss cameras and Shinnok's third, hostile proximity controller */
        return true;
    case VA(0x2e538): /* throw_find_target */
        /* A missing throw must fail before setting the victim or entering
         * the paired script. The player then does the ordinary low punch.
         * Strong Monk and Quan Chi have enemy-only paired programs which
         * leave a non-player victim waiting for a partner-specific signal. */
        if ((c == a->controller && (!word_at(s, 0xa1540 + 4u * t->hero) || t->hero == 9 || t->hero == 0x1b)) ||
            (t->behavior == PLAYER_TWO && c == b->controller &&
             (!word_at(s, 0xa1540 + 4u * t->enemy) || t->enemy == 9 || t->enemy == 0x1b))) {
            r[2] = 0x4000;
            return true;
        }
        break;
    case VA(0x2e884): /* enemy_try_throw_counter */
        /* Only the player's file has the secondary victim streams used
         * by these counters. A passive dummy never initiates one. */
        if (t->hero != SUB_ZERO || t->behavior != ATTACKING || b->scripted ||
            !word_at(s, 0xa1540 + 4u * t->enemy)) return true;
        break;
    case VA(0x62908):
        p->last_hits = word_at(s, c + 0x718);
        p->last_xp = word_at(s, c + 0x714);
        p->last_step = s->step;
        break;
    case VA(FINISH):
        if (t->behavior == PLAYER_TWO && c && (c == a->controller || c == b->controller) &&
            half_at(s, c + 0x6cc) >= 2) {
            Fighter *owner = c == a->controller ? b : a;
            owner->hits = half_at(s, c + 0x6cc);
            owner->xp = half_at(s, c + 0x6c6);
            owner->display = 60;
        }
        if (c && c == b->controller && half_at(s, c + 0x6cc) >= 2) {
            p->last_hits = half_at(s, c + 0x6cc);
            p->last_xp = half_at(s, c + 0x6c6);
            p->last_step = s->step;
        }
        break;
    case VA(DAMAGE):
        if (p->duel.round && r[4] && (r[4] == a->controller || r[4] == b->controller)) {
            /* Retain block, held and formula defenses. Encounter-only
             * immunity (including Shinnok) does not apply here. */
            const Word target = r[4], actor = word_at(s, target + ACTOR);
            unsigned n = half_at(s, r[5]), traits = half_at(s, target + 0x6bc);
            if (half_at(s, target + ACTION) == 0x504 || (traits & 0x4000)) n = 0;
            if (word_at(s, actor + 0x64) & 0x800) n >>= 1;
            if (traits & 0x2000) n >>= 1;
            n = duel_damage(&p->duel, target == b->controller, n);
            unsigned hp = half_at(s, target + HP);
            put16(s, r[5], n);
            put16(s, target + HP, n >= hp ? 0 : hp - n);
            r[2] = n >= hp ? 0x8000 : 0x4000;
            return true;
        }
        if (p->duel.sequence && r[4] && (r[4] == a->controller || r[4] == b->controller))
            put16(s, r[5], duel_damage(&p->duel, r[4] == b->controller, half_at(s, r[5])));
        /* Give the original calculation headroom even for a lethal strike.
         * Restore the displayed value only after the whole step. */
        if (((r[4] == b->controller && t->enemy_health == UNLIMITED) ||
             (r[4] == a->controller && t->player_health == UNLIMITED)) &&
            half_at(s, r[5]) >= half_at(s, r[4] + HP)) put16(s, r[4] + HP, 0x7fff);
        break;
    }
    return false;
}

static void meter(Machine *s, Word at, unsigned mode, unsigned full, bool energy)
{
    const Word now = half_at(s, at);
    if (mode == UNLIMITED) put16(s, at, full);
    else if (mode == RECHARGE && (now || energy) && now < full && !(s->step % 3)) put16(s, at, now + 1);
}

unsigned fighter_command(Machine *s, const Fighter *f, unsigned count)
{
    if (!count || !f->actor || !(f->pad & 4)) return 0;
    const unsigned forward = half_at(s, f->actor + ACTOR_FLAGS) & 0x10 ? 0x8000 : 0x2000;
    const uint16_t keys[] = {0x10, 0x80, 0x20, 0x40};
    for (unsigned i = 0; i < count && i < 4; ++i) {
        if (f->pad & keys[i]) return i + 1 + ((i + 4 < count && (f->pad & forward)) ? 4 : 0);
    }
    return 0;
}

static uint16_t player_pad(Machine *s, Fighters *p, unsigned side, uint16_t now)
{
    Fighter *a = p->fighter + side;
    a->previous = a->pad;
    a->pad = now;
    a->pressed = now & ~a->previous;
    const unsigned count = native_count_moves(side ? p->lesson.enemy : p->lesson.hero, p->training == TRAINING_V3);
    const unsigned move = fighter_command(s, a, count);
    if (!a->controller || !move) return now;
    const uint16_t key = (uint16_t[]){0x10, 0x80, 0x20, 0x40}[(move - 1) % 4];
    const Word action = half_at(s, a->controller + ACTION);
    if ((a->pressed & key) && (action == 0x303 || action == 0x305) &&
        !(half_at(s, a->controller + 0x6be) & 0x1c) && half_at(s, a->controller + HP))
        stage_call_idle(s, VA(INSTALL), a->controller, act_start(ACT_DRIVE, move));
    return (uint16_t)(now & ~(4 | key));
}

uint16_t fighter_pad(Machine *s, uint16_t now)
{
    Fighters *p = fighters(s);
    if (p->lesson.behavior == PLAYER_TWO)
        p->second = player_pad(s, p, 1, p->second);
    return player_pad(s, p, 0, now);
}

/* Replace only this private room's floor rows. The normal frame loop and
 * actor_resolve_floor_contact still own gravity, jumping and landing. */
static void position(Machine *s, Fighter *f, int x, int y)
{
    const Word actor = f->actor, c = f->controller;
    put32(s, actor + X, (Word)((ARENA_X + x) * 256));
    put32(s, actor + 0x38, word_at(s, actor + X));
    put32(s, actor + Y, (Word)(y * 256));
    put32(s, actor + PREVIOUS_Y, word_at(s, actor + Y));
    put32(s, actor + VX, 0);
    put32(s, actor + VY, 0);
    put32(s, actor + 0xe8, 0); /* held_floor */
    put32(s, c + 0x6b4, word_at(s, actor + Y));
}

/* Preserve the original block solver for the solid portions of a stroke.
 * These are the translated Temple 24/25 and Prison 11..13 wall boxes. */
static void blocks(Machine *s, const Duel *d)
{
    const Arena *a = duel_layout(d);
    const int count = d->rules.value[V_TRAPS] ? a->traps : 0;
    const bool column = d->rules.value[V_ARENA] == VS_MONASTERY;
    Word table = word_at(s, 0x2e729c);
    put32(s, 0x2c0d58, count);
    for (int i = 0; i < count; i++) {
        const Mechanism *m = d->env.device + i;
        Word block = table + i * 60;
        bool active = column || (m->phase >= HAMMER_HIT && m->phase < 33);
        int bottom = column ? m->y : m->phase >= 29 ? -298 : m->phase >= 27 ? -89 : 0;
        put32(s, block, ARENA_X + a->hammer[i] - column);
        put32(s, block + 4, bottom);
        put32(s, block + 8, 0);
        put32(s, block + 12, column ? 280 : 256);
        put32(s, block + 16, column ? 451 : 512);
        put32(s, block + 20, active);
        put32(s, block + 24, 0);
        put8(s, 0xc2458 + i, active);
    }
}

bool fighter_arena(Stage *stage, const Duel *start)
{
    Machine *s = stage_machine(stage);
    Fighters *p = fighters(s);
    const Arena *a = duel_layout(start);
    if (!p || !p->fighter[0].actor || !p->fighter[1].actor || word_at(s, 0x290998) < (Word)a->decks) return false;
    const Word floors = word_at(s, 0xc2568);
    const Word z = (Word)((int32_t)word_at(s, p->fighter[0].actor + 0x34) >> 8);
    for (int i = 0; i < a->decks; i++) {
        const Platform *row = a->floor + i;
        Word base = floors + (Word)i * 0xb8;
        memset(span(s, base, 0xb8), 0, 0xb8);
        put32(s, base, (Word)ARENA_X);
        put32(s, base + 4, (Word)row->y);
        put32(s, base + 8, z);
        put32(s, base + 12, 2);
        if (start->env.active && a->decks > 1) put32(s, base + 0x94, 0x800);
        put16(s, base + 16, (uint16_t)row->left);
        put16(s, base + 24, (uint16_t)row->right);
        put8(s, 0x1ae580 + (Word)i, 1);
    }
    put32(s, 0x290998, (Word)a->decks);
    put32(s, 0x2c0d58, 0);
    p->duel = *start;
    if (start->env.active) blocks(s, start);
    for (unsigned i = 0; i < 2; i++) {
        Fighter *f = p->fighter + i;
        position(s, f, i ? a->spawn : -a->spawn, 0);
        f->health = (uint16_t)start->full[i];
        f->life = start->hp[i];
        f->energy = start->mana[i];
        put16(s, f->controller + HP, f->life);
        put16(s, f->controller + ENERGY, f->energy);
    }
    return true;
}

/* Human practice uses the same contested pickup and private belts as a
 * match. Put the practice drop between the players, replacing a loose one.
 * Solo practice retains its eight original managers and full inventory. */
bool fighter_drop(Stage *stage, unsigned pickup)
{
    Machine *s = stage_machine(stage);
    Fighters *p = fighters(s);
    Duel *d = &p->duel;
    if (!pickup || pickup > VS_PICKUPS || !p->fighter[0].actor || !p->fighter[1].actor) return false;
    d->rules = rules_default();
    d->rules.value[V_TRAPS] = 0;
    d->drop_x = 0;
    for (unsigned i = 0; i < 2; ++i)
        d->drop_x += (int32_t)word_at(s, p->fighter[i].actor + X) >> 9;
    d->drop_x -= ARENA_X;
    d->pickup = pickup;
    d->sequence++;
    return true;
}

/* The panned resident service also feeds the live mixer and event sink. */
static void effect_at(Machine *s, unsigned sound, unsigned tag, int x)
{
    const int center = ((int32_t)word_at(s, 0x111e10) >> 8) - ARENA_X;
    const int pan = 64 + (x - center) / 12;
    Word save = s->cpu.r[6];
    s->cpu.r[6] = pan < 0 ? 0 : pan > 127 ? 127 : (Word)pan;
    stage_call_idle(s, VA(0x64c18), sound, tag);
    s->cpu.r[6] = save;
}

/* The campaign launches these from a dedicated controller. Leave the
 * borrowed fighter and its argument area unchanged after the clones. */
static bool room_for(Machine *s, Word list, unsigned reserve)
{
    Word node = word_at(s, list);
    while (node && reserve) {
        node = word_at(s, node);
        --reserve;
    }
    return node != 0;
}

static void dust(Machine *s, Word c, int x)
{
    if (s->bank != 0xa0 || !c || !room_for(s, FREE, 12) || !room_for(s, 0x2d0e34, 12)) return;
    Word save = word_at(s, CURRENT), record = word_at(s, 0x111ff8) + 313*72;
    Word old_x = word_at(s, record+44), old_y = word_at(s, record+48);
    uint8_t args[64];
    memcpy(args, span(s, c+ACTOR, sizeof args), sizeof args);
    put32(s, CURRENT, c);
    put32(s, record+44, ARENA_X+x);
    put32(s, record+48, 0);
    stage_call_idle(s, VA(0x2f0918), 313, 0);
    put32(s, record+44, old_x);
    put32(s, record+48, old_y);
    memcpy(span(s, c+ACTOR, sizeof args), args, sizeof args);
    put32(s, CURRENT, save);
}

static void shatter(Machine *s, Word actor)
{
    if (!room_for(s, FREE, 32) || !room_for(s, 0x2d0e34, 32)) return;
    Word x = word_at(s, actor+X);
    Word top = stage_call_idle(s, VA(0x31494), actor, 0);
    Word bottom = stage_call_idle(s, VA(0x314cc), actor, 0);
    Word burst = stage_call_idle(s, VA(CLONE), 0x15, VA(0x604cc));
    if (!burst) return;
    put32(s, burst+ACTOR, actor);
    put32(s, burst+0x6f4, stage_call_idle(s, VA(0x31508), actor, 0));
    put32(s, burst+0x6f8, stage_call_idle(s, VA(0x31540), actor, 0));
    put32(s, burst+0x6fc, top);
    put32(s, burst+0x700, bottom);
    put32(s, burst+0x704, word_at(s, actor+0x34));
    put32(s, burst+0x708, 18);
    put32(s, 0xc11a0, 0);
    for (int j = 0; j < 5; ++j) {
        Word part = stage_call_idle(s, VA(CLONE), 0x15, VA(j < 2 ? 0x5df48 : j < 4 ? 0x5e7f4 : 0x5e530));
        if (!part) break;
        put32(s, part+0x6fc, 0);
        put32(s, part+0x714, j == 4 ? x : j & 1 ? x+0x1400 : x-0x1400);
        put32(s, part+0x718, j == 4 ? top : (Word)(((Signed)(top+bottom) >> 2) * (j < 2 ? 3 : 1)));
    }
}

static void interrupt_pair(Machine *s, Fighters *p, unsigned victim)
{
    Fighter *f = p->fighter + victim, *other = p->fighter + (1-victim);
    if (!other->controller || !other->actor) return;
    if (half_at(s, f->controller+ACTION) != 0x504 && half_at(s, f->controller+0x6c4) != 0x504 &&
        half_at(s, other->controller+ACTION) != 0x504 && half_at(s, other->controller+0x6c4) != 0x504) return;
    for (int j = 0; j < 2; ++j) {
        Word c = p->fighter[j].controller;
        put16(s, c+0x6c4, 0);
        put16(s, c+0x6dc, 0);
        put32(s, c+0x63c, p->fighter[1-j].actor);
        put32(s, c+0x640, p->fighter[1-j].controller);
    }
    if (p->duel.hp[1-victim] && !(p->duel.env.plunging & (1u << (1-victim)))) {
        bool airborne = (Signed)word_at(s, other->actor+Y) < 0;
        stage_call_idle(s, VA(INSTALL), other->controller, VA(airborne ? 0x25230 : 0x28f3c));
    }
}

/* Use the original wait job, stream clock and effects, with no global
 * pad lock, campaign restart, forced camera or continue panel. */
static void consequence(Machine *s, Fighters *p, unsigned i, const Contacts *hits)
{
    Fighter *f = p->fighter + i;
    Word c = f->controller, actor = f->actor, save = word_at(s, CURRENT);
    Duel *d = &p->duel;
    unsigned bit = 1u << i;
    bool lethal = (d->moving & bit) && !d->hp[i];
    if ((hits->scream | hits->lost | d->moving) & bit) interrupt_pair(s, p, i);
    put32(s, CURRENT, c);
    if (lethal || (hits->scream & bit)) {
        put16(s, c+0x6dc, 0);
        put32(s, actor+0xe8, 0);
        stage_call_idle(s, VA(INSTALL), c, VA(0x5aa00));
        stage_call_idle(s, VA(0x2b05c), actor, VA(0x9f988));
        if (lethal) {
            put16(s, c+ACTION, 0x502);
            stage_call_idle(s, VA(0x2b1c0), actor, 0);
            shatter(s, actor);
            put32(s, actor+0x64, (word_at(s, actor+0x64) | 0x8100) & ~2u);
        } else {
            put16(s, c+ACTION, 0x50a);
            put32(s, actor+0x10, 0x7851);
            stage_call_idle(s, VA(0x2fe54), 0, 0x1e);
            stage_call_idle(s, VA(0x31724), 2, 0);
        }
    }
    if (d->env.plunging & bit) {
        const unsigned kind = half_at(s, actor+KIND);
        if (++d->env.falling[i] == 5 && (kind == SUB_ZERO || kind == SCORPION))
            stage_call_idle(s, VA(0x2fe54), 1, 8);
        stage_call_idle(s, VA(0x3174c), 0, 0);
    }
    if (hits->lost & bit) {
        d->env.falling[i] = 0;
        if (!d->hp[i]) {
            put16(s, c+ACTION, 0x502);
            put32(s, actor+0x64, (word_at(s, actor+0x64) | 0x100) & ~2u);
            stage_call_idle(s, VA(0x2b1c0), actor, 0);
        }
    }
    put32(s, CURRENT, save);
}

/* At floor contact the original action replaces the body by the shared
 * crushed sequence in the player package. Use that resource even when
 * the participant normally animates from an enemy or SOUL file. */
static void crushed(Machine *s, Fighters *p, unsigned i)
{
    Fighter *f = p->fighter + i;
    Word c = f->controller, a = f->actor, old = word_at(s, CURRENT);
    if (!a || !c) return;
    unsigned *frame = &p->duel.env.crushed[i];
    put32(s, CURRENT, c);
    if (!(*frame)++) {
        Word file = word_at(s, 0x291c10);
        Word saved = s->cpu.r[6];
        s->cpu.r[6] = 0;
        Signed palette = stage_call_idle(s, VA(0x1c528), VA(0xb16c0), 256);
        s->cpu.r[6] = saved;
        if (palette >= 0) {
            put32(s, a+0x98, file);
            put16(s, a+0x9e, palette-128);
            put32(s, a+Y, 0);
            put32(s, a+0x64, (word_at(s, a+0x64) & ~0x110u) | 2);
            put32(s, c+0x6e4, file + word_at(s, file+0xfc4));
            stage_call_idle(s, VA(0x304c0), a, 0);
        }
    } else if (*frame % 4 == 1 && (word_at(s, a+0x64) & 2) && word_at(s, word_at(s, c+0x6e4))) {
        stage_call_idle(s, VA(0x304c0), a, 0);
    }
    put32(s, CURRENT, old);
}

static void terrain(Machine *s, Fighters *p, const int x[2], const int y[2], Contacts *hits)
{
    Duel *d = &p->duel;
    const Arena *a = duel_layout(d);
    Body bodies[2] = {0};
    for (unsigned i = 0; i < 2; i++) {
        const Fighter *f = p->fighter + i;
        Word actor = f->actor;
        if (!actor || !d->hp[i]) continue;
        Body *body = &bodies[i];
        body->live = !d->bag[i].grace || a->decks > 1;
        body->x = x[i];
        body->y = y[i];
        body->held = (int32_t)word_at(s, actor + 0xe8) < 0;
        if (!a->traps || !d->rules.value[V_TRAPS]) continue;
        body->left = ((int32_t)stage_call_idle(s, VA(0x31508), actor, 0) >> 8) - ARENA_X;
        body->right = ((int32_t)stage_call_idle(s, VA(0x31540), actor, 0) >> 8) - ARENA_X;
        body->top = ((int32_t)stage_call_idle(s, VA(0x31494), actor, 0) >> 8) - 216;
        body->bottom = ((int32_t)stage_call_idle(s, VA(0x314cc), actor, 0) >> 8) - 216;
    }
    duel_terrain(d, bodies, hits);
    blocks(s, d);
    if (d->rules.value[V_ARENA] == VS_FOUNDRY) {
        /* Prison frame 15 pushes an airborne head out of the incoming
         * arc. Its -100 plane is 292 above the source floor at +192. */
        for (int j = 0; j < a->traps; ++j) {
            if (d->env.device[j].phase != HAMMER_HIT-1) continue;
            for (unsigned i = 0; i < 2; ++i) {
                Body *body = bodies+i;
                if (!body->live || body->y < -191 || body->left > a->hammer[j]+76 ||
                    body->right < a->hammer[j]-76) continue;
                Word actor = p->fighter[i].actor;
                int top = (Signed)stage_call_idle(s, VA(0x31494), actor, 0) - (Signed)word_at(s, actor+0xd8)*512;
                if (top >= -292*256) continue;
                put32(s, actor+PREVIOUS_Y, word_at(s, actor+Y));
                put32(s, actor+Y, word_at(s, actor+Y) - 292*256 - top);
                if ((Signed)word_at(s, actor+VY) < 0) put32(s, actor+VY, 0);
            }
        }
    }
    if (d->rules.value[V_ARENA] == VS_MONASTERY)
        for (int j = 0; j < 2; ++j)
            if (hits->strike & (1u << j)) dust(s, p->fighter[0].controller, a->hammer[j]);
    for (int j = 0; j < a->traps; ++j) {
        if (hits->strike & (1u << j)) effect_at(s, a->traps == 2 ? 0x16 : 0x114, 0, a->hammer[j]);
        if (hits->retract & (1u << j)) effect_at(s, 0x15, 0, a->hammer[j]);
    }
    for (int j = 0; j < a->decks; j++)
        if (hits->landing & (1u << j)) {
            int center = (a->floor[j].left + a->floor[j].right) / 2;
            effect_at(s, 0x69, 0, center);
            effect_at(s, 0x6a, 0, center);
        }
    for (int i = 0; i < 2; i++) {
        unsigned bit = 1u << i;
        if (hits->scream & bit) effect_at(s, 0xaa, 2+i, x[i]);
        if ((hits->lost & bit) && d->hp[i]) stage_call_idle(s, VA(0x81148), 2+i, 0);
        if ((hits->crush & bit) && !d->hp[i]) effect_at(s, 0x1a, 0, x[i]);
    }
}

/* The two contacts and the stock decision must observe the same tick.
 * Like the Temple column, use the original hazard reaction. Never remove
 * a controller or install half of a new action during a paired animation. */
static void contest(Stage *stage, const uint16_t buttons[2])
{
    Machine *s = stage_machine(stage);
    Fighters *p = fighters(s);
    Duel *d = &p->duel;
    const Arena *a = duel_layout(d);
    int x[2] = {0}, y[2] = {0};
    unsigned ko = 0;
    Contacts hits = {0};
    for (unsigned i = 0; i < 2; i++) {
        Fighter *f = p->fighter + i;
        if (!f->actor || !f->controller) {
            d->hp[i] = 0;
            ko |= 1u << i;
            continue;
        }
        x[i] = ((int32_t)word_at(s, f->actor + X) >> 8) - ARENA_X;
        y[i] = (int32_t)word_at(s, f->actor + Y) >> 8;
        if (!d->env.active || d->phase != VS_BREAK_TIME) {
            d->hp[i] = f->life;
            d->mana[i] = f->energy;
        }
    }
    if (d->env.active && d->phase == VS_BREAK_TIME) {
        Body empty[2] = {0};
        for (int j = 0; d->rules.value[V_ARENA] == VS_MONASTERY && j < 2; ++j) {
            Mechanism *m = d->env.device + j;
            if (!m->speed) continue;
            column_tick(m, empty, a->hammer[j], 30, 1u << j, &hits);
            if (hits.strike & (1u << j)) {
                effect_at(s, 0x16, 0, a->hammer[j]);
                dust(s, p->fighter[0].controller, a->hammer[j]);
                d->env.shake = 6;
            }
        }
        if (d->rules.value[V_ARENA] == VS_MONASTERY)
            for (unsigned i = 0; i < 2; ++i)
                if ((d->ko & d->moving & (1u << i)) && !d->env.device[x[i] > 0].y) crushed(s, p, i);
        if (d->env.shake) d->env.shake--;
        return;
    }
    if (!d->round) {
        if (!d->sequence) return;
        for (unsigned i = 0; i < 2; ++i) d->full[i] = p->fighter[i].health;
        duel_items(d, x, y, buttons);
    } else if (d->env.active) {
        d->elapsed++;
        duel_items(d, x, y, buttons);
        terrain(s, p, x, y, &hits);
    } else duel_environment(d, x, y, buttons);
    for (unsigned i = 0; i < 2; i++) {
        Fighter *f = p->fighter + i;
        if (!f->actor || !f->controller) continue;
        Word c = f->controller;
        if (d->env.active) consequence(s, p, i, &hits);
        if (d->fall & (1u << i)) {
            if (d->hp[i]) {
                position(s, f, x[i] < 0 ? -a->spawn : a->spawn, 0);
                if (d->env.active) put32(s, f->actor+0x10, 0);
                /* A held direction that caused the fall must not march
                 * the fighter off the return platform a second time. */
                d->ignore[i] = buttons[i];
                d->bag[i].grace = 30;
                stage_call_idle(s, VA(INSTALL), c, VA(0x28f3c));
            }
        } else if ((d->moving & (1u << i)) && d->hp[i] && half_at(s, c + ACTION) != 0x504 &&
                   half_at(s, c + 0x6c4) != 0x504 && half_at(s, p->fighter[1 - i].controller + ACTION) != 0x504) {
            if (d->env.active) put32(s, c + 0x714, (Word)((ARENA_X + hits.source[i]) * 256));
            put32(s, c + 0x6f0, VA(0x4e904));
            stage_call_idle(s, VA(0x2e078), VA(0x4e904), c);
        }
        if (d->hp[i] < f->life) f->impact = 5;
        f->life = d->hp[i];
        f->energy = d->mana[i];
        put16(s, c + HP, f->life);
        put16(s, c + ENERGY, f->energy);
    }
    if (!d->round) return;
    if (stage_state(stage)->ended || p->since_ko) {
        if (d->hp[0] && d->hp[1] && !ko) ko = stage_state(stage)->ended ? 1 : 2;
    }
    duel_score(d, ko);
}

bool fighter_contest(Stage *stage, const uint16_t buttons[2])
{
    Machine *s = stage_machine(stage);
    if (setjmp(s->trap)) return false;
    contest(stage, buttons);
    return true;
}

/* A paired throw can finish on the same tick that the floor solver
 * installed a catch. Its cleanup must not return a suspended body to
 * standing or leave the throw's horizontal velocity in the attachment. */
static void settle_ledge(Machine *s, Fighter *f, const Arena *a)
{
    const Word actor = f->actor, c = f->controller;
    unsigned index = ~word_at(s, actor+0xe8);
    if (index >= (unsigned)a->decks) return;
    unsigned action = half_at(s, c+ACTION);
    if (action == 0x503 || action == 0x502 || action == 0x50a) {
        put32(s, actor+0xe8, 0);
        return;
    }
    const Platform *p = a->floor+index;
    int x = ((Signed)word_at(s, actor+X) >> 8) - ARENA_X;
    Word edge = (ARENA_X + (x < (p->left+p->right)/2 ? p->left : p->right)) * 256;
    put32(s, actor+X, edge);
    put32(s, actor+VX, 0);
    if (action == 0x303 || action == 0 || action == 0x504) {
        put16(s, c+0x6c4, 0);
        stage_call_idle(s, VA(INSTALL), c, VA(0x25e48));
    }
}

void fighter_step(Machine *s)
{
    Fighters *p = fighters(s);
    if (!p) return;
    Fighter *a = p->fighter, *b = a + 1;
    const Lesson *t = &p->lesson;
    if (a->reaction || b->reaction) {
        p->settling = true;
        for (unsigned i = 0; i < 2; i++) {
            Fighter *f = a + i;
            if (f->reaction && f->controller && f->actor)
                stage_call_idle(s, VA(0x2e078), f->reaction, f->controller);
            f->reaction = 0;
        }
        p->settling = false;
    }
    if (t->behavior != PLAYER_TWO && b->controller && half_at(s, b->controller + ENERGY) < 166 && !(s->step % 3))
        put16(s, b->controller + ENERGY, half_at(s, b->controller + ENERGY) + 1);
    if (!p->training) return;
    if (t->behavior == PLAYER_TWO && b->controller)
        meter(s, b->controller + ENERGY, t->second_energy, 166, true);
    if (p->since_ko) ++p->since_ko;
    if (!a->controller) return;
    for (unsigned i = 0; i < ROOM_ITEMS; i++)
        if (word_at(s, p->items.records + i * 0x30 + 0x2c)) p->items.occupied &= ~(1u << i);
    if (word_at(s, 0x11200c) > 18000) put32(s, 0x11200c, 7354);
    meter(s, a->controller + ENERGY, t->energy, 166, true);
    for (unsigned i = 0; i < 2; i++) {
        Fighter *f = a + i;
        if (!f->controller || !f->actor) continue;
        if (p->duel.env.active && p->duel.rules.value[V_ARENA] == VS_GARDENS)
            settle_ledge(s, f, duel_layout(&p->duel));
        if (f->impact) --f->impact;
        if (f->display) --f->display;
        if (half_at(s, f->controller + HP) < f->life) f->impact = 4;
        meter(s, f->controller + HP, i ? t->enemy_health : t->player_health, f->health, false);
        f->life = half_at(s, f->controller + HP);
        f->energy = half_at(s, f->controller + ENERGY);
        const int x = (int32_t)word_at(s, f->actor + X);
        /* The level extends beyond the first room. Keep both fighters on its
         * initial continuous floor, leaving the normal interior collisions. */
        const int extent = p->duel.round ? duel_layout(&p->duel)->extent : 0;
        const int left = extent ? ARENA_X - extent : ROOM_LEFT;
        const int right = extent ? ARENA_X + extent : room_right(p->training);
        if (x < left * 256 || x > right * 256) {
            put32(s, f->actor + X, (Word)((x < left * 256 ? left : right) * 256));
            put32(s, f->actor + VX, 0);
        }
    }
    if (p->training >= TRAINING_V4 && b->controller && b->actor) {
        /* Feed the same lock, limits and scale as camera_track_opponent.
         * Limit the pullback to keep Temple's floor in frame. The player
         * can run past a stationary dummy without dragging it along. */
        const int hero = (int32_t)word_at(s, a->actor + X) >> 8;
        const int rival = (int32_t)word_at(s, b->actor + X) >> 8;
        const int gap = rival - hero, span = gap > 0 ? gap : -gap;
        const bool pair = t->behavior == PLAYER_TWO;
        int scale = pair ? (span > 408 ? span + 104 : 512) :
                    span > 568 ? 640 : span > 440 ? span + 72 : 512;
        if (pair && p->training > TRAINING_V5) {
            /* The projected floor sits 158 world units below center.
             * Budget 214 for a standing body, keeping the top inside
             * 84 of 120 half-lines at the normal 256 focal length.
             * Track the higher fighter even on a shared vertical jump. */
            int y0 = (int32_t)word_at(s, a->actor + Y) >> 8;
            int y1 = (int32_t)word_at(s, b->actor + Y) >> 8;
            int vertical = (56 - (y0 < y1 ? y0 : y1)) * 256 / 84;
            if (vertical > scale) scale = vertical > 1240 ? 1240 : vertical;
        }
        const int focus = pair ? gap : gap < -580 ? -580 : gap > 580 ? 580 : gap;
        const int center = hero * 256 + focus * 128;
        put16(s, 0x9fbe8, 1);
        put32(s, 0x111e18, 1);
        put32(s, 0x111e10, center);
        put32(s, 0x111e14, center);
        put32(s, 0x2c1bb4, scale);
        int height = 140 + (scale - 512) / 2;
        if (p->duel.env.active) {
            const int y0 = (int32_t)word_at(s, a->actor + Y) >> 8;
            const int y1 = (int32_t)word_at(s, b->actor + Y) >> 8;
            const int top = (y0 < y1 ? y0 : y1) - 238;
            int bottom = y0 > y1 ? y0 : y1;
            /* Follow through a recoverable drop. Committed falls leave
             * the view naturally instead of pulling the stage out of it. */
            if (bottom > 480) bottom = 480;
            int high = top < -238 ? top : -238;
            if (bottom < 0) bottom = 0;
            const int vertical = (bottom - high + 50) * 256 / 174;
            scale = span > 420 ? span + 174 : 594;
            if (scale < vertical) scale = vertical;
            int middle = (high + bottom) / 2;
            if (p->duel.rules.value[V_ARENA] != VS_GARDENS && middle > -160) middle = -160;
            int bump = (int)p->duel.env.shake;
            if (bump & 1) bump = -bump;
            put32(s, 0x2c1bb4, scale);
            put32(s, 0x111e24, 1);
            put32(s, 0x111e1c, (middle - bump) * 256);
            put32(s, 0x111e20, (middle - bump) * 256);
        }
        put32(s, 0x9a8e4, height * 256);
    }
    if (!p->since_ko && (!half_at(s, a->controller + HP) || (b->controller && !half_at(s, b->controller + HP))))
        p->since_ko = 1;
}
