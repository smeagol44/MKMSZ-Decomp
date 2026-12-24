#include "act.h"
#include "extension.h"
#include <string.h>

/* The game's functions and variables that the moves use, by the names in the
 * repository. */
enum Game {
    G_CURRENT = 0x2ece20,   /* g_current_controller */
    G_PLAYER = 0x2c1ac0,    /* g_player_controller */
    G_PLAYER_ACTOR = 0x2e73dc,
    G_FILE = 0x291c10,      /* the player's fighter file */
    G_CLOCK = 0x2e7dc0,     /* 60 in a second */
    G_PAUSED_CLOCK = 0xa7f60,
    G_LOCK = 0xbf308,       /* no other special action */
    G_BUSY = 0x2e7de8,
    G_BLOCKED = 0x2ecd88,   /* the last contact was blocked */
    G_EXPERIENCE = 0x11200c,
    G_SOUND = 0x2c1188,     /* parameters for a sound */
    G_CONTROLLERS = 0x111eac, G_ACTORS = 0x111c98,
    G_FREE_CONTROLLERS = 0x111dc8, G_FREE_OBJECTS = 0x2d0e34,
    G_TEXTURES = 0x2e83f0, G_TEXTURE_MEMORY = 0xed940,
    G_CAMERA = 0x9a930, G_FOCAL = 0x9a8e8, G_SHAKE = 0x9a928,
    G_EYE_REQUEST = 0x2eccc6, G_EYE_EFFECT = 0xa5fa0,
    G_STATE = 0x2ece2c, G_STAGE_STATE = 0x2ece18,
    G_FLOORS = 0x290998, G_FLOOR = 0xc2568, G_FLOOR_ON = 0x1ae580,
    G_HELD = 0xbf2ee, G_MONK_FILE = 0x1ae46c, G_STAGE = 0x9a910,

    F_CREATE = 0x2830c,     /* controller_clone_alloc */
    F_LEAVE = 0x28564,      /* ends the process */
    F_SLEEP = 0x28794,
    F_SCHEDULE = 0x28610,
    F_FIND = 0x28510,       /* a controller by its class */
    F_SELECT_LAST = 0x3044c,
    F_ADVANCE = 0x304c0,    /* the next frame */
    F_PLAY_PHASE = 0x31070, /* animation_play_phase */
    F_PLAY_PRIMARY = 0x30e98,
    F_RATE = 0x31724,
    F_OFFSET = 0x31208,     /* move by a distance, forward */
    F_FLIP = 0x3188c, F_FACE = 0x31ef0, F_NEAREST = 0x31d00, F_SIDE = 0x31ddc,
    F_JUMP = 0x321d0,       /* actor_run_airborne_motion */
    F_EXIT = 0x328fc,       /* action_exit */
    F_INSTALL = 0x32cd4, F_SWITCH = 0x7cb84, F_CONTROL = 0x38f3c,
    F_STOP = 0x2b1c0, F_SPEED = 0x2b1ec, F_INPUT = 0x2b05c, F_BUSY = 0x2b74c, F_BEGIN = 0x49f90,
    F_STRIKE = 0x2ba04, F_EXPERIENCE = 0x2e104, F_DAMAGE = 0x2e1fc,
    F_ROOM = 0x34c8c, F_OUTSIDE = 0x35088,
    F_BUILD = 0x47160,      /* spawn_effect_from_actor */
    F_CONSTRUCT = 0x281a0, F_INSERT = 0x24650, F_REMOVE = 0x24b00,
    F_TEXTURE = 0x1c2b4, F_TEXTURE_FREE = 0x1c424, F_PALETTE = 0x1c528,
    F_TIER = 0x74fbc, F_TRANSFER = 0x4aa4c, F_INPUT_TRANSFER = 0x49d14, F_PARSE = 0x4a0e0,
    F_EYE = 0x72584,
    F_REACT = 0x53028,      /* reaction_preamble */
    F_QUAKE_ONE = 0x556a4, F_FALLING = 0x532f8, F_FALL_DOWN = 0x533c8, F_LAND = 0x541d4, F_IMPACT = 0x546e8,
    F_BLOOD = 0x5ed88, F_MONK = 0x572c4, F_FULL_FILE = 0x57478,
    F_AUDIO_LOCK = 0x8d4, F_AUDIO_FREE = 0x8dc, F_EVENT = 0x80a88, F_CHANCE = 0x16008,
    F_PAN = 0x64fa4, F_PLAY = 0x64c18, F_PLAY_KIND = 0x64b00, F_PLAY_RANDOM_KIND = 0x64b98,
    F_DROP_ALL = 0x34578, F_HOLD_ENEMY = 0x5bb84,
    F_STOCK_BLOCK = 0x3c984, F_STOCK_PUNCH = 0x3c870,
    BUSY_INPUT = 0x9f988, AIR_INPUT = 0x9fa00, PUNCH_COMMANDS = 0xb1028
};
#define VA(offset) (0x80000000u | (Word)(offset))

/* Controllers and actors. */
enum {
    C_START = 8, C_PARENT = 0x63c, C_ENEMY = 0x640, C_RECORD = 0x638, C_HEALTH = 0x654, C_ICE = 0x656, C_JUMP_OWNER = 0x68c, C_ACTION = 0x6aa,
    C_HANGING = 0x6b0, C_AIRBORNE = 0x6b2, C_GROUND = 0x6b4, C_SEEN = 0x6bc, C_STATE = 0x6be, C_CLASS = 0x6d8, C_ACTOR = 0x6e0, C_CURSOR = 0x6e4,
    C_CALLBACK = 0x6f0, C_ARG = 0x6f4, C_FACING = 0x700, C_EACH_STEP = 0x70c
};
enum {
    A_GRAVITY = 0x10, A_XSPEED = 0x14, A_YSPEED = 0x18, A_X = 0x2c, A_Y = 0x30, A_Z = 0x34, A_DRAWN = 0x38, A_ZSPEED = 0x58, A_PRIORITY = 0x5c, A_RENDER = 0x64,
    A_WIDTH = 0x6e, A_CLASS = 0x72, A_KIND = 0x78, A_FLAGS = 0x8c, A_FILE = 0x98, A_TEXTURE = 0x9c, A_PALETTE = 0x9e, A_COLORS = 0xa0, A_TURN = 0xac,
    A_LEVEL = 0xd8, A_PATH = 0xdc, A_PATH_AT = 0xe0, A_LAYER = 0xec, A_NO_FLOOR = 0xf0, A_ALPHA = 0xfc, A_CLIP = 0x104
};
enum { LEFT = 0x10, LIT = 0x1000, ROPE_CLIP = 0x40, SPECIAL = 0x603, HELD_ACTION = 0x504, FALL_ACTION = 0x30a, ROPE_ACTION = 0x11a, HIT = 0x8000, MISS = 0x4000 };
enum { SHOT_CLASS = 0x700, EFFECT_CLASS = 0x100, PICTURE_CLASS = 0x15, PULSE_CLASS = 0x6d, FRONT = 0xffff };
enum { PLAYER_KIND = 4, ICE_FULL = 0xa6, STEALTH = 0x1000, NO_FLOOR = 0x7fbc00 };

/* Words that several of his processes share. */
enum {
    N_ALIVE,                      /* for each move, while its projectile flies */
    N_STAMP = N_ALIVE + MOVES_MOST, /* for each move, when its cooldown started */
    N_PUNCH = N_STAMP + MOVES_MOST, /* High Punch went down */
    N_HELD,                       /* the picture in his hands: HELD_* */
    N_STRUCK, N_RISING, N_BLOCKED_PULL, /* a rising strike: whether it hit, its step, the pull after a block */
    N_CARRY,
    N_AFTER,                      /* 6 words: where he was */
    N_VANISHED = N_AFTER + 6, N_ICE_LEFT,
    N_ROPE_OWNER, N_ROPE_ENEMY, N_ROPE_PENDING, N_ROPE_DRAWN, N_ROPE_TENSION,
    N_BEAT, N_TARGET,             /* of the homing projectile, for its marker */
    N_PULSE_LEFT, N_PULSE_BEAT, N_PULSE_AT,
    N_PUFF_WAIT, N_PUFF_BURST,
    N_POOL,                       /* 4 words for each texture that effects keep */
    POOL = 8, NOTES = N_POOL + 4 * POOL
};
_Static_assert(4 * NOTES <= ACT_NOTES, "the notes have to fit");
enum { HELD_NONE, HELD_SHOWN, HELD_LET_GO };

enum { STATE = 32, F_OUT = 0x10, F_TEXTURE_AT = 0x20, F_LEFT = 0x24, F_RIGHT = 0x28, F_STATE = 0x30, F_AT = 0xb0, F_WHO = 0xb4, F_TAIL = 0xb8, F_BACK = 0xbc, FRAME = 0xc0 };
typedef struct {
    Machine *s;
    const Cast *cast;
    Word frame, to;
    int at, who; /* where to go on; which move, projectile and so on */
    int32_t v[STATE];
    int32_t result; /* of the last call */
} Act;

/* ---- Memory -------------------------------------------------------------- */

#define W(a) ((int32_t)word_at(s, (Word)(a)))
#define H(a) ((int32_t)half_at(s, (Word)(a)))
#define SH(a) ((int32_t)(int16_t)half_at(s, (Word)(a)))
#define PW(a, n) put32(s, (Word)(a), (Word)(n))
#define PH(a, n) put16(s, (Word)(a), (Word)(n) & 0xffff)
#define NOTE(n) ((Word)CAST_VA + 4 * (Word)(n))

static Word current(Machine *s)
{
    return (Word)W(VA(G_CURRENT));
}
static Word actor(Machine *s)
{
    return (Word)W(current(s) + C_ACTOR);
}
static Word player(Machine *s)
{
    return (Word)W(VA(G_PLAYER));
}
static Word player_actor(Machine *s)
{
    return (Word)W(player(s) + C_ACTOR);
}

/* Calls that never wait. They have a stack of their own, since the ones of
 * the game's processes are small. */
static int32_t call(Machine *s, Word f, Word a, Word b, Word c, Word d)
{
    const Word sp = s->cpu.r[29], own = sp & 0x1fffffff;
    if (own < CAST_END || own > CAST_STACK) s->cpu.r[29] = VA(CAST_STACK);
    const int32_t result = (int32_t)stage_call(s, VA(f), a, b, c, d);
    s->cpu.r[29] = sp;
    return result;
}
#define CALL(f, ...) call(s, f, (Word[4]){__VA_ARGS__}[0], (Word[4]){__VA_ARGS__}[1], (Word[4]){__VA_ARGS__}[2], (Word[4]){__VA_ARGS__}[3])

/* Calls that wait, or never come back. A routine hands them to the game with
 * the number of the place where it goes on. */
#define DO(n, f, ...) \
    do { \
        ask(x, n, VA(f), (Word[4]){__VA_ARGS__}); \
        return; \
    case n:; \
    } while (0)
#define SLEEP(n, steps) DO(n, F_SLEEP, (Word)(steps))
#define GONE(n) \
    for (;;) DO(n, F_LEAVE, 0)

static void ask(Act *x, int n, Word f, const Word a[4])
{
    x->at = n;
    x->to = f;
    for (int i = 0; i < 4; ++i) x->s->cpu.r[4 + i] = a[i];
}
static void more(Act *x, int n, Word value)
{
    put32(x->s, x->frame + F_OUT + 4 * (Word)n, value);
}
/* Return to whoever called, or go on in a function of the game as if it had
 * been called in the first place. */
static void leave(Act *x, Word to)
{
    put32(x->s, x->frame + F_TAIL, to ? to : word_at(x->s, x->frame + F_BACK));
    x->to = VA(CAST_AT + ACT_CODE + 0x20);
}

/* ---- Small things ------------------------------------------------------- */

static void play(Act *x, int name)
{
    Machine *s = x->s;
    if (name < 0) return;
    const CastSound *sound = &x->cast->sound[name];
    unsigned pick = 0;
    while (pick + 1 < sound->count && (CALL(F_CHANCE, 1000u / (sound->count - pick)) & 0xffff) != HIT) ++pick;
    PW(VA(G_SOUND), sound->plain ? 2 : 0xb);
    put8(s, VA(G_SOUND) + 4, 0x7f);
    put8(s, VA(G_SOUND) + 5, 0x40);
    PH(VA(G_SOUND) + 8, 0);
    CALL(F_AUDIO_LOCK, 0);
    CALL(F_AUDIO_FREE, 0);
    CALL(F_EVENT, sound->event[pick], 0, VA(G_SOUND));
    CALL(F_AUDIO_LOCK, 0);
    CALL(F_AUDIO_FREE, 0);
}

static void set_cursor(Machine *s, Word at)
{
    PW(current(s) + C_CURSOR, at & 0x80000000u ? at : (Word)W(actor(s) + A_FILE) + at);
}
static void advance(Machine *s)
{
    CALL(F_ADVANCE, actor(s));
}
static void show(Machine *s, Word at)
{
    set_cursor(s, at);
    advance(s);
}
static void halt(Machine *s)
{
    CALL(F_STOP, actor(s));
}
static void hover(Machine *s)
{
    PW(actor(s) + A_GRAVITY, 0);
    PW(actor(s) + A_YSPEED, 0);
    PH(current(s) + C_AIRBORNE, H(current(s) + C_AIRBORNE) + 1);
}
static bool enemy_reacting(Machine *s)
{
    const Word enemy = (Word)W(current(s) + C_ENEMY);
    return enemy && H(enemy + C_STATE) & 4;
}
static void drawn_here(Machine *s, Word a)
{
    for (Word i = 0; i < 12; i += 4) PW(a + A_DRAWN + i, W(a + A_X + i));
}
static Word clock(Machine *s)
{
    return (Word)W(VA(G_CLOCK)) + 1;
}

/* The nearest enemy's actor, if it is on the same path and no farther than
 * `range` in either direction. */
static Word enemy_within(Machine *s, int range)
{
    const Word a = actor(s), c = (Word)CALL(F_NEAREST, 0);
    const Word enemy = c ? (Word)W(c + C_ACTOR) : 0;
    if (!enemy || W(enemy + A_PATH) != W(a + A_PATH)) return 0;
    for (Word field = A_X; field <= A_Y; field += 4) {
        const int32_t d = W(enemy + field) - W(a + field);
        if ((d < 0 ? -d : d) > range << 8) return 0;
    }
    return enemy;
}

/* A strike of the current process against everyone it may hit: whether it
 * connected, and with `blocked` how. */
static bool strike(Act *x, Word record, bool *blocked)
{
    Machine *s = x->s;
    const bool hit = (CALL(F_STRIKE, record, 0) & 0xffff) == HIT;
    if (blocked) *blocked = hit && H(VA(G_BLOCKED));
    return hit;
}
static Word record_of(const Act *x, int32_t part)
{
    return (Word)x->cast->book[part].v[STRIKE_PLACE];
}

static Word create(Act *x, int class, ActKind kind, int index)
{
    Machine *s = x->s;
    return (Word)CALL(F_CREATE, (Word)class, act_start(kind, (unsigned)index));
}

/* ---- Effects ------------------------------------------------------------- */

static bool enough(Machine *s, Word list, int n)
{
    Word at = (Word)W(VA(list));
    while (at && --n > 0) at = (Word)W(at);
    return at != 0;
}

/* An effect's process at an actor's place, `dx` to its side and `dy` down. */
static void effect(Act *x, Word from, int name, int dx, int dy, int layer, ActKind kind, int index)
{
    Machine *s = x->s;
    if (name < 0 || !enough(s, G_FREE_CONTROLLERS, x->cast->effect[name].reserve) || !enough(s, G_FREE_OBJECTS, x->cast->effect[name].reserve)) return;
    const Word c = create(x, EFFECT_CLASS, kind, index);
    if (!c) return;
    for (Word i = 0; i < 12; i += 4) PW(c + C_ARG + i, W(from + A_X + i));
    PW(c + 0x700, name + 1);
    PW(c + 0x704, H(from + A_TURN) << 16 | H(from + A_TURN + 2));
    PW(c + 0x708, H(from + A_TURN + 4) << 16 | H(from + A_PRIORITY));
    PW(c + 0x70c, (Word)layer << 16 | (dx & 0xffff));
    PW(c + 0x710, dy);
}

/* Textures that effects keep between two uses, so that a trail doesn't ask
 * the game for a new one for each puff. */
static bool pooled(Machine *s, Word entry)
{
    const Word slot = (Word)W(entry);
    return SH(VA(G_TEXTURES) + 16 * slot + 14) && W(VA(G_TEXTURE_MEMORY) + 4 * slot) == W(entry + 4);
}
static int texture(Machine *s, const CastEffect *e)
{
    const Word size = (Word)e->width << 16 | (Word)e->height;
    for (int i = 0; e->keep && i < POOL; ++i) {
        const Word p = NOTE(N_POOL + 4 * i);
        if (!W(p) || W(p + 12) || (Word)W(p + 8) != size || !pooled(s, p)) continue;
        PW(p + 12, 1);
        return W(p);
    }
    const int slot = CALL(F_TEXTURE, (Word)e->width, (Word)e->height);
    for (int i = 0; e->keep && slot >= 0 && i < POOL; ++i) {
        const Word p = NOTE(N_POOL + 4 * i);
        if (W(p) && (W(p + 12) || pooled(s, p))) continue;
        PW(p, slot);
        PW(p + 4, W(VA(G_TEXTURE_MEMORY) + 4 * (Word)slot));
        PW(p + 8, size);
        PW(p + 12, 1);
        break;
    }
    return slot;
}
static void texture_back(Machine *s, const CastEffect *e, int slot)
{
    for (int i = 0; e->keep && i < POOL; ++i) {
        const Word p = NOTE(N_POOL + 4 * i);
        if (W(p) != slot || !W(p + 12)) continue;
        PW(p + 12, 0);
        return;
    }
    CALL(F_TEXTURE_FREE, (Word)slot);
}

static void effect_process(Act *x, bool marker)
{
    enum { SLOT, ACTOR, BEAT, MISSES };
    Machine *s = x->s;
    int32_t *v = x->v;
    const Word c = current(s), file = (Word)W(VA(G_FILE));
    const CastEffect *e = &x->cast->effect[W(c + 0x700) - 1];
    const Word a = (Word)v[ACTOR];
    switch (x->at) {
    case 0:
        v[SLOT] = texture(s, e);
        if (v[SLOT] < 0) goto gone;
        {
            const int palette = CALL(F_PALETTE, e->palette, 0x100, 0);
            const Word made = palette < 0 ? 0 : (Word)CALL(F_CONSTRUCT, e->script, 0, file, 1);
            if (!made) goto release;
            v[ACTOR] = (int32_t)made;
            PH(made + A_TEXTURE, v[SLOT]);
            PH(made + A_PALETTE, palette - 0x80);
            for (Word i = 0; i < 12; i += 4) PW(made + A_X + i, W(c + C_ARG + i));
            PH(made + A_TURN, H(c + 0x704));
            PH(made + A_TURN + 2, H(c + 0x706));
            PH(made + A_TURN + 4, H(c + 0x708));
            PH(made + A_PRIORITY, H(c + 0x70a));
            PH(made + A_LAYER, H(c + 0x70c));
            PW(made + A_RENDER, 0x2002);
            PW(made + A_LEVEL, 0x6c);
            PW(c + C_GROUND, 0xe000);
            const int dx = SH(c + 0x70e), dy = W(c + 0x710);
            if (dx || dy) CALL(F_OFFSET, made, (Word)dx, (Word)dy);
            if (e->drift_x || e->drift_y) {
                PW(made + A_XSPEED, dx < 0 ? -e->drift_x : e->drift_x);
                PW(made + A_YSPEED, e->drift_y);
            }
            drawn_here(s, made);
            PH(made + A_FLAGS, 0x40);
            PW(c + C_CURSOR, e->script);
            CALL(F_INSERT, made, VA(G_ACTORS));
        }
        if (marker) {
            CALL(F_ADVANCE, (Word)v[ACTOR]);
            v[BEAT] = W(NOTE(N_BEAT));
            v[MISSES] = 0;
            for (;;) {
                const Word target = (Word)W(NOTE(N_TARGET)), on = target ? (Word)W(target + C_ACTOR) : 0;
                if (!on) break;
                const int32_t *h = x->cast->book[x->cast->shot[x->who][SHOT_HOMING]].v;
                PW((Word)v[ACTOR] + A_X, W(on + A_X) + h[HOMING_MARKER_X] * 256);
                PW((Word)v[ACTOR] + A_Y, W(on + A_Y) + h[HOMING_MARKER_Y] * 256);
                PW((Word)v[ACTOR] + A_Z, W(on + A_Z));
                SLEEP(1, 1);
                if (W(NOTE(N_BEAT)) != v[BEAT]) {
                    v[BEAT] = W(NOTE(N_BEAT));
                    v[MISSES] = 0;
                } else if (++v[MISSES] >= 2)
                    break;
            }
        } else
            do {
                CALL(F_ADVANCE, (Word)v[ACTOR]);
                SLEEP(2, e->steps);
            } while (W(W(current(s) + C_CURSOR)));
        CALL(F_REMOVE, (Word)v[ACTOR], VA(G_ACTORS));
        SLEEP(3, 2);
    release:
        texture_back(s, e, v[SLOT]);
    gone:
        GONE(4);
    }
    (void)a;
}

/* ---- Before a move ------------------------------------------------------- */

static void undo_vanish(Machine *s);

/* The rules of the game's own special moves and those of this one. */
static bool allowed(Act *x)
{
    Machine *s = x->s;
    const Cast *cast = x->cast;
    const CastMove *m = &cast->move[x->who];
    const Word c = player(s), now = clock(s);
    if (m->v[MOVE_AGAIN] && H(c + C_SEEN) & STEALTH) {
        undo_vanish(s);
        return false;
    }
    const Word stamp = (Word)W(NOTE(N_STAMP + x->who)), punch = (Word)W(NOTE(N_PUNCH));
    if (m->v[MOVE_COOLDOWN] && stamp && now - stamp < (Word)m->v[MOVE_COOLDOWN]) return false;
    if (m->v[MOVE_HELD] && (!punch || now - punch < (Word)m->v[MOVE_HELD])) return false;
    const Word object = (Word)W(c + C_ACTOR);
    const bool air = m->v[MOVE_AIR];
    if (!air && W(W(VA(G_PLAYER_ACTOR)) + A_YSPEED) > 0xb4782) return false;
    if (SH(c + C_HANGING) || W(object + A_PATH)) return false;
    if (H(c + C_ICE) < m->v[MOVE_COST]) return false;
    if (!air && W(object + A_Y) < W(c + C_GROUND)) return false;
    if (H(current(s) + C_ACTION) == 0x1a) return false;
    Word flying = 1;
    if (m->v[MOVE_BESIDE]) {
        flying = 0;
        for (unsigned i = 0; i < cast->moves; ++i)
            if (cast->move[i].v[MOVE_BESIDE] != m->v[MOVE_BESIDE] || (int)i == x->who) flying |= (Word)W(NOTE(N_ALIVE + i));
    }
    if (flying) {
        if (CALL(F_FIND, SHOT_CLASS, 0xffff)) return false;
        for (unsigned i = 0; m->v[MOVE_BESIDE] && i < cast->moves; ++i) PW(NOTE(N_ALIVE + i), 0); /* ended by something else */
    }
    if (SH(VA(G_BUSY))) return false;
    /* The place of the power in the order of experience, from the game's own
     * test for it. For the first power it has another form as long as a plan
     * leaves it where it was. */
    const Word gate = (Word)W(VA(m->gate));
    const int tier = CALL(F_TIER, (Word)W(VA(G_EXPERIENCE))), need = m->v[MOVE_POWER] == 0 && gate >> 16 != 0x2848 ? 1 : (int16_t)gate;
    if (tier < need) return false;
    if (!m->v[MOVE_RANGE]) return true;
    /* The search asks for the current process, which is the player's. */
    return enemy_within(s, m->v[MOVE_RANGE]) != 0;
}

/* ---- Programs ------------------------------------------------------------ */

/* Behind the nearest enemy, on the floor there. */
static int32_t floor_near(Machine *s, Word a, bool *found)
{
    const int x = W(a + A_X) >> 8, z = W(a + A_Z) >> 8;
    const int32_t y = W(a + A_Y);
    int32_t best = 0x4001, floor = 0;
    Word p = (Word)W(VA(G_FLOOR));
    const int count = W(VA(G_FLOORS));
    for (int i = 0; i < count; ++i, p += 0xb8) {
        const int points = W(p + 12), far = z - W(p + 8), left = W(p);
        if (!byte_at(s, VA(G_FLOOR_ON) + (Word)i) || W(p + 0x94) & 0x300 || points <= 0 || (far < 0 ? -far : far) > 0x80) continue;
        if (x < left + SH(p + 0x10) || x > left + SH(p + 0x10 + 8 * (Word)(points - 1))) continue;
        Word at = p + 0x10;
        for (int n = points; x >= left + SH(at) && --n > 0;) at += 8;
        const int32_t height = (W(p + 4) + SH(at + 2)) * 256, d = height - y;
        if ((d < 0 ? -d : d) >= best) continue;
        best = d < 0 ? -d : d;
        floor = height;
    }
    *found = best <= 0x4000;
    return floor;
}
static void forward(Machine *s, Word a, int distance)
{
    CALL(F_OFFSET, a, (Word)distance, 0);
}
static void behind(Machine *s, Word frame, int distance)
{
    enum { RANGE = 592, WALL = 4, NEAREST = 16, FLOOR_BOUND = 0x20000 };
    const Word a = actor(s), c = current(s), enemy = enemy_within(s, RANGE);
    if (!enemy) return;
    const Word nearest = (Word)W(enemy + A_Y);
    const int32_t enemy_floor = W(W(c + C_ENEMY) ? CALL(F_NEAREST, 0) + C_GROUND : c + C_GROUND);
    CALL(F_FACE, a);
    const bool left = W(enemy + A_X) < W(a + A_X);
    int32_t y = (int32_t)nearest;
    if (enemy_floor - y >= 0 && enemy_floor - y <= FLOOR_BOUND) y = enemy_floor;
    else if (W(c + C_GROUND) - y >= 0 && W(c + C_GROUND) != NO_FLOOR) y = W(c + C_GROUND);
    PW(a + A_PATH_AT, W(enemy + A_PATH_AT));
    PW(a + A_X, W(enemy + A_X));
    PW(a + A_Z, W(enemy + A_Z));
    PW(a + A_Y, y);
    CALL(F_ROOM, enemy, frame + F_LEFT, frame + F_RIGHT);
    int room = W(frame + (left ? F_LEFT : F_RIGHT)) - WALL;
    if (distance < room) room = distance;
    if (room < 0) room = 0;
    forward(s, a, room);
    if (room < NEAREST) { /* in a corner: the enemy makes way */
        const int32_t was = W(enemy + A_X);
        forward(s, enemy, NEAREST - room);
        if ((was < W(enemy + A_X)) != left) forward(s, enemy, -2 * (NEAREST - room));
    }
    bool found;
    int32_t floor = floor_near(s, a, &found);
    if (!found) {
        PW(a + A_X, 2 * W(enemy + A_X) - W(a + A_X));
        floor = floor_near(s, a, &found);
    }
    if (!found) {
        PW(a + A_X, W(enemy + A_X));
        floor = floor_near(s, a, &found);
    }
    if (found) PW(a + A_Y, floor);
    CALL(F_FACE, a);
}

static void strike_once(Act *x, int32_t part)
{
    Machine *s = x->s;
    bool blocked;
    if (!W(NOTE(N_STRUCK)) && strike(x, record_of(x, part), &blocked)) PW(NOTE(N_STRUCK), blocked ? 2 : 1);
}
/* The game's jump calls this in every step in the air. */
static void jump_step(Act *x)
{
    Machine *s = x->s;
    const int32_t part = W(NOTE(N_RISING));
    if (W(actor(s) + A_YSPEED) < 0 && part >= 0) {
        strike_once(x, part);
        if (W(NOTE(N_BLOCKED_PULL)) && W(NOTE(N_STRUCK)) == 2) PW(actor(s) + A_GRAVITY, W(NOTE(N_BLOCKED_PULL)));
    }
    leave(x, 0);
}

static void vanish(Act *x, int step)
{
    Machine *s = x->s;
    CALL(F_EYE, 0);
    PH(VA(G_EYE_REQUEST), H(VA(G_EYE_REQUEST)) & ~1);
    PW(NOTE(N_VANISHED), W(NOTE(N_VANISHED)) + 1);
    const Word c = create(x, EFFECT_CLASS, ACT_VANISH, 0);
    if (!c) {
        undo_vanish(s);
        return;
    }
    PW(c + C_ARG, W(NOTE(N_VANISHED)));
    PW(c + C_ARG + 4, step);
}
static void undo_vanish(Machine *s)
{
    const Word c = player(s), a = (Word)W(c + C_ACTOR);
    PH(c + C_SEEN, H(c + C_SEEN) & ~STEALTH);
    PH(a + A_FLAGS, H(a + A_FLAGS) & ~0x4000);
    PW(a + A_RENDER, W(a + A_RENDER) & ~0x2000);
    for (Word i = 0; i < 6; i += 2) PH(a + A_ALPHA + i, 0x80);
    PH(VA(G_EYE_EFFECT), H(VA(G_EYE_EFFECT)) & ~1);
}
/* It lasts as long as it is paid for. Points that come in meanwhile are lost,
 * except when they fill the meter. */
static void vanish_process(Act *x)
{
    Machine *s = x->s;
    const Word c = player(s);
    const int32_t *step = x->cast->book[W(current(s) + C_ARG + 4)].v;
    switch (x->at) {
    case 0:
        PW(NOTE(N_ICE_LEFT), H(c + C_ICE));
        for (;;) {
            SLEEP(1, step[VANISH_EVERY]);
            if (W(NOTE(N_VANISHED)) != W(current(s) + C_ARG) || !(H(c + C_SEEN) & STEALTH)) break;
            int ice = H(c + C_ICE);
            if (ice < ICE_FULL && W(NOTE(N_ICE_LEFT)) < ice) ice = W(NOTE(N_ICE_LEFT));
            if (ice < step[VANISH_DRAIN]) {
                undo_vanish(s);
                break;
            }
            PH(c + C_ICE, ice - step[VANISH_DRAIN]);
            PW(NOTE(N_ICE_LEFT), ice - step[VANISH_DRAIN]);
        }
        GONE(2);
    }
}

static void quake_process(Act *x)
{
    Machine *s = x->s;
    const int32_t *step = x->cast->book[W(current(s) + C_ARG + 4)].v;
    int32_t *v = x->v;
    switch (x->at) {
    case 0:
        for (v[0] = 0; v[0] < step[QUAKE_COUNT]; ++v[0]) {
            PW(VA(G_SHAKE), W(VA(G_SHAKE)) - (v[0] & 1 ? -step[QUAKE_Y] : step[QUAKE_Y]));
            SLEEP(1, step[QUAKE_STEPS]);
        }
        PW(VA(G_SHAKE), 0);
        GONE(2);
    }
}

/* Whether the rope's projectile is still there. */
static bool rope_waits(Machine *s)
{
    const Word child = (Word)W(NOTE(N_ROPE_PENDING));
    Word at = VA(G_CONTROLLERS);
    for (int i = 0; child && i < 64; ++i) {
        at = (Word)W(at);
        if (!at) return false;
        if (at == child) return H(at + C_CLASS) == SHOT_CLASS;
    }
    return false;
}

static void action(Act *x)
{
    /* The loops that are open: which step, how often still, and which of its
     * lists. */
    enum { STEP, COUNT, SPEED_NOW, FOOT, FOOT_AT, FOOT_SIDE, FALLEN, POSED, DEPTH, OPEN, EACH = 3, MOST = 4 };
    Machine *s = x->s;
    int32_t *v = x->v;
    const Cast *cast = x->cast;
    const CastMove *m = &cast->move[x->who];
    const SoulStep *book = cast->book, *p = NULL;
    int32_t *top = NULL;
#define ENTER(list, count, which) \
    do { \
        top = &v[OPEN + EACH * v[DEPTH]++]; \
        top[0] = v[STEP]; \
        top[1] = (count); \
        top[2] = (which); \
        v[STEP] = (list); \
        goto step; \
    } while (0)
#define NEXT \
    do { \
        ++v[STEP]; \
        goto step; \
    } while (0)
    if (x->at) p = &book[v[STEP]];
    if (v[DEPTH]) top = &v[OPEN + EACH * (v[DEPTH] - 1)];
    const int32_t *q = p ? p->v : NULL;
    switch (x->at) {
    case 0:
        v[STEP] = m->v[MOVE_PROGRAM];
        v[FOOT] = -1;
    step:
        p = &book[v[STEP]];
        q = p->v;
        if (p->form == SOUL_NONE) goto list_end;
        if (p->form == DO_BEGIN) {
            const Word c = current(s), a = actor(s);
            PH(VA(G_LOCK), 1);
            PH(c + C_ACTION, SPECIAL);
            if (q[BEGIN_FACE]) CALL(F_BEGIN, a);
            else {
                CALL(F_STOP, a);
                PW(a + A_RENDER, W(a + A_RENDER) | 4);
                CALL(F_BUSY, a);
                PH(c + C_STATE, H(c + C_STATE) | 0x10);
                CALL(F_INPUT, a, VA(BUSY_INPUT));
            }
            PH(c + C_ICE, H(c + C_ICE) - m->v[MOVE_COST]);
            NEXT;
        }
        if (p->form == DO_END) goto end;
        if (p->form == DO_FACE || p->form == DO_TURN) {
            CALL(p->form == DO_FACE ? F_FACE : F_FLIP, actor(s));
            NEXT;
        }
        if (p->form == DO_COOLDOWN) {
            PW(NOTE(N_STAMP + x->who), clock(s));
            NEXT;
        }
        if (p->form == DO_SOUND) {
            play(x, q[SOUND_NAME]);
            NEXT;
        }
        if (p->form == DO_ANIMATE || p->form == DO_START) {
            v[FOOT] = -1;
            set_cursor(s, cast->animation[q[ANIMATE_ANIMATION]].at);
            if (p->form == DO_START) {
                CALL(F_RATE, (Word)q[ANIMATE_RATE]);
                NEXT;
            }
            DO(1, F_PLAY_PHASE, (Word)(q[ANIMATE_QUICK] && enemy_reacting(s) ? q[ANIMATE_QUICK] : q[ANIMATE_RATE]));
            NEXT;
        }
        if (p->form == DO_SHOW) {
            show(s, cast->animation[q[SHOW_ANIMATION]].at + 4 * (Word)q[SHOW_FRAME]);
            v[FOOT] = q[SHOW_FOOTSTEPS];
            v[FOOT_AT] = v[FOOT_SIDE] = 0;
            NEXT;
        }
        if (p->form == DO_NEXT) {
            for (int i = 0; i < q[COUNT_VALUE]; ++i) {
                advance(s);
                if (v[FOOT] < 0) continue;
                const int32_t *foot = book[v[FOOT]].v;
                if (++v[FOOT_AT] >= foot[FOOT_CYCLE]) v[FOOT_AT] = 0;
                if (v[FOOT_AT] != foot[FOOT_FIRST] && v[FOOT_AT] != foot[FOOT_SECOND]) continue;
                play(x, foot[v[FOOT_SIDE] ? FOOT_RIGHT : FOOT_LEFT]);
                v[FOOT_SIDE] ^= 1;
            }
            NEXT;
        }
        if (p->form == DO_FINISH) {
            DO(2, F_PLAY_PHASE, (Word)q[COUNT_VALUE]);
            NEXT;
        }
        if (p->form == DO_WAIT) {
            for (v[COUNT] = q[COUNT_VALUE]; v[COUNT]; --v[COUNT]) SLEEP(3, 1);
            NEXT;
        }
        if (p->form == DO_MOVE) {
            v[SPEED_NOW] = H(actor(s) + A_FLAGS) & LEFT ? -q[COUNT_VALUE] : q[COUNT_VALUE];
            CALL(F_SPEED, actor(s), (Word)v[SPEED_NOW]);
            NEXT;
        }
        if (p->form == DO_PASS) {
            PH(actor(s) + A_FLAGS, H(actor(s) + A_FLAGS) & ~LIT);
            if (m->moves) CALL(F_SPEED, actor(s), (Word)v[SPEED_NOW]);
            NEXT;
        }
        if (p->form == DO_STOP) {
            halt(s);
            NEXT;
        }
        if (p->form == DO_HOVER) {
            hover(s);
            NEXT;
        }
        if (p->form == DO_CARRY) {
            PW(NOTE(N_CARRY), 1);
            ENTER(q[CARRY_EVERY], q[CARRY_STEPS], 0);
        }
        if (p->form == DO_REPEAT) ENTER(q[REPEAT_STEPS], q[REPEAT_COUNT], 0);
        if (p->form == DO_STRIKE) ENTER(q[TRY_EVERY], q[TRY_STEPS], 0);
        if (p->form == DO_SINK) {
            /* From the air he falls on the curve of the animation first. */
            show(s, cast->animation[q[SINK_ANIMATION]].at);
            v[FALLEN] = 0;
            if (W(actor(s) + A_Y) < W(current(s) + C_GROUND)) {
                PW(actor(s) + A_YSPEED, q[SINK_SPEED]);
                PW(actor(s) + A_GRAVITY, q[SINK_GRAVITY]);
                for (v[COUNT] = 60; v[COUNT]; --v[COUNT]) {
                    SLEEP(4, 1);
                    ++v[FALLEN];
                    if (W(actor(s) + A_Y) >= W(current(s) + C_GROUND)) break;
                }
                halt(s);
                PW(actor(s) + A_GRAVITY, 0);
                PW(actor(s) + A_YSPEED, 0);
                PH(current(s) + C_AIRBORNE, 0);
            }
            v[COUNT] = cast->animation[q[SINK_ANIMATION]].frames - 1;
            if (v[FALLEN] > v[COUNT]) v[FALLEN] = v[COUNT];
            show(s, cast->animation[q[SINK_ANIMATION]].at + 4 * (Word)v[FALLEN]);
            for (v[COUNT] -= v[FALLEN]; v[COUNT]; --v[COUNT]) {
                SLEEP(5, 1);
                advance(s);
            }
            NEXT;
        }
        if (p->form == DO_RISE) {
            PW(NOTE(N_STRUCK), 0);
            show(s, cast->animation[q[RISE_ANIMATION]].at);
            for (v[COUNT] = cast->animation[q[RISE_ANIMATION]].frames - 1; v[COUNT] > 0; --v[COUNT]) {
                SLEEP(6, 1);
                advance(s);
                if (q[RISE_STRIKE] >= 0 && v[COUNT] <= cast->animation[q[RISE_ANIMATION]].frames - q[RISE_FROM]) strike_once(x, q[RISE_STRIKE]);
            }
            NEXT;
        }
        if (p->form == DO_LEAP) {
            if (q[LEAP_STEER]) CALL(F_INPUT, actor(s), VA(AIR_INPUT));
            PW(NOTE(N_RISING), q[LEAP_STRIKE]);
            PW(NOTE(N_BLOCKED_PULL), q[LEAP_BLOCKED]);
            PW(current(s) + C_EACH_STEP, q[LEAP_STRIKE] >= 0 ? act_start(ACT_JUMP, 0) : 0);
            more(x, 0, (Word)q[LEAP_RATE]);
            more(x, 1, (Word)-1);
            DO(7, F_JUMP, actor(s), (Word)q[LEAP_X], (Word)q[LEAP_Y], (Word)q[LEAP_GRAVITY]);
            PW(current(s) + C_EACH_STEP, 0);
            NEXT;
        }
        if (p->form == DO_BEHIND) {
            behind(s, x->frame, q[COUNT_VALUE]);
            NEXT;
        }
        if (p->form == DO_AFTERIMAGE) {
            static const uint8_t fields[] = {A_PATH, A_PATH_AT, A_X, A_Y, A_Z};
            for (Word i = 0; i < 5; ++i) PW(NOTE(N_AFTER + i), W(actor(s) + fields[i]));
            PW(NOTE(N_AFTER + 5), H(actor(s) + A_FLAGS));
            const Word c = create(x, PICTURE_CLASS, ACT_AFTERIMAGE, 0);
            if (c) PW(c + C_ARG + 4, v[STEP]);
            NEXT;
        }
        if (p->form == DO_QUAKE) {
            const Word c = create(x, PICTURE_CLASS, ACT_QUAKE, 0);
            if (c) PW(c + C_ARG + 4, v[STEP]);
            NEXT;
        }
        if (p->form == DO_SHAKE) {
            for (v[COUNT] = 0; v[COUNT] < 2 * q[SHAKE_COUNT]; ++v[COUNT]) {
                CALL(F_OFFSET, actor(s), (Word)(v[COUNT] & 1 ? -q[SHAKE_X] : q[SHAKE_X]), (Word)(v[COUNT] & 1 ? -q[SHAKE_Y] : q[SHAKE_Y]));
                for (v[FALLEN] = q[SHAKE_STEPS]; v[FALLEN]; --v[FALLEN]) SLEEP(8, 1);
            }
            NEXT;
        }
        if (p->form == DO_HOLD) {
            const Word c = current(s), child = create(x, SHOT_CLASS, ACT_HELD, 0);
            if (child) {
                PW(child + C_PARENT, W(c + C_PARENT));
                PW(child + C_ENEMY, W(c + C_ENEMY));
                PW(child + C_RECORD, 0);
                PW(child + C_ARG + 4, v[STEP]);
            }
            NEXT;
        }
        if (p->form == DO_THROW) {
            if (W(NOTE(N_HELD))) { /* what he holds goes first */
                PW(NOTE(N_HELD), HELD_LET_GO);
                for (v[COUNT] = 120; v[COUNT] && W(NOTE(N_HELD)); --v[COUNT]) SLEEP(9, 1);
            }
            const Word c = current(s), child = create(x, SHOT_CLASS, ACT_SHOT, q[THROW_PROJECTILE]);
            const int32_t rope = cast->shot[q[THROW_PROJECTILE]][SHOT_ROPE];
            if (rope >= 0) PW(NOTE(N_ROPE_PENDING), child);
            if (child) {
                PW(child + C_PARENT, W(c + C_PARENT));
                PW(child + C_ENEMY, W(c + C_ENEMY));
                PW(child + C_RECORD, 0);
                PW(child + C_ARG + 4, x->who);
            }
            if (rope < 0) NEXT;
            for (v[POSED] = 0; rope_waits(s);) {
                const int32_t *r = book[cast->shot[q[THROW_PROJECTILE]][SHOT_ROPE]].v;
                if (!v[POSED] && W(NOTE(N_ROPE_ENEMY)) && !W(NOTE(N_ROPE_TENSION))) {
                    show(s, cast->animation[r[ROPE_POSE]].at + 4 * (Word)r[ROPE_FRAME]);
                    v[POSED] = 1;
                }
                SLEEP(10, 1);
            }
            NEXT;
        }
        if (p->form == DO_EFFECT) {
            effect(x, actor(s), q[EFFECT_NAME], 0, q[EFFECT_Y], FRONT, ACT_EFFECT, 0);
            NEXT;
        }
        if (p->form == DO_VANISH) {
            vanish(x, v[STEP]);
            NEXT;
        }
        goto end;

    list_end:
        if (!v[DEPTH]) goto end;
        top = &v[OPEN + EACH * (v[DEPTH] - 1)];
        p = &book[top[0]];
        if (p->form == DO_REPEAT && --top[1] > 0) {
            v[STEP] = p->v[REPEAT_STEPS];
            goto step;
        }
        if (p->form == DO_CARRY) {
            if (W(NOTE(N_CARRY))) {
                SLEEP(11, 1);
                p = &book[top[0]];
                if (--top[1]) {
                    v[STEP] = p->v[CARRY_EVERY];
                    goto step;
                }
            }
            PW(NOTE(N_CARRY), 0);
        }
        if (p->form == DO_STRIKE && !top[2]) {
            bool blocked;
            if (strike(x, record_of(x, p->v[TRY_STRIKE]), &blocked)) {
                const int32_t after = p->v[blocked ? TRY_BLOCKED : TRY_HIT];
                top[2] = 1;
                if (after >= 0) {
                    v[STEP] = after;
                    goto step;
                }
            } else {
                SLEEP(12, 1);
                p = &book[top[0]];
                if (--top[1]) {
                    v[STEP] = p->v[TRY_EVERY];
                    goto step;
                }
            }
        }
        v[STEP] = top[0] + 1;
        --v[DEPTH];
        goto step;

    end:
        if (m->passes) PH(actor(s) + A_FLAGS, H(actor(s) + A_FLAGS) | LIT);
        if (m->moves) halt(s);
        PH(current(s) + C_AIRBORNE, 0);
        DO(13, F_EXIT, actor(s));
        /* The game has usually taken over by now. */
        PW(current(s) + C_CALLBACK, VA(F_CONTROL));
        CALL(F_INSTALL, current(s), VA(F_CONTROL));
        for (;;) DO(14, F_SWITCH, current(s) + 8);
    }
}
