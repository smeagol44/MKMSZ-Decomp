/* The game still schedules both fighters. Control policy is consulted only
 * when the opponent is free to make a decision. Reactions, recovery and
 * throws keep their real waits and can replace that decision at any time. */
#include "fighters.h"
#include <string.h>

enum {
    CURRENT = 0x2ece20, HERO = 0x2c1ac0, PLAYER_ACTOR = 0x2e73dc,
    CLASS = 0x6d8, ACTOR = 0x6e0, ACTION = 0x6aa, HP = 0x654, ENERGY = 0x656,
    KIND = 0x78, X = 0x2c, VX = 0x14, ACTOR_FLAGS = 0x8c,
    CLONE = 0x2830c, FREE = 0x111dc8, INSTALL = 0x32cd4, DECIDE = 0x3b54,
    SPAWN = 0x71b20, ENTER = 0x39ac, CREATE = 0x2fcdc, PALETTE = 0x34658,
    FINISH = 0x32d28, DAMAGE = 0x2e1fc, EXIT = 0x28564, REMOVE = 0x28408
};
#define VA(x) (0x80000000u | (Word)(x))

unsigned fighter_hooks(ExtensionHook *out, bool training)
{
    static const Word shared[] = {CLONE, INSTALL, DECIDE, ENTER, EXIT, REMOVE, 0x2ba04, 0x4d4c0};
    static const Word room[] = {SPAWN, CREATE, PALETTE, FINISH, DAMAGE, 0x62908, 0x2e538, 0x2e884, 0xb8a0, 0x2fe54};
    _Static_assert((sizeof shared + sizeof room) / sizeof(Word) <= FIGHTER_HOOKS, "fighter hooks");
    unsigned n = 0;
    for (unsigned i = 0; i < sizeof shared / sizeof *shared; i++) out[n++] = (ExtensionHook){VA(shared[i]), 0};
    for (unsigned i = 0; training && i < sizeof room / sizeof *room; i++) out[n++] = (ExtensionHook){VA(room[i]), 0};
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

bool fighter_service(Machine *s, Word pc, const Match *m)
{
    Fighters *p = fighters(s);
    Word *r = s->cpu.r;
    const Word c = word_at(s, CURRENT);
    Fighter *a = p->fighter, *b = a + 1;
    const Lesson *t = &p->lesson;
    switch (pc) {
    case VA(CLONE):
        forget(p, word_at(s, FREE));
        if (m->training && c && c == a->controller && native_technique(t->hero) &&
            half_at(s, c + ACTION) == 0x603 && r[4] == 0x800) r[4] = 0x700;
        if (m->training && s->bank == 0xa0 && s->step < 42) room_job(r);
        break;
    case VA(INSTALL):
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
            /* Keep traits, omit the boss camera and auxiliary encounter jobs. */
            r[31] = VA(0x3a3c);
            return true;
        }
        break;
    }
    case VA(DECIDE):
        if (c && c == b->controller && half_at(s, c + HP)) {
            r[31] = act_start(ACT_DRIVE, 0);
            return true;
        }
        break;
    case VA(0x2fe54): /* animation_select_stream */
        /* Sustained body contact asks for a player-file-only secondary
         * walk. Keep the real separation, velocity and input logic and
         * use this body's forward walk. Shinnok also lacks a run loop. */
        if (c == a->controller && t->hero != SUB_ZERO && t->hero != SCORPION &&
            ((r[4] == 1 && r[5] == 0x27 && half_at(s, c + ACTION) == 0x305) ||
             (t->hero == 0x1d && !r[4] && r[5] == 0x2b))) {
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
        if (c == a->controller && (!word_at(s, 0xa1540 + 4u * t->hero) || t->hero == 9 || t->hero == 0x1b)) {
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
        if (c && c == b->controller && half_at(s, c + 0x6cc) >= 2) {
            p->last_hits = half_at(s, c + 0x6cc);
            p->last_xp = half_at(s, c + 0x6c6);
            p->last_step = s->step;
        }
        break;
    case VA(DAMAGE):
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

uint16_t fighter_pad(Machine *s, uint16_t now)
{
    Fighters *p = fighters(s);
    Fighter *a = p->fighter;
    a->previous = a->pad;
    a->pad = now;
    a->pressed = now & ~a->previous;
    if (!a->controller || !native_technique(p->lesson.hero) || (now & 0x14) != 0x14) return now;
    const Word action = half_at(s, a->controller + ACTION);
    if ((a->pressed & 0x10) && (action == 0x303 || action == 0x305) &&
        !(half_at(s, a->controller + 0x6be) & 0x1c) && half_at(s, a->controller + HP))
        stage_call_idle(s, VA(INSTALL), a->controller, act_start(ACT_DRIVE, 1));
    return (uint16_t)(now & ~0x14);
}

void fighter_step(Machine *s)
{
    Fighters *p = fighters(s);
    if (!p) return;
    Fighter *a = p->fighter, *b = a + 1;
    const Lesson *t = &p->lesson;
    if (b->controller && half_at(s, b->controller + ENERGY) < 166 && !(s->step % 3))
        put16(s, b->controller + ENERGY, half_at(s, b->controller + ENERGY) + 1);
    if (!p->training) return;
    if (p->since_ko) ++p->since_ko;
    if (!a->controller) return;
    for (unsigned i = 0; i < ROOM_ITEMS; i++)
        if (word_at(s, p->items.records + i * 0x30 + 0x2c)) p->items.occupied &= ~(1u << i);
    if (word_at(s, 0x11200c) > 18000) put32(s, 0x11200c, 7354);
    meter(s, a->controller + ENERGY, t->energy, 166, true);
    for (unsigned i = 0; i < 2; i++) {
        Fighter *f = a + i;
        if (!f->controller || !f->actor) continue;
        meter(s, f->controller + HP, i ? t->enemy_health : t->player_health, f->health, false);
        const int x = (int32_t)word_at(s, f->actor + X);
        /* The level extends beyond the first room. Keep both fighters on its
         * initial continuous floor, leaving the normal interior collisions. */
        if (x < ROOM_LEFT * 256 || x > room_right(p->training) * 256) {
            put32(s, f->actor + X, (Word)((x < ROOM_LEFT * 256 ? ROOM_LEFT : room_right(p->training)) * 256));
            put32(s, f->actor + VX, 0);
        }
    }
    if (!p->since_ko && (!half_at(s, a->controller + HP) || (b->controller && !half_at(s, b->controller + HP))))
        p->since_ko = 1;
}
