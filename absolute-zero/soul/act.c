#include "fighters.h"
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
    G_NO_BLOCKS = 0xc0938, G_BLOCKED = 0x2ecd88,   /* the last contact was blocked */
    G_EXPERIENCE = 0x11200c,
    G_SOUND = 0x2c1188,     /* parameters for a sound */
    G_CONTROLLERS = 0x111eac, G_ACTORS = 0x111c98,
    G_FREE_CONTROLLERS = 0x111dc8, G_FREE_OBJECTS = 0x2d0e34,
    G_TEXTURES = 0x2e83f0, G_TEXTURE_MEMORY = 0xed940,
    G_CAMERA = 0x9a930, G_FOCAL = 0x9a8e8, G_SHAKE = 0x9a928,
    G_EYE_REQUEST = 0x2eccc6, G_EYE_EFFECT = 0xa5fa0,
    G_STATE = 0x2ece2c, G_STAGE_STATE = 0x2ece18,
    G_FLOORS = 0x290998, G_FLOOR = 0xc2568, G_FLOOR_ON = 0x1ae580,
    FORTRESS_BANK = 0x9e,
    G_FORTRESS_WEAPON_FILE = 0x2e83e4, /* file 0x23 */
    G_TRANSFERS = 0xa1050, G_HELD = 0xbf2ee, G_APART = 0x2e83e0, /* so many steps no body holds up another */ G_MONK_FILE = 0x1ae46c, G_STAGE = 0x9a910,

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
    F_BLOOD = 0x5ed88, F_HIGH_LAUNCH = 0x55364, F_MONK = 0x572c4, F_GRUNT_DROP = 0x57478,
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
enum { PLAYER_KIND = 4, ICE_FULL = 0xa6, STEALTH = 0x1000, FAR_BELOW = 0x7d0000 /* there the game says that there is no floor */, NO_FLOOR = 0x7fbc00 };

enum { HELD_NONE, HELD_SHOWN, HELD_LET_GO };
enum { OUT_OPEN, OUT_HIT, OUT_BLOCKED };

/* The instructions that all processes share, beside act.h's. */
enum { ACT_LEAVE = 0x40, ACT_NEXT = 0x58 };
enum { FIRST_TRANSFER = 3 }; /* in the game's table of actions */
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
    if (act_rival(s)) return fighters(s)->fighter[1].controller;
    return (Word)W(VA(G_PLAYER));
}
static Word player_actor(Machine *s)
{
    return (Word)W(player(s) + C_ACTOR);
}

static Word owner_file(Machine *s)
{
    return act_rival(s) ? (Word)W(player_actor(s) + A_FILE) : (Word)W(VA(G_FILE));
}

static Word target(Machine *s)
{
    return (Word)W(VA(G_PLAYER));
}

/* Calls that never wait. They have a stack of their own among the host's
 * (stage.c), since the ones of the game's processes are small. */
enum { CALL_STACK = 0x7f0000 };
static int32_t call(Machine *s, Word f, Word a, Word b, Word c, Word d)
{
    if (f == F_NEAREST && act_rival(s)) return (int32_t)target(s);
    const Word sp = s->cpu.r[29];
    if (sp <= VA(CALL_STACK - 0x10000) || sp > VA(CALL_STACK)) s->cpu.r[29] = VA(CALL_STACK);
    const int32_t result = (int32_t)stage_call(s, VA(f), a, b, c, d);
    s->cpu.r[29] = sp;
    return result;
}
/* What the next call finds as its fifth argument. */
static void fifth(Machine *s, Word value)
{
    put32(s, VA(CALL_STACK) - 64 + 0x10, value);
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
    x->to = VA(ACT_DISPATCH + ACT_LEAVE);
}

/* ---- Small things ------------------------------------------------------- */

static void play(Act *x, int name)
{
    Machine *s = x->s;
    if (name < 0 || (unsigned)(name & ~QUIET_STRIDE) >= x->cast->sounds) return;
    const CastSound *sound = &x->cast->sound[name & ~QUIET_STRIDE];
    unsigned pick = 0;
    while (pick + 1 < sound->count && (CALL(F_CHANCE, 1000u / (sound->count - pick)) & 0xffff) != HIT) ++pick;
    /* A step can draw from the same random stream as an attack. */
    if (name & QUIET_STRIDE) return;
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
/* The color that he is lit with, 0xrrggbb. */
static void tint(Machine *s, Word a, uint32_t rgb)
{
    for (Word i = 0; i < 3; ++i) PW(a + A_COLORS + 4 * i, (rgb >> (16 - 8 * i) & 0xff) * 0x01010101u);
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

/* Charge windows and cooldowns both use the move clock (60 Hz).
 * The controller's direction-history clock has a different origin. */
void act_press_punch(Machine *s, ActNotes *notes)
{
    notes->punch = clock(s);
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
enum { GRABS = 3, NARROW = 24 };
/* The game looks whether one box has a corner or the middle of the other in it.
 * A box that is wider than somebody and lower than him passes through him, so
 * it is also tried in pieces. */
static bool touches(Machine *s, Word record)
{
    if ((CALL(F_STRIKE, record, 0) & 0xffff) == HIT) return true;
    const int far = SH(record), width = SH(record + 4);
    bool hit = false;
    for (int at = 0; !hit && width > NARROW && at < width; at += NARROW) {
        PH(record, far - at);
        PH(record + 4, width - at < NARROW ? width - at : NARROW);
        hit = (CALL(F_STRIKE, record, 0) & 0xffff) == HIT;
    }
    PH(record, far);
    PH(record + 4, width);
    return hit;
}
static bool strike(Act *x, Word record, bool *blocked)
{
    Machine *s = x->s;
    /* The game's enemies block whatever they see coming, so a grab says that nobody can. */
    const bool grab = H(record + 12) == GRABS;
    const Word blocks = H(VA(G_NO_BLOCKS));
    if (grab) PH(VA(G_NO_BLOCKS), 1);
    const Word near = H(record + 10) & 0xff ? 0 : (Word)CALL(F_NEAREST, 0);
    const uint32_t health = near ? H(near + C_HEALTH) : 0;
    const bool hit = touches(s, record);
    if (near && hit && H(VA(G_BLOCKED)) && health) PH(near + C_HEALTH, health); /* the game takes at least one */
    if (grab) PH(VA(G_NO_BLOCKS), blocks);
    if (blocked) *blocked = hit && H(VA(G_BLOCKED));
    return hit;
}
static Word record_of(const Act *x, int32_t part)
{
    return (Word)x->cast->book[part].v[STRIKE_PLACE];
}

/* A strike of a motion. While he spins he may look away from the one he hits. */
static bool motion_strikes(Act *x, const int32_t *q, bool *blocked)
{
    Machine *s = x->s;
    const Word a = actor(s), behind = q[MOTION_BEHIND] ? LEFT : 0;
    PH(a + A_FLAGS, H(a + A_FLAGS) ^ behind);
    const bool hit = strike(x, record_of(x, q[MOTION_STRIKE]), blocked);
    PH(a + A_FLAGS, H(a + A_FLAGS) ^ behind);
    return hit;
}

static Word create(Act *x, int class, ActKind kind, int index)
{
    Machine *s = x->s;
    act_request(s, CONTROLLER_POOL);
    /* strike_test_volumes reserves class 700 for friendly projectiles. */
    if (class == SHOT_CLASS && act_rival(s)) class = 0x800;
    const Word child = (Word)CALL(F_CREATE, (Word)class, act_start(kind, (unsigned)index));
    fighter_child(s, child);
    return child;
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
static bool pooled(Machine *s, const KeptTexture *p)
{
    const Word slot = (Word)p->slot;
    return SH(VA(G_TEXTURES) + 16 * slot + 14) && word_at(s, VA(G_TEXTURE_MEMORY) + 4 * slot) == p->address;
}
static int texture(Machine *s, const CastEffect *e)
{
    const Word size = (Word)e->width << 16 | (Word)e->height;
    KeptTexture *pool = act_notes(s)->pool;
    for (int i = 0; e->keep && i < KEPT_TEXTURES; ++i) {
        KeptTexture *p = &pool[i];
        if (!p->slot || p->busy || p->size != size || !pooled(s, p)) continue;
        p->busy = true;
        return p->slot;
    }
    const int slot = CALL(F_TEXTURE, (Word)e->width, (Word)e->height);
    for (int i = 0; e->keep && slot >= 0 && i < KEPT_TEXTURES; ++i) {
        KeptTexture *p = &pool[i];
        if (p->slot && (p->busy || pooled(s, p))) continue;
        p->slot = slot;
        p->address = word_at(s, VA(G_TEXTURE_MEMORY) + 4 * (Word)slot);
        p->size = size;
        p->busy = true;
        break;
    }
    return slot;
}
static void texture_back(Machine *s, const CastEffect *e, int slot)
{
    for (int i = 0; e->keep && i < KEPT_TEXTURES; ++i) {
        KeptTexture *p = &act_notes(s)->pool[i];
        if (p->slot != slot || !p->busy) continue;
        p->busy = false;
        return;
    }
    CALL(F_TEXTURE_FREE, (Word)slot);
}

static void effect_process(Act *x, bool marker)
{
    enum { SLOT, ACTOR, BEAT, MISSES };
    Machine *s = x->s;
    int32_t *v = x->v;
    const Word c = current(s), file = owner_file(s);
    const CastEffect *e = &x->cast->effect[W(c + 0x700) - 1];
    const Word a = (Word)v[ACTOR];
    switch (x->at) {
    case 0:
        v[SLOT] = texture(s, e);
        if (v[SLOT] < 0) goto gone;
        {
            const int palette = CALL(F_PALETTE, e->palette, 0x100, 0);
            if (palette >= 0) act_request(s, ACTOR_POOL);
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
            v[BEAT] = act_notes(s)->beat;
            v[MISSES] = 0;
            for (;;) {
                const Word target = (Word)act_notes(s)->target, on = target ? (Word)W(target + C_ACTOR) : 0;
                if (!on) break;
                const int32_t *h = x->cast->book[x->cast->shot[x->who][SHOT_HOMING]].v;
                PW((Word)v[ACTOR] + A_X, W(on + A_X) + h[HOMING_MARKER_X] * 256);
                PW((Word)v[ACTOR] + A_Y, W(on + A_Y) + h[HOMING_MARKER_Y] * 256);
                PW((Word)v[ACTOR] + A_Z, W(on + A_Z));
                SLEEP(1, 1);
                if (act_notes(s)->beat != v[BEAT]) {
                    v[BEAT] = act_notes(s)->beat;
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
    const Word stamp = (Word)act_notes(s)->stamp[x->who], punch = (Word)act_notes(s)->punch;
    if (m->v[MOVE_COOLDOWN] && stamp && now - stamp < (Word)m->v[MOVE_COOLDOWN]) return false;
    if (m->v[MOVE_HELD] && (!punch || now - punch < (Word)m->v[MOVE_HELD])) return false;
    const Word object = (Word)W(c + C_ACTOR);
    const bool above_ground = W(object + A_Y) < W(c + C_GROUND), air = m->v[MOVE_AIR] || m->v[MOVE_AIR_ONLY];
    if (!air && W(player_actor(s) + A_YSPEED) > 0xb4782) return false;
    if (SH(c + C_HANGING) || W(object + A_PATH)) return false;
    if (H(c + C_ICE) < m->v[MOVE_COST]) return false;
    if (above_ground ? !air : m->v[MOVE_AIR_ONLY]) return false;
    if (H(current(s) + C_ACTION) == 0x1a) return false;
    Word flying = 1;
    if (m->v[MOVE_BESIDE]) {
        flying = 0;
        for (unsigned i = 0; i < cast->moves; ++i)
            if (cast->move[i].v[MOVE_BESIDE] != m->v[MOVE_BESIDE] || (int)i == x->who) flying |= (Word)act_notes(s)->alive[i];
    }
    if (flying) {
        if (CALL(F_FIND, act_rival(s) ? 0x800 : SHOT_CLASS, 0xffff)) return false;
        for (unsigned i = 0; m->v[MOVE_BESIDE] && i < cast->moves; ++i) act_notes(s)->alive[i] = 0; /* ended by something else */
    }
    if (act_rival(s)) return !m->v[MOVE_RANGE] || enemy_within(s, m->v[MOVE_RANGE]);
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

/* A command may stand twice, once for the ground and once for the air: whether
 * this is the other one. */
static bool elsewhere(Act *x, int move)
{
    Machine *s = x->s;
    const Cast *cast = x->cast;
    bool two = false;
    for (unsigned i = 0; i < cast->moves; ++i) two |= cast->move[i].v[MOVE_AIR_ONLY];
    if (!two) return false;
    const Word c = player(s);
    const int32_t *v = cast->move[move].v;
    return W((Word)W(c + C_ACTOR) + A_Y) < W(c + C_GROUND) ? !v[MOVE_AIR] && !v[MOVE_AIR_ONLY] : v[MOVE_AIR_ONLY];
}

/* ---- Programs ------------------------------------------------------------ */

/* Behind the nearest enemy, on the floor there. */
static int32_t floor_within(Machine *s, Word a, int32_t most, bool *found)
{
    const int x = W(a + A_X) >> 8, z = W(a + A_Z) >> 8;
    const int32_t y = W(a + A_Y);
    int32_t best = most + 1, floor = 0;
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
    *found = best <= most;
    return floor;
}
static int32_t floor_near(Machine *s, Word a, bool *found)
{
    return floor_within(s, a, 0x4000, found);
}
/* Where he will land. The game knows the ground only while somebody touches it. */
static int32_t ground_of(Machine *s)
{
    const int32_t ground = W(current(s) + C_GROUND);
    if (ground < FAR_BELOW) return ground;
    bool found;
    const int32_t floor = floor_near(s, actor(s), &found);
    return found ? floor : ground;
}
/* How high he flies above the floor, or above the last one that was below him. */
static int32_t flies_at(Machine *s)
{
    enum { DEEPEST = 0x28000 }; /* 320 dots */
    bool found;
    const int32_t floor = floor_within(s, actor(s), DEEPEST, &found);
    if (found) act_notes(s)->floor = floor;
    return act_notes(s)->floor - W(actor(s) + A_Y);
}
static bool on_ground(Machine *s)
{
    return W(actor(s) + A_Y) >= ground_of(s) - 256; /* half a dot is lost in the speeds */
}
static void forward(Machine *s, Word a, int distance)
{
    CALL(F_OFFSET, a, (Word)distance, 0);
}
static void behind(Machine *s, Word frame, int distance, bool turns)
{
    enum { RANGE = 592, WALL = 4, NEAREST = 16, FLOOR_BOUND = 0x20000 };
    const Word a = actor(s), c = current(s), enemy = enemy_within(s, RANGE);
    if (!enemy) return;
    const Word nearest = (Word)W(enemy + A_Y);
    const int looked = H(a + A_FLAGS) & LEFT;
    const int32_t enemy_floor = W((Word)CALL(F_NEAREST, 0) + C_GROUND);
    CALL(F_FACE, a);
    bool left = W(enemy + A_X) < W(a + A_X); /* where he goes from the enemy */
    const bool ahead = distance < 0; /* he stays on his side */
    if (ahead) {
        distance = -distance;
        left = !left;
    }
    int32_t y = (int32_t)nearest;
    if (enemy_floor - y >= 0 && enemy_floor - y <= FLOOR_BOUND) y = enemy_floor;
    else if (W(c + C_GROUND) - y >= 0 && W(c + C_GROUND) < FAR_BELOW) y = W(c + C_GROUND);
    PW(a + A_PATH_AT, W(enemy + A_PATH_AT));
    PW(a + A_X, W(enemy + A_X));
    PW(a + A_Z, W(enemy + A_Z));
    PW(a + A_Y, y);
    CALL(F_ROOM, enemy, frame + F_LEFT, frame + F_RIGHT);
    int room = W(frame + (left ? F_LEFT : F_RIGHT)) - WALL;
    if (distance < room) room = distance;
    if (room < 0) room = 0;
    forward(s, a, ahead ? -room : room);
    if (room < NEAREST && room < distance) { /* in a corner: the enemy makes way */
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
    if (!turns && (H(a + A_FLAGS) & LEFT) != looked) CALL(F_FLIP, a);
}

/* Over the nearest enemy, so that a leap comes down on him. */
static void above(Machine *s, int height)
{
    enum { RANGE = 592, BACK = 24 };
    const Word a = actor(s), enemy = enemy_within(s, RANGE);
    if (!enemy) return;
    const int32_t ground = W((Word)CALL(F_NEAREST, 0) + C_GROUND), y = W(enemy + A_Y);
    PW(a + A_PATH_AT, W(enemy + A_PATH_AT));
    PW(a + A_X, W(enemy + A_X));
    PW(a + A_Z, W(enemy + A_Z));
    PW(a + A_Y, (ground < NO_FLOOR && ground > y ? ground : y) - height * 256);
    forward(s, a, -BACK); /* a strike reaches only what is ahead */
}

static void strike_once(Act *x, int32_t part)
{
    Machine *s = x->s;
    bool blocked;
    if (!act_notes(s)->struck && strike(x, record_of(x, part), &blocked)) act_notes(s)->struck = blocked ? 2 : 1;
}
/* The game's jump calls this in every step in the air. */
static void jump_step(Act *x)
{
    Machine *s = x->s;
    const int32_t *q = x->cast->book[act_notes(s)->leap - 1].v;
    const Word a = actor(s);
    const bool rising = W(a + A_YSPEED) < 0;
    if (q[LEAP_WHEN] == WHEN_ALWAYS || rising == (q[LEAP_WHEN] == WHEN_RISING)) {
        const bool before = act_notes(s)->struck != 0;
        strike_once(x, q[LEAP_STRIKE]);
        if (q[LEAP_BLOCKED] && act_notes(s)->struck == 2) PW(a + A_GRAVITY, q[LEAP_BLOCKED]);
        if (!before && act_notes(s)->struck && (q[LEAP_BACK_X] || q[LEAP_BACK_Y])) {
            CALL(F_SPEED, a, (Word)(H(a + A_FLAGS) & LEFT ? -q[LEAP_BACK_X] : q[LEAP_BACK_X]));
            PW(a + A_YSPEED, q[LEAP_BACK_Y]);
        }
    }
    leave(x, 0);
}

static void vanish(Act *x, int step)
{
    Machine *s = x->s;
    CALL(F_EYE, 0);
    PH(VA(G_EYE_REQUEST), H(VA(G_EYE_REQUEST)) & ~1);
    act_notes(s)->vanished++;
    const Word c = create(x, EFFECT_CLASS, ACT_VANISH, 0);
    if (!c) {
        undo_vanish(s);
        return;
    }
    PW(c + C_ARG, act_notes(s)->vanished);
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
/* The step that a process belongs to. The game uses the same place for the
 * actors that it makes, so it has to be noted at once. */
static const int32_t *own_step(Act *x)
{
    enum { OWN = STATE - 1 };
    Machine *s = x->s;
    if (!x->at) x->v[OWN] = W(current(s) + C_ARG + 4);
    return x->cast->book[x->v[OWN]].v;
}

/* It lasts as long as it is paid for. Points that come in meanwhile are lost,
 * except when they fill the meter. */
static void vanish_process(Act *x)
{
    Machine *s = x->s;
    const Word c = player(s);
    const int32_t *step = own_step(x);
    switch (x->at) {
    case 0:
        act_notes(s)->ice_left = H(c + C_ICE);
        for (;;) {
            SLEEP(1, step[VANISH_EVERY]);
            if (act_notes(s)->vanished != W(current(s) + C_ARG) || !(H(c + C_SEEN) & STEALTH)) break;
            int ice = H(c + C_ICE);
            if (ice < ICE_FULL && act_notes(s)->ice_left < ice) ice = act_notes(s)->ice_left;
            if (ice < step[VANISH_DRAIN]) {
                undo_vanish(s);
                break;
            }
            PH(c + C_ICE, ice - step[VANISH_DRAIN]);
            act_notes(s)->ice_left = ice - step[VANISH_DRAIN];
        }
        GONE(2);
    }
}

static void quake_process(Act *x)
{
    Machine *s = x->s;
    const int32_t *step = own_step(x);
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

static void say(Act *x, const int32_t *sound, int32_t step) /* its name, when, and how often */
{
    const int32_t late = step + 1 - sound[1];
    if (sound[0] >= 0 && (!late || (late > 0 && sound[2] && late % sound[2] == 0))) play(x, sound[0]);
}

/* The game lets nobody touch an actor with this mark. */
enum { UNTOUCHED = 0x100 };
static void shield_process(Act *x)
{
    enum { WHICH, COUNT, WAS_LIT };
    Machine *s = x->s;
    int32_t *v = x->v;
    const int32_t *step = own_step(x), *blink = step[SHIELD_BLINK] < 0 ? NULL : x->cast->book[step[SHIELD_BLINK]].v;
    const Word a = player(s) ? player_actor(s) : 0;
    switch (x->at) {
    case 0:
        v[WHICH] = act_notes(s)->shield;
        v[WAS_LIT] = H(a + A_FLAGS) & LIT;
        for (v[COUNT] = 0; v[COUNT] < step[SHIELD_STEPS]; ++v[COUNT]) {
            if (!a || !H(player(s) + C_HEALTH) || act_notes(s)->shield != v[WHICH]) break;
            PW(a + A_RENDER, W(a + A_RENDER) | UNTOUCHED);
            if (blink) {
                const bool on = !(v[COUNT] / blink[BLINK_STEPS] & 1);
                PH(a + A_FLAGS, on ? H(a + A_FLAGS) & ~LIT : H(a + A_FLAGS) | v[WAS_LIT]);
                tint(s, a, on ? (uint32_t)blink[BLINK_COLOR] : 0x808080);
            }
            say(x, &step[SHIELD_SOUND], v[COUNT]);
            SLEEP(1, 1);
        }
        if (a && act_notes(s)->shield == v[WHICH]) {
            PW(a + A_RENDER, W(a + A_RENDER) & ~UNTOUCHED);
            if (blink) {
                tint(s, a, 0x808080);
                PH(a + A_FLAGS, H(a + A_FLAGS) | v[WAS_LIT]);
            }
        }
        GONE(2);
    }
}

/* Whether the rope's projectile is still there. */
static bool rope_waits(Machine *s)
{
    const Word child = (Word)act_notes(s)->rope_pending;
    Word at = VA(G_CONTROLLERS);
    for (int i = 0; child && i < 64; ++i) {
        at = (Word)W(at);
        if (!at) return false;
        if (at == child) return H(at + C_CLASS) == (act_rival(s) ? 0x800 : SHOT_CLASS);
    }
    return false;
}

/* ---- Motions ------------------------------------------------------------- */

/* A motion counts in ticks, two for each step. If its poses end between two
 * steps, the next motion begins with the tick that is left over. */
enum { M_POSE, M_LEFT, M_TICK, M_PICTURE, M_X, M_Y, M_GRAVITY, M_LATE, M_SUM_X, M_SUM_Y, M_AIM, M_WORDS };
enum { MOTION_OVER, MOTION_GOES, MOTION_STRIKES };

/* What to add to each tick's way so that the motion ends as far from the
 * nearest enemy in front of him as it wants, or that it is there by the tick
 * in which it wants to be. */
static int32_t motion_aim(Act *x, const int32_t *q)
{
    enum { RANGE = 320, MOST_OFF = 200 * 256 };
    Machine *s = x->s;
    const Word a = actor(s), enemy = q[MOTION_AIM] == SAME ? 0 : enemy_within(s, RANGE);
    if (!enemy) return 0;
    const bool left = H(a + A_FLAGS) & LEFT;
    int32_t way = 0, speed = 0, ticks = 0, side = 1;
    for (const SoulStep *p = &x->cast->book[q[MOTION_POSES]]; p->form != SOUL_NONE; ++p) {
        if (p->v[POSE_TURN]) side = -side;
        if (p->v[POSE_X] != SAME) speed = side * p->v[POSE_X];
        const int32_t rest = q[MOTION_AIM_TICKS] ? q[MOTION_AIM_TICKS] - ticks : p->v[POSE_TICKS];
        const int32_t takes = rest < p->v[POSE_TICKS] ? rest : p->v[POSE_TICKS];
        way += side * p->v[POSE_SHIFT_X] + takes * (speed / 128);
        ticks += takes;
    }
    const int32_t between = left ? W(a + A_X) - W(enemy + A_X) : W(enemy + A_X) - W(a + A_X);
    int32_t off = between + q[MOTION_AIM] - way;
    if (between < 0 || !ticks) return 0;
    if (off > MOST_OFF) off = MOST_OFF;
    if (off < -MOST_OFF) off = -MOST_OFF;
    return (left ? -off : off) / ticks * 128;
}

/* The game slows and pushes the player and his enemies when they are close. This lets that be, for all of
 * them, as its own slides and throws do. A step at a time, so that it ends with the move or the flight. */
static void apart(Machine *s)
{
    enum { NOW_AND_NEXT = 2 };
    if (SH(VA(G_APART)) < NOW_AND_NEXT) PH(VA(G_APART), NOW_AND_NEXT);
}

/* How fast he has to rise so that he is so high when he reaches the enemy in front of him. */
static int32_t motion_climb(Act *x, const int32_t *q, int32_t rises)
{
    enum { RANGE = 320, NEAREST = 40 * 512 };
    Machine *s = x->s;
    const Word a = actor(s), enemy = q[MOTION_CLIMBS] ? enemy_within(s, RANGE) : 0;
    const int32_t speed = x->cast->book[q[MOTION_POSES]].v[POSE_X];
    if (!enemy || speed == SAME || speed <= 0) return rises;
    int32_t between = W(enemy + A_X) - W(a + A_X);
    if (H(a + A_FLAGS) & LEFT) between = -between;
    if (between <= 0) return rises;
    return -(int32_t)((int64_t)q[MOTION_CLIMBS] * 512 * speed / (between < NEAREST ? NEAREST : between));
}

/* Whether he has reached somebody in front of him who doesn't block. */
static bool meets(Machine *s, int32_t near)
{
    enum { BLOCKS = 0x700 };
    const Word enemy = enemy_within(s, near);
    if (!enemy) return false;
    for (Word at = (Word)W(VA(G_CONTROLLERS)); at; at = (Word)W(at))
        if ((Word)W(at + C_ACTOR) == enemy) return H(at + C_ACTION) != BLOCKS;
    return false;
}

/* The next step of it. */
static int motion_step(Act *x, int32_t *n, const int32_t *q)
{
    Machine *s = x->s;
    const SoulStep *book = x->cast->book;
    const Word a = actor(s), c = current(s);
    const int32_t before = n[M_TICK];
    const int ticks = 2 + n[M_LATE];
    enum { FAR_UP = 80, FALLS_TO_DEATH = 0x240000 /* watch_player_fall's 0x180000, as a way of three steps */ };
    /* Somebody who comes down keeps his last picture until he is there. */
    const bool falls = q[MOTION_LANDS] && ground_of(s) < FAR_BELOW && !on_ground(s);
    int k = 0;
    for (; k < ticks; ++k) {
        const int32_t *p = book[n[M_POSE]].v;
        const bool over = !n[M_LEFT] && book[n[M_POSE]].form == SOUL_NONE;
        if (over && (!falls || n[M_Y] <= 0)) break;
        if (!n[M_LEFT] && !over) {
            if (p[POSE_TURN]) CALL(F_FLIP, a);
            if (p[POSE_X] != SAME) n[M_X] = H(a + A_FLAGS) & LEFT ? -p[POSE_X] : p[POSE_X];
            if (p[POSE_Y] != SAME) n[M_Y] = n[M_POSE] == q[MOTION_POSES] ? motion_climb(x, q, p[POSE_Y]) : p[POSE_Y];
            if (p[POSE_GRAVITY] != SAME) n[M_GRAVITY] = p[POSE_GRAVITY];
            if (p[POSE_SHIFT_X] || p[POSE_SHIFT_Y]) CALL(F_OFFSET, a, (Word)p[POSE_SHIFT_X], (Word)p[POSE_SHIFT_Y]);
            if (p[POSE_SHIFT_Y] < -FAR_UP) PW(a + A_DRAWN + 4, W(a + A_Y)); /* he appears there, whatever lies between */
            play(x, p[POSE_SOUND]);
            n[M_LEFT] = p[POSE_TICKS];
            if (p[POSE_PICTURE] != SOUL_NONE) n[M_PICTURE] = p[POSE_PICTURE];
        }
        if (k == ticks - 2 && n[M_PICTURE]) {
            show(s, (Word)n[M_PICTURE]);
            n[M_PICTURE] = 0;
        }
        n[M_SUM_X] += n[M_X] + n[M_AIM];
        n[M_SUM_Y] += n[M_Y];
        n[M_Y] += n[M_GRAVITY];
        ++n[M_TICK];
        if (!over && !--n[M_LEFT]) ++n[M_POSE];
    }
    if (k <= n[M_LATE]) {
        if (k) n[M_LATE] = 0;
        return MOTION_OVER;
    }
    n[M_LATE] = ticks - k;
    int32_t down = n[M_SUM_Y];
    const int32_t below = (q[MOTION_LANDS] && down > 0 ? ground_of(s) : W(c + C_GROUND)) - W(a + A_Y);
    if (q[MOTION_NEAR] && n[M_SUM_X]) { /* the enemy's body stops him */
        const Word enemy = enemy_within(s, 592);
        const int way = n[M_SUM_X] < 0 ? -1 : 1;
        const int32_t room = enemy ? (W(enemy + A_X) - W(a + A_X)) * way - q[MOTION_NEAR] * 512 : 0;
        if (enemy && room > -q[MOTION_NEAR] * 512 && n[M_SUM_X] * way / 128 > room) n[M_SUM_X] = room > 0 ? room * 128 * way : 0;
    }
    if (q[MOTION_PASSES]) PH(a + A_FLAGS, H(a + A_FLAGS) & ~LIT);
    if (!q[MOTION_NEAR]) apart(s);
    PW(a + A_XSPEED, n[M_SUM_X] / 3 * 2);
    if (down || below > 0) {
        if (q[MOTION_LANDS] && down > 0 && down / 128 >= below) down = below > 0 ? below * 128 : 0;
        if (down > FALLS_TO_DEATH) { /* some stages take a speed above this for a fall into a pit */
            PW(a + A_Y, W(a + A_Y) + (down - FALLS_TO_DEATH) / 128);
            down = FALLS_TO_DEATH;
        }
        PW(a + A_GRAVITY, 0);
        PW(a + A_YSPEED, down / 3 * 2);
        PH(c + C_AIRBORNE, H(c + C_AIRBORNE) + 1);
    }
    n[M_SUM_X] = n[M_SUM_Y] = 0;
    return q[MOTION_STRIKE] >= 0 && before < q[MOTION_FROM] + q[MOTION_TICKS] && n[M_TICK] > q[MOTION_FROM] ? MOTION_STRIKES : MOTION_GOES;
}

static void action(Act *x)
{
    /* The loops that are open: which step, how often still, and which of its
     * lists. */
    enum { STEP, COUNT, SPEED_NOW, FOOT, FOOT_AT, FOOT_SIDE, FALLEN, POSED, DEPTH, OPEN, EACH = 3, MOST = 4, MOTION = OPEN + EACH * MOST };
    _Static_assert((int)MOTION + (int)M_WORDS <= (int)STATE, "a motion has to fit");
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
        if (v[STEP] < 0) goto list_end; /* a list that isn't there */
        p = &book[v[STEP]];
        q = p->v;
        if (p->form == SOUL_NONE) goto list_end;
        if (p->form == DO_BEGIN) {
            const Word c = current(s), a = actor(s);
            if (!act_rival(s)) PH(VA(G_LOCK), 1);
            act_notes(s)->sway = 0;
            act_notes(s)->sway_about = 0;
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
            act_notes(s)->stamp[x->who] = clock(s);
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
                play(x, foot[v[FOOT_SIDE] ? FOOT_RIGHT : FOOT_LEFT] | QUIET_STRIDE);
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
            act_notes(s)->carry = 1;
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
            act_notes(s)->struck = 0;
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
            /* One that begins on the ground may follow a `rise` that has hit. */
            if (q[LEAP_WHEN] != WHEN_RISING) act_notes(s)->struck = 0;
            act_notes(s)->leap = v[STEP] + 1;
            PW(current(s) + C_EACH_STEP, q[LEAP_STRIKE] >= 0 ? act_start(ACT_JUMP, 0) : 0);
            more(x, 0, (Word)q[LEAP_RATE]);
            more(x, 1, (Word)-1);
            /* The game's jump counts `x` away from the nearest enemy; `forward` is where he looks. */
            v[SPEED_NOW] = q[LEAP_X];
            if (q[LEAP_FORWARD]) v[SPEED_NOW] = ((uint16_t)CALL(F_SIDE, current(s)) == 0x8000) == !!(H(actor(s) + A_FLAGS) & LEFT) ? q[LEAP_FORWARD] : -q[LEAP_FORWARD];
            DO(7, F_JUMP, actor(s), (Word)v[SPEED_NOW], (Word)q[LEAP_Y], (Word)q[LEAP_GRAVITY]);
            PW(current(s) + C_EACH_STEP, 0);
            NEXT;
        }
        if (p->form == DO_BEHIND) {
            behind(s, x->frame, q[BEHIND_DISTANCE], q[BEHIND_TURNS]);
            if (q[BEHIND_HEIGHT]) {
                PW(actor(s) + A_Y, W(actor(s) + A_Y) - q[BEHIND_HEIGHT] * 256);
                hover(s);
            }
            NEXT;
        }
        if (p->form == DO_ABOVE) {
            above(s, q[COUNT_VALUE]);
            NEXT;
        }
        if (p->form == DO_STEER) {
            /* The pad's directions, as the game reads them. */
            enum { UP = 0x1000, RIGHT = 0x2000, DOWN = 0x4000, TO_LEFT = 0x8000 };
            const int pad = act_rival(s) ? fighters(s)->fighter[1].pad : H(VA(G_HELD));
            const Word a = actor(s);
            const int32_t height = flies_at(s);
            CALL(F_SPEED, a, (Word)(pad & RIGHT ? q[STEER_X] : pad & TO_LEFT ? -q[STEER_X] : 0));
            int32_t sinks = (pad & UP || q[STEER_CLIMB]) && height < q[STEER_CEILING] * 256 ? -q[STEER_Y] : pad & DOWN && height > q[STEER_Y] * 2 ? q[STEER_Y] : 0;
            if (sinks || pad & (UP | DOWN)) {
                act_notes(s)->sway = 0;
                act_notes(s)->sway_about = height - q[STEER_ABOUT] * 256;
            } else if (q[STEER_LIFT] || q[STEER_SINK]) { /* two ticks: drawn up when he is lower than there, and down when he is higher */
                int32_t sway = act_notes(s)->sway, at = height - act_notes(s)->sway_about;
                for (int tick = 0; tick < 2; ++tick) {
                    sway += at < q[STEER_ABOUT] * 256 ? -q[STEER_LIFT] : q[STEER_SINK];
                    at -= sway;
                    sinks += sway;
                }
                act_notes(s)->sway = sway;
                sinks = sinks / 3 * 256; /* a speed is a way of three steps */
            }
            PW(a + A_YSPEED, sinks);
            NEXT;
        }
        if (p->form == DO_SHIELD) {
            const Word c = create(x, EFFECT_CLASS, ACT_SHIELD, 0);
            act_notes(s)->shield++;
            if (c) PW(c + C_ARG + 4, v[STEP]);
            NEXT;
        }
        if (p->form == DO_HURT) {
            const Word enemy = (Word)act_notes(s)->stricken;
            if (enemy && H(enemy + C_HEALTH) && (H(enemy + C_STATE) & 4 || ((Word)W(enemy + C_START) >= act_start(ACT_REACTION, 0) && (Word)W(enemy + C_START) < act_start(ACT_REACTION, REACTIONS_MOST)))) {
                PH(x->frame + F_LEFT, q[HURT_DAMAGE]);
                CALL(F_DAMAGE, enemy, x->frame + F_LEFT);
            }
            NEXT;
        }
        if (p->form == DO_AFTERIMAGE) {
            static const uint8_t fields[] = {A_PATH, A_PATH_AT, A_X, A_Y, A_Z};
            for (Word i = 0; i < 5; ++i) act_notes(s)->after[i] = W(actor(s) + fields[i]);
            act_notes(s)->after[5] = H(actor(s) + A_FLAGS);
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
            if (act_notes(s)->held) { /* what he holds goes first */
                act_notes(s)->held = HELD_LET_GO;
                for (v[COUNT] = 120; v[COUNT] && act_notes(s)->held; --v[COUNT]) SLEEP(9, 1);
            }
            const Word c = current(s), child = create(x, SHOT_CLASS, ACT_SHOT, q[THROW_PROJECTILE]);
            const int32_t rope = cast->shot[q[THROW_PROJECTILE]][SHOT_ROPE];
            act_notes(s)->outcome = OUT_OPEN;
            if (rope >= 0) act_notes(s)->rope_pending = child;
            if (child) {
                PW(child + C_PARENT, W(c + C_PARENT));
                PW(child + C_ENEMY, W(c + C_ENEMY));
                PW(child + C_RECORD, 0);
                PW(child + C_ARG + 4, x->who);
            }
            if (rope < 0 || !book[rope].v[ROPE_WAITS]) NEXT;
            for (v[POSED] = 0; rope_waits(s);) {
                const int32_t *r = book[cast->shot[q[THROW_PROJECTILE]][SHOT_ROPE]].v;
                if (!v[POSED] && act_notes(s)->rope_enemy && !act_notes(s)->rope_tension) {
                    show(s, cast->animation[r[ROPE_POSE]].at + 4 * (Word)r[ROPE_FRAME]);
                    v[POSED] = 1;
                }
                SLEEP(10, 1);
            }
            NEXT;
        }
        if (p->form == DO_EFFECT) {
            effect(x, actor(s), q[EFFECT_NAME], H(actor(s) + A_FLAGS) & LEFT ? -q[EFFECT_X] : q[EFFECT_X], q[EFFECT_Y], FRONT, ACT_EFFECT, 0);
            NEXT;
        }
        if (p->form == DO_VANISH) {
            vanish(x, v[STEP]);
            NEXT;
        }
        if (p->form == DO_MOTION) {
            v[MOTION + M_POSE] = q[MOTION_POSES];
            v[MOTION + M_LEFT] = v[MOTION + M_TICK] = v[COUNT] = 0; /* COUNT: whether it has struck */
            v[MOTION + M_AIM] = motion_aim(x, q);
            for (;;) {
                v[FALLEN] = motion_step(x, &v[MOTION], q);
                if (v[FALLEN] == MOTION_OVER) break;
                if (q[MOTION_UNTIL] == UNTIL_ROPE && !rope_waits(s)) break;
                if (q[MOTION_UNTIL] == UNTIL_PROJECTILE && act_notes(s)->outcome) {
                    const int32_t then = q[act_notes(s)->outcome == OUT_BLOCKED ? MOTION_BLOCKED : MOTION_HIT];
                    act_notes(s)->outcome = OUT_OPEN;
                    if (then >= 0) {
                        halt(s);
                        v[MOTION + M_LATE] = 0;
                        ENTER(then, 0, 0);
                    }
                }
                if (q[MOTION_MEETS] && q[MOTION_HIT] >= 0 && meets(s, q[MOTION_MEETS])) { /* what follows is his strike */
                    halt(s);
                    v[MOTION + M_LATE] = 0;
                    ENTER(q[MOTION_HIT], 0, 0);
                }
                bool blocked;
                if (v[FALLEN] == MOTION_STRIKES && !v[COUNT] && motion_strikes(x, q, &blocked)) {
                    v[COUNT] = 1;
                    const int32_t after = q[blocked ? MOTION_BLOCKED : MOTION_HIT];
                    if (after >= 0) {
                        halt(s);
                        PW(actor(s) + A_YSPEED, 0);
                        v[MOTION + M_LATE] = 0;
                        ENTER(after, 0, 0);
                    }
                }
                SLEEP(15, 1);
                if (q[MOTION_LANDS] && v[MOTION + M_Y] > 0 && on_ground(s)) goto landed;
            }
            PW(actor(s) + A_XSPEED, 0);
            PW(actor(s) + A_YSPEED, 0);
            if (q[MOTION_LANDS] && !on_ground(s)) {
                /* The rest of the way is the game's own fall, and he does fall. */
                enum { USUAL_PULL = 27800 };
                if (v[MOTION + M_GRAVITY] < USUAL_PULL / 4) v[MOTION + M_GRAVITY] = USUAL_PULL;
                PW(current(s) + C_EACH_STEP, 0);
                more(x, 0, 13);
                more(x, 1, (Word)-1);
                v[SPEED_NOW] = v[MOTION + M_X] / 3 * 4;
                if (((uint16_t)CALL(F_SIDE, current(s)) == 0x8000) != (v[SPEED_NOW] < 0)) v[SPEED_NOW] = -v[SPEED_NOW];
                DO(16, F_JUMP, actor(s), (Word)v[SPEED_NOW], (Word)(v[MOTION + M_Y] / 3 * 4 - v[MOTION + M_GRAVITY] * 2), (Word)(v[MOTION + M_GRAVITY] / 3 * 4));
                v[MOTION + M_X] = v[MOTION + M_Y] = v[MOTION + M_GRAVITY] = 0;
                NEXT;
            }
            if (!on_ground(s)) NEXT;
        landed:
            PW(current(s) + C_GROUND, ground_of(s)); /* the game would notice it a step later */
            PW(actor(s) + A_Y, W(current(s) + C_GROUND));
            halt(s);
            PW(actor(s) + A_YSPEED, 0);
            v[MOTION + M_X] = v[MOTION + M_Y] = v[MOTION + M_GRAVITY] = 0;
            PH(current(s) + C_AIRBORNE, 0);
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
            if (act_notes(s)->carry) {
                SLEEP(11, 1);
                p = &book[top[0]];
                if (--top[1]) {
                    v[STEP] = p->v[CARRY_EVERY];
                    goto step;
                }
            }
            act_notes(s)->carry = 0;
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

/* ---- Pictures of his own -------------------------------------------------- */

/* Where something lies, seen from the fighter's file. */
static Word in_file(Machine *s, Word at)
{
    return at & 0x80000000u ? at - owner_file(s) : at;
}
enum { FILE_TABLE = 0x104, SHOT_LEVEL_LOW = 0x46 };
/* The game makes an actor for the current process from one of the pictures. */
#define BUILD(n, art_, script, level) \
    do { \
        act_request(s, ACTOR_POOL); \
        const CastArt *made = (art_); \
        more(x, 0, (Word)made->height); \
        more(x, 1, x->frame + F_TEXTURE_AT); \
        more(x, 2, in_file(s, made->palette) - 4); /* the game goes past a count */ \
        DO(n, F_BUILD, (Word)H(actor(s) + A_KIND), (Word)((Signed)(in_file(s, script) - FILE_TABLE) / 4), (Word)(level), (Word)(art_)->width); \
    } while (0)
static void unbuild(Act *x)
{
    Machine *s = x->s;
    CALL(F_REMOVE, actor(s), VA(G_ACTORS));
    CALL(F_TEXTURE_FREE, (Word)W(x->frame + F_TEXTURE_AT));
}

/* With `every` it catches up with him so often, always a step late, while it `follows`. */
static void afterimage_process(Act *x)
{
    static const uint8_t fields[] = {A_PATH, A_PATH_AT, A_X, A_Y, A_Z};
    enum { LEFT_STEPS, GONE_STEPS };
    Machine *s = x->s;
    int32_t *v = x->v;
    const int32_t *step = own_step(x);
    const CastArt *art = &x->cast->art[step[AFTER_ART]];
    switch (x->at) {
    case 0:
        BUILD(1, art, art->entry, W(actor(s) + A_LEVEL));
        set_cursor(s, art->flight);
        for (v[LEFT_STEPS] = step[AFTER_STEPS], v[GONE_STEPS] = 0; v[LEFT_STEPS]; --v[LEFT_STEPS], ++v[GONE_STEPS]) {
            const bool follows = step[AFTER_EVERY] && v[GONE_STEPS] <= step[AFTER_FOLLOWS];
            if (!v[GONE_STEPS] || (follows && v[GONE_STEPS] % step[AFTER_EVERY] == 0)) {
                for (Word i = 0; i < 5; ++i) PW(actor(s) + fields[i], act_notes(s)->after[i]);
                PH(actor(s) + A_FLAGS, (H(actor(s) + A_FLAGS) & ~LEFT) | (act_notes(s)->after[5] & LEFT));
            }
            if (follows) {
                for (Word i = 0; i < 5; ++i) act_notes(s)->after[i] = W(player_actor(s) + fields[i]);
                act_notes(s)->after[5] = H(player_actor(s) + A_FLAGS);
            }
            advance(s);
            SLEEP(2, 1);
        }
        unbuild(x);
        GONE(3);
    }
}

/* What he holds follows his animation: it shows the picture that belongs to
 * the frame on the screen and goes when the animation is over or the move
 * asks for it. */
static void held_process(Act *x)
{
    enum { SHOWN, BUILT, LEFT_STEPS, ACTION, FRAME_NOW, LONGEST = 120 };
    Machine *s = x->s;
    int32_t *v = x->v;
    const int32_t *step = own_step(x);
    const CastArt *art = &x->cast->art[step[HOLD_ART]];
    switch (x->at) {
    case 0:
        v[SHOWN] = -1;
        v[ACTION] = H(player(s) + C_ACTION);
        for (v[LEFT_STEPS] = LONGEST; v[LEFT_STEPS]; --v[LEFT_STEPS]) {
            if (act_notes(s)->held == HELD_LET_GO || H(player(s) + C_STATE) & 4 || H(player(s) + C_ACTION) != v[ACTION]) break;
            {
                Word at = x->cast->animation[step[HOLD_ANIMATION]].at;
                if (!(at & 0x80000000u)) at += (Word)W(player_actor(s) + A_FILE);
                v[FRAME_NOW] = ((Signed)((Word)W(player(s) + C_CURSOR) - at) >> 2) - 1;
            }
            if (v[FRAME_NOW] >= step[HOLD_FROM] && v[FRAME_NOW] < step[HOLD_FROM] + art->held_frames && v[FRAME_NOW] != v[SHOWN]) {
                v[SHOWN] = v[FRAME_NOW];
                if (!v[BUILT]) {
                    BUILD(1, art, art->entry, SHOT_LEVEL_LOW);
                    CALL(F_OFFSET, actor(s), (Word)step[HOLD_X], (Word)step[HOLD_Y]);
                    drawn_here(s, actor(s));
                    v[BUILT] = 1;
                    act_notes(s)->held = HELD_SHOWN;
                }
                show(s, art->held + 4 * (Word)(v[SHOWN] - step[HOLD_FROM]));
            }
            SLEEP(2, 1);
        }
        if (v[BUILT]) unbuild(x);
        act_notes(s)->held = HELD_NONE;
        GONE(3);
    }
}

/* ---- Projectiles ---------------------------------------------------------- */

/* The camera's view of a place: to the right of the middle, or how far. */
static int32_t seen_at(Machine *s, Word a, Word row)
{
    int32_t sum = 0;
    for (Word i = 0; i < 3; ++i) {
        const int32_t place = (W(a + A_X + 4 * i) >> 8) + W(VA(G_CAMERA) + 0x14 + 4 * i);
        sum = (int32_t)((Word)sum + (Word)place * (Word)SH(VA(G_CAMERA) + 6 * row + 2 * i));
    }
    return sum >> 12;
}
/* From one side of the screen to the other, as far away or by a width of its own. */
static void mirror(Machine *s, Word a, int32_t width)
{
    int32_t x = seen_at(s, a, 0);
    if (width) x = x < 0 ? -width / 2 : width / 2;
    for (Word i = 0; i < 3; ++i) PW(a + A_X + 4 * i, W(a + A_X + 4 * i) - ((x * SH(VA(G_CAMERA) + 2 * i)) >> 3));
}

/* The enemies are three processes of the game. */
enum { FIRST_ENEMY = 2, LAST_ENEMY = 4, HUNT_RANGE = 592 };
static bool present(Machine *s, Word enemy)
{
    if (act_rival(s)) return enemy == target(s);
    for (Word class = FIRST_ENEMY; class <= LAST_ENEMY; ++class)
        if ((Word)CALL(F_FIND, class, 0xffff) == enemy) return true;
    return false;
}
/* The same one as long as it lives, or else the nearest. */
static Word hunted(Machine *s, Word now)
{
    if (act_rival(s)) return target(s) && H(target(s) + C_HEALTH) ? target(s) : 0;
    if (now && present(s, now) && H(now + C_HEALTH) && W(now + C_ACTOR)) return now;
    const Word c = player(s), a = c ? (Word)W(c + C_ACTOR) : 0;
    Word best = 0;
    int32_t nearest = 0x7fff0000;
    for (Word class = FIRST_ENEMY; a && class <= LAST_ENEMY; ++class) {
        const Word enemy = (Word)CALL(F_FIND, class, 0xffff), on = enemy && H(enemy + C_HEALTH) ? (Word)W(enemy + C_ACTOR) : 0;
        if (!on || W(on + A_PATH) != W(a + A_PATH)) continue;
        int32_t dy = W(on + A_Y) - W(a + A_Y), dx = W(on + A_X) - W(a + A_X);
        if (dy < 0) dy = -dy;
        if (dx < 0) dx = -dx;
        if (dy > HUNT_RANGE << 8 || dx > HUNT_RANGE << 8 || dx >= nearest) continue;
        nearest = dx;
        best = enemy;
    }
    return best;
}
static int32_t away(int32_t x, int32_t y)
{
    if (x < 0) x = -x;
    if (y < 0) y = -y;
    return x > y ? x + (y >> 1) : y + (x >> 1);
}
/* 0: up, 3: level, and 4 more downward. */
static int direction(int32_t x, int32_t y)
{
    const uint32_t across = (uint32_t)(x < 0 ? -x : x), up = (uint32_t)(y < 0 ? -y : y);
    const int n = up >= across * 7 >> 1 ? 0 : up >= across ? 1 : up * 7 >> 1 >= across ? 2 : 3;
    return n + (y > 0 ? 4 : 0);
}

/* The rope between his hand and its end: how much of it shows, in dots. */
static int32_t rope_length(Machine *s, Word end, Word hand, Word field)
{
    int32_t d = W(end + field) - W(hand + field);
    if (H(end + A_FLAGS) & LEFT) d = -d;
    return d < 0 ? 0 : d >> 9;
}
static Word rope_hand(Machine *s)
{
    const Word c = player(s);
    if (!c || !H(c + C_HEALTH) || H(c + C_STATE) & 4) return 0;
    const Word a = (Word)W(c + C_ACTOR);
    return a && a == (Word)act_notes(s)->rope_owner ? a : 0;
}
static bool rope_clip(Machine *s, int reach, int least)
{
    const Word hand = rope_hand(s);
    if (!hand) return false;
    int32_t length = rope_length(s, actor(s), hand, A_X);
    if (length >= reach) return false;
    if (least < reach && length < least) length = least;
    PH(actor(s) + A_CLIP, length);
    return true;
}
/* While the game is paused, both ends stay where they were drawn. */
static void rope_drawn(Machine *s, Word a)
{
    if (!(W(a + A_RENDER) & ROPE_CLIP) || SH(VA(G_STATE)) != 3 || H(a + A_CLASS) != SHOT_CLASS || a != (Word)act_notes(s)->rope_drawn) return;
    const Word c = player(s), hand = c ? (Word)W(c + C_ACTOR) : 0;
    if (!hand || hand != (Word)act_notes(s)->rope_owner) return;
    const int32_t length = rope_length(s, a, hand, A_DRAWN), width = H(a + A_WIDTH);
    PH(a + A_CLIP, length > width ? width : length);
}

static bool shot_hits(Act *x, int32_t record, bool *blocked)
{
    Machine *s = x->s;
    const Word usual = (Word)W(VA(G_PLAYER_ACTOR));
    PW(current(s) + C_RECORD, record);
    /* The game looks for enemies ahead of the player. After it came in from
     * the other side of the screen, they are ahead of the projectile. */
    const bool wraps = x->cast->shot[x->who][SHOT_WRAP] != 0;
    if (wraps && !act_rival(s)) PW(VA(G_PLAYER_ACTOR), actor(s));
    const bool hit = strike(x, (Word)record, blocked);
    if (wraps && !act_rival(s)) PW(VA(G_PLAYER_ACTOR), usual);
    if (hit) act_notes(s)->outcome = *blocked ? OUT_BLOCKED : OUT_HIT;
    return hit;
}
static void shot_trail(Act *x, int dx, int dy)
{
    Machine *s = x->s;
    static const uint8_t fields[] = {A_X, A_Y, A_Z, A_PATH_AT};
    const Word a = actor(s);
    Word was[4];
    for (int i = 0; i < 4; ++i) was[i] = (Word)W(a + fields[i]);
    for (Word i = 0; i < 12; i += 4) PW(a + A_X + i, W(a + A_DRAWN + i));
    CALL(F_OFFSET, a, (Word)dx, (Word)dy);
    effect(x, a, x->cast->shot[x->who][SHOT_TRAIL], 0, 0, H(a + A_LAYER) + 1, ACT_EFFECT, 0);
    for (int i = 0; i < 4; ++i) PW(a + fields[i], was[i]);
}

/* One of the two half steps of the hunt. True when it is there. */
static bool hunt(Machine *s, const int32_t *h, Word target, int32_t *vx, int32_t *vy, int32_t sum_x, int32_t sum_y)
{
    const Word on = target ? (Word)W(target + C_ACTOR) : 0;
    if (!on) return false;
    int32_t dx = ((W(on + A_X) - W(actor(s) + A_X)) >> 9) - ((sum_x - *vx) >> 16);
    int32_t dy = ((W(on + A_Y) - W(actor(s) + A_Y)) >> 9) - ((sum_y - *vy) >> 16) + h[HOMING_AIM];
    if (away(dx, dy) < h[HOMING_WITHIN]) return true;
    dx = (int32_t)((Word)dx * (Word)h[HOMING_STEER]);
    dy = (int32_t)((Word)dy * (Word)h[HOMING_STEER]);
    int32_t n = away(dx, dy) >> 16;
    if (!n) n = 1;
    *vx += dx / n - (*vx >> h[HOMING_DAMPING]);
    *vy += dy / n - (*vy >> h[HOMING_DAMPING]);
    n = away(*vx, *vy) >> 16;
    if (!n) n = 1;
    *vx = *vx / n * h[HOMING_SPEED];
    *vy = *vy / n * h[HOMING_SPEED];
    return false;
}

/* What is heard when it meets somebody. */
static void impact_sound(Act *x, const int32_t *impact, bool blocked)
{
    if (impact) play(x, impact[blocked && impact[IMPACT_BLOCKED] >= 0 ? IMPACT_BLOCKED : IMPACT_SOUND]);
}

static void shot_process(Act *x)
{
    enum { SPEED, SPEEDS, COUNT, TRAILED, WRAPS, LAST_X, OWNER_LAYER, OWNER_PRIORITY, ENEMY, ENEMY_ACTOR, KEPT, VX = KEPT + 4, VY, PHASE, LEFT_HALF, FACES, HUNT, TARGET, MOVE, CLASS, FLOOR_AT, AGE, FALLS, LIES, SLOWER, STRUCK, TOUCHES };
    enum { WRAP_ARMED = 0x100, WRAP_MARGIN = 40, SCREEN_HALF = 160, OUTSIDE = 200, PULL_LONGEST = 40, AWAY_LONGEST = 90 };
    enum { FEET = 240, SETTLES = 0xc000, NEARLY = 8, TURNING = 16, UP = 0x1000, DOWN = 0x4000 }; /* how far a place lies above the feet */
    static const uint8_t follows[] = {A_PATH_AT, A_X, A_Y, A_Z};
    Machine *s = x->s;
    int32_t *v = x->v;
    const SoulStep *book = x->cast->book;
    const int32_t *shot = x->cast->shot[x->who];
    const CastArt *art = &x->cast->art[shot[SHOT_ART]];
    const int32_t *h = shot[SHOT_HOMING] < 0 ? NULL : book[shot[SHOT_HOMING]].v;
    const int32_t *rope = shot[SHOT_ROPE] < 0 ? NULL : book[shot[SHOT_ROPE]].v;
    const int32_t *impact = shot[SHOT_IMPACT] < 0 ? NULL : book[shot[SHOT_IMPACT]].v;
    const int32_t record = book[shot[SHOT_STRIKE]].v[STRIKE_PLACE];
    const int ahead = shot[SHOT_TURNED] ? -1 : 1; /* the game places things where an actor looks */
    const bool falls = shot[SHOT_UP] || shot[SHOT_GRAVITY] || shot[SHOT_STEER] || shot[SHOT_FLOOR] || shot[SHOT_FALLS] >= 0;
    bool blocked = false;
    switch (x->at) {
    case 0:
        /* Until the picture is built, the process has its owner's actor. */
        v[MOVE] = W(current(s) + C_ARG + 4);
        act_notes(s)->alive[v[MOVE]] = 1;
        if (rope) {
            act_notes(s)->rope_owner = actor(s);
            act_notes(s)->rope_enemy = 0;
        }
        for (v[COUNT] = shot[SHOT_DELAY]; v[COUNT]; --v[COUNT]) SLEEP(21, 1);
        v[OWNER_LAYER] = H(actor(s) + A_LAYER);
        v[OWNER_PRIORITY] = H(actor(s) + A_PRIORITY);
        BUILD(1, art, art->entry, shot[SHOT_LEVEL] == LEVEL_BODY ? W(actor(s) + A_LEVEL) : SHOT_LEVEL_LOW);
        PH(actor(s) + A_CLASS, SHOT_CLASS);
        if (rope) {
            PW(actor(s) + A_RENDER, W(actor(s) + A_RENDER) | ROPE_CLIP);
            PH(actor(s) + A_CLIP, 0);
            act_notes(s)->rope_drawn = actor(s);
        }
        if (shot[SHOT_BEHIND]) {
            PH(actor(s) + A_LAYER, v[OWNER_LAYER] + 1);
            PH(actor(s) + A_PRIORITY, v[OWNER_PRIORITY]);
        }
        {
            const Word a = actor(s);
            Word owner = player(s);
            if (shot[SHOT_PLACE] != PLACE_HIM) {
                static const uint8_t place[] = {A_PATH, A_PATH_AT, A_X, A_Z, A_Y};
                const Word enemy = hunted(s, 0);
                for (int i = 0; enemy && i < 5; ++i) PW(a + place[i], W(W(enemy + C_ACTOR) + place[i]));
                if (enemy) owner = enemy;
                else CALL(F_OFFSET, a, 2 * SCREEN_HALF, 0);
            }
            int32_t ground = W(owner + C_GROUND);
            if (ground >= NO_FLOOR) ground = W(a + A_Y);
            if (shot[SHOT_PLACE] == PLACE_FLOOR) PW(a + A_Y, ground);
            v[FLOOR_AT] = ground + (FEET - shot[SHOT_FOOT]) * 256;
        }
        if (shot[SHOT_AIMED]) { /* thrown as far as the enemy is away, but not farther than usual */
            const Word enemy = hunted(s, 0), on = enemy ? (Word)W(enemy + C_ACTOR) : 0;
            const int32_t away = on ? W(on + A_X) - W(actor(s) + A_X) : 0;
            if (away) v[SLOWER] = (away < 0 ? -away : away) / 512 * 100 / shot[SHOT_AIMED];
            if (v[SLOWER] > 100) v[SLOWER] = 100;
        }
        CALL(F_OFFSET, actor(s), (Word)shot[SHOT_X], (Word)shot[SHOT_Y]);
        if (shot[SHOT_TURNED]) PH(actor(s) + A_FLAGS, H(actor(s) + A_FLAGS) ^ LEFT); /* it looks back, and so does its strike */
        drawn_here(s, actor(s)); /* a hit also asks if a wall stands between the enemy and here */
        play(x, shot[SHOT_SOUND]);
        v[SPEEDS] = shot[SHOT_QUICK] >= 0 && enemy_reacting(s) ? shot[SHOT_QUICK] : shot[SHOT_SPEEDS];
        set_cursor(s, art->flight);
        /* The first frames stay where they are and may hit close by. */
        for (v[COUNT] = shot[SHOT_CHECKS]; v[COUNT] >= 0 && book[v[COUNT]].form != SOUL_NONE; ++v[COUNT]) {
            if (book[v[COUNT]].v[CHECK_STEP]) continue;
            advance(s);
            SLEEP(2, 2);
            if (shot_hits(x, book[v[COUNT]].v[STRIKE_PLACE], &blocked)) goto contact;
        }
        v[WRAPS] = WRAP_ARMED;
        v[LAST_X] = 0x7fff;
        v[COUNT] = 0;
        v[FALLS] = shot[SHOT_UP];
        if (!v[SLOWER]) v[SLOWER] = 100;
        if (h) goto homing;

        for (;;) {
            {
                int32_t speed = shot[SHOT_SPEED];
                const unsigned known = soul_list_count(book, v[SPEEDS]);
                if (known) speed = soul_list_at(book, v[SPEEDS], (unsigned)v[SPEED]);
                if ((unsigned)v[SPEED] + 1 < known) ++v[SPEED];
                ++v[AGE];
                if (shot[SHOT_RETURNS] && v[AGE] > shot[SHOT_RETURNS]) {
                    /* Back to him, and gone when it is there. */
                    const int since = v[AGE] - shot[SHOT_RETURNS];
                    speed = since >= TURNING ? -speed : speed - speed / TURNING * 2 * since;
                    const int32_t ahead = player(s) ? W(actor(s) + A_X) - W(player_actor(s) + A_X) : 0;
                    if (since > TURNING / 2 && (W(current(s) + C_FACING) == LEFT ? -ahead : ahead) <= 0) goto done;
                }
                if (v[SLOWER] != 100) speed = speed / 100 * v[SLOWER];
                PW(actor(s) + A_XSPEED, W(current(s) + C_FACING) == LEFT ? -speed : speed);
            }
            if (falls) {
                const Word a = actor(s);
                if (shot[SHOT_STEER]) {
                    const int pad = act_rival(s) ? fighters(s)->fighter[1].pad : H(VA(G_HELD));
                    v[FALLS] = pad & UP ? -shot[SHOT_STEER] : pad & DOWN ? shot[SHOT_STEER] : 0;
                }
                else if (shot[SHOT_FALLS] >= 0 && !v[LIES]) {
                    const int32_t known = (int32_t)soul_list_count(book, shot[SHOT_FALLS]);
                    v[FALLS] = soul_list_at(book, shot[SHOT_FALLS], (unsigned)(v[AGE] < known ? v[AGE] : known) - 1);
                } else if (!v[LIES] && !v[STRUCK]) v[FALLS] += shot[SHOT_GRAVITY]; /* it flies on straight through somebody */
                if (shot[SHOT_FLOOR] && !v[LIES] && v[FALLS] >= 0 && W(a + A_Y) >= v[FLOOR_AT] - NEARLY) {
                    PW(a + A_Y, v[FLOOR_AT]);
                    if (shot[SHOT_FLOOR] == FLOOR_BURST) goto ends;
                    play(x, shot[v[TOUCHES]++ % 2 && shot[SHOT_ROLLS_ON] >= 0 ? SHOT_ROLLS_ON : SHOT_ROLLS]);
                    v[SLOWER] = v[SLOWER] * (shot[SHOT_ROLL] ? shot[SHOT_ROLL] : shot[SHOT_BOUNCE]) / 100;
                    v[FALLS] = -(v[FALLS] / 100 * shot[SHOT_BOUNCE]);
                    if (shot[SHOT_FLOOR] == FLOOR_STOP || -v[FALLS] < SETTLES || -v[FALLS] < shot[SHOT_GRAVITY] * 3 / 2) {
                        v[LIES] = 1;
                        v[FALLS] = v[SLOWER] = 0;
                    }
                }
                PW(a + A_YSPEED, v[FALLS]);
                const int32_t room = v[FLOOR_AT] - W(a + A_Y); /* not below the floor */
                if (shot[SHOT_FLOOR] && !v[LIES] && v[FALLS] > 0 && (v[FALLS] >> 8) * 3 > room) PW(a + A_YSPEED, room / 3 * 256);
            }
            if (shot[SHOT_LIFE] && v[AGE] > shot[SHOT_LIFE]) goto ends;
            if (shot[SHOT_TRAIL] >= 0 && v[TRAILED]++) shot_trail(x, shot[SHOT_TRAIL_X], 0);
            if (shot[SHOT_HUM] >= 0 && shot[SHOT_HUM_AT]) { /* once */
                if (v[AGE] == shot[SHOT_HUM_AT]) play(x, shot[SHOT_HUM]);
            } else if (shot[SHOT_HUM] >= 0 && v[AGE] > 1 && (v[COUNT] += 2) >= shot[SHOT_HUM_EVERY]) { /* in half steps */
                v[COUNT] -= shot[SHOT_HUM_EVERY];
                play(x, shot[SHOT_HUM]);
            }
            if (rope && !rope_clip(s, rope[ROPE_REACH], 0)) goto done;
            int32_t now = v[AGE] >= shot[SHOT_FROM] && v[AGE] <= shot[SHOT_UNTIL] ? record : 0;
            for (int32_t k = shot[SHOT_CHECKS]; k >= 0 && book[k].form != SOUL_NONE; ++k)
                if (book[k].v[CHECK_STEP] == v[AGE]) now = book[k].v[STRIKE_PLACE];
            if (now && (!rope || H(actor(s) + A_CLIP)) && !v[STRUCK] && shot_hits(x, now, &blocked)) {
                if (blocked && (shot[SHOT_BACK_X] || shot[SHOT_BACK_Y])) {
                    impact_sound(x, impact, true);
                    v[VX] = shot[SHOT_BACK_X];
                    v[VY] = shot[SHOT_BACK_Y];
                    /* It was still on its way when it was turned back: this step is half of each. */
                    CALL(F_OFFSET, actor(s), (Word)((ahead * (W(actor(s) + A_XSPEED) < 0 ? -W(actor(s) + A_XSPEED) : W(actor(s) + A_XSPEED)) * 3 >> 16) + shot[SHOT_BACK_AT]), (Word)(-(v[VY] * 3 >> 17) - shot[SHOT_BACK_AT + 1]));
                    goto away;
                }
                if (!shot[SHOT_THROUGH]) goto contact;
                v[STRUCK] = 1;
                if (impact) {
                    impact_sound(x, impact, blocked);
                    effect(x, actor(s), impact[IMPACT_EFFECT], 0, 0, FRONT, ACT_EFFECT, 0);
                }
            }
            advance(s);
            SLEEP(3, 1);
            if (shot[SHOT_WRAP] && v[WRAPS]) {
                if (v[WRAPS] != WRAP_ARMED) {
                    --v[WRAPS];
                    continue;
                }
                int32_t across = seen_at(s, actor(s), 0);
                if (across < 0) across = -across;
                const bool outward = across > v[LAST_X];
                v[LAST_X] = across;
                const int32_t focal = W(VA(G_FOCAL)), deep = seen_at(s, actor(s), 2), leaves = shot[SHOT_WRAP_AT] / 2; /* kept in half dots */
                if (!outward || !focal || across <= (leaves ? deep * leaves / focal : deep * SCREEN_HALF / focal + WRAP_MARGIN)) continue;
                mirror(s, actor(s), leaves ? deep * 2 * SCREEN_HALF / focal : 0);
                v[WRAPS] = shot[SHOT_WRAP];
                continue;
            }
            /* What falls on the floor and rolls may be below the picture, where only its speed upward or downward counts. */
            if (shot[SHOT_FLOOR]) PW(actor(s) + A_YSPEED, 0);
            if (CALL(F_OUTSIDE, actor(s), OUTSIDE)) goto done;
        }

    homing:
        v[VX] = W(current(s) + C_FACING) == LEFT ? -h[HOMING_START] : h[HOMING_START];
        v[PHASE] = h[HOMING_PHASES];
        if (v[PHASE] >= 0) v[LEFT_HALF] = book[v[PHASE]].v[PHASE_TIME];
        v[FACES] = 3;
        v[HUNT] = h[HOMING_TIME];
        v[TARGET] = (int32_t)hunted(s, 0);
        act_notes(s)->target = v[TARGET];
        if (v[TARGET] && W((Word)v[TARGET] + C_ACTOR)) effect(x, (Word)W((Word)v[TARGET] + C_ACTOR), h[HOMING_MARKER], 0, 0, FRONT, ACT_MARKER, x->who);
        for (;;) {
            int32_t sum_x = 0, sum_y = 0;
            bool there = false;
            act_notes(s)->beat++;
            v[TARGET] = (int32_t)hunted(s, (Word)v[TARGET]);
            act_notes(s)->target = v[TARGET];
            for (int half = 0; half < 2 && !there; ++half) {
                sum_x += v[VX];
                sum_y += v[VY];
                if (v[PHASE] >= 0 && book[v[PHASE]].form != SOUL_NONE) {
                    v[VY] -= book[v[PHASE]].v[PHASE_CLIMB];
                    if (!--v[LEFT_HALF]) v[LEFT_HALF] = book[++v[PHASE]].v[PHASE_TIME];
                    continue;
                }
                if (--v[HUNT] <= 0) goto burst;
                there = hunt(s, h, (Word)v[TARGET], &v[VX], &v[VY], sum_x, sum_y);
            }
            if (there) {
                const Word on = (Word)W((Word)v[TARGET] + C_ACTOR), a = actor(s);
                PW(a + A_X, W(on + A_X));
                PW(a + A_Y, W(on + A_Y) + h[HOMING_AIM] * 512);
                PW(a + A_XSPEED, 0);
                PW(a + A_YSPEED, 0);
                goto burst;
            }
            PW(actor(s) + A_XSPEED, sum_x * 2 / 3);
            PW(actor(s) + A_YSPEED, sum_y * 2 / 3);
            if (direction(v[VX], v[VY]) != v[FACES]) {
                v[FACES] = direction(v[VX], v[VY]);
                set_cursor(s, art->direction[v[FACES]]);
            }
            if ((v[VX] < 0 ? LEFT : 0) != (H(actor(s) + A_FLAGS) & LEFT)) CALL(F_FLIP, actor(s));
            if (shot[SHOT_TRAIL] >= 0 && v[TRAILED]++) shot_trail(x, h[HOMING_TRAIL + 2 * v[FACES]], h[HOMING_TRAIL + 2 * v[FACES] + 1]);
            if (!h[HOMING_ARRIVES] && shot_hits(x, record, &blocked)) goto contact;
            advance(s);
            SLEEP(4, 1);
        }
    ends:
        if (shot[SHOT_BLAST] >= 0) shot_hits(x, book[shot[SHOT_BLAST]].v[STRIKE_PLACE], &blocked);
        else if (shot[SHOT_FLOOR] != FLOOR_BURST) goto done;
        goto contact;

    burst:
        shot_hits(x, record, &blocked);

    contact:
        if (rope) goto reel;
        if (impact) {
            impact_sound(x, impact, blocked);
            effect(x, actor(s), impact[IMPACT_EFFECT], 0, 0, FRONT, ACT_EFFECT, 0);
        }
        if (!art->impact_steps || (blocked && impact && impact[IMPACT_HITS])) goto done;
        if (v[AGE] == 1 && !rope) { /* it hit before it was seen, about halfway to its first place */
            const int32_t speed = W(actor(s) + A_XSPEED);
            CALL(F_OFFSET, actor(s), (Word)(ahead * (speed < 0 ? -speed : speed) * 3 >> 17), 0);
        }
        PW(actor(s) + A_XSPEED, 0);
        if (falls) PW(actor(s) + A_YSPEED, 0);
        const int32_t beside = !impact ? 0 : blocked && impact[IMPACT_BLOCKED_X] != SAME ? impact[IMPACT_BLOCKED_X] : impact[IMPACT_X];
        if (impact && impact[IMPACT_AT] == AT_ENEMY) {
            /* On the one that was hit, turned to the player. */
            static const uint8_t place[] = {A_PATH, A_PATH_AT, A_X, A_Z};
            const Word enemy = (Word)W(player(s) + C_ENEMY), on = enemy ? (Word)W(enemy + C_ACTOR) : 0, a = actor(s);
            if (on) {
                for (int i = 0; i < 4; ++i) PW(a + place[i], W(on + place[i]));
                if (impact[IMPACT_FOLLOW]) {
                    v[ENEMY] = (int32_t)enemy;
                    v[ENEMY_ACTOR] = (int32_t)on;
                }
                if (impact[IMPACT_TURN]) PH(a + A_FLAGS, H(a + A_FLAGS) ^ LEFT);
                CALL(F_OFFSET, a, (Word)(ahead * beside), (Word)impact[IMPACT_Y]);
            }
        } else if (impact && (impact[IMPACT_FOLLOW] || beside || impact[IMPACT_Y])) {
            /* Where it was when it hit, seen from the one that was hit. */
            const Word enemy = impact[IMPACT_FOLLOW] ? (Word)W(player(s) + C_ENEMY) : 0;
            CALL(F_OFFSET, actor(s), (Word)(ahead * beside), (Word)impact[IMPACT_Y]);
            if (impact[IMPACT_TURN] == 1) PH(actor(s) + A_FLAGS, H(actor(s) + A_FLAGS) ^ LEFT);
            v[ENEMY] = (int32_t)enemy;
            v[ENEMY_ACTOR] = enemy ? W(enemy + C_ACTOR) : 0;
        }
        set_cursor(s, art->impact);
        if (impact) PW(actor(s) + A_XSPEED, W(current(s) + C_FACING) == LEFT ? -impact[IMPACT_SPEED] : impact[IMPACT_SPEED]);
        for (int i = 0; v[ENEMY_ACTOR] && i < 4; ++i) v[KEPT + i] = W(actor(s) + follows[i]) - W((Word)v[ENEMY_ACTOR] + follows[i]);
        v[COUNT] = art->impact_steps;
        for (int32_t n = blocked && impact ? impact[IMPACT_BLOCKED_FROM] : 0; n && v[COUNT] > 1; --n, --v[COUNT]) advance(s);
        for (; v[COUNT]; --v[COUNT]) {
            if (impact && impact[IMPACT_SPEED_STEPS] && art->impact_steps - v[COUNT] == impact[IMPACT_SPEED_STEPS]) PW(actor(s) + A_XSPEED, 0);
            if (v[ENEMY_ACTOR] && W((Word)v[ENEMY] + C_ACTOR) != v[ENEMY_ACTOR]) v[ENEMY_ACTOR] = 0;
            for (int i = 0; v[ENEMY_ACTOR] && i < 4; ++i) PW(actor(s) + follows[i], W((Word)v[ENEMY_ACTOR] + follows[i]) + v[KEPT + i]);
            advance(s);
            SLEEP(5, 1);
        }
        if (!impact || (!impact[IMPACT_AWAY_X] && !impact[IMPACT_AWAY_Y])) goto done;
        v[VX] = impact[IMPACT_AWAY_X];
        v[VY] = impact[IMPACT_AWAY_Y];
        play(x, impact[IMPACT_AWAY_SOUND]);
        set_cursor(s, art->flight);
    away: /* It flies off, and touches nobody any more. */
        if (art->away) set_cursor(s, art->away);
        if (impact && impact[IMPACT_AWAY_AT]) CALL(F_OFFSET, actor(s), (Word)(ahead * impact[IMPACT_AWAY_AT]), 0);
        if (impact && impact[IMPACT_AWAY_TURN]) PH(actor(s) + A_FLAGS, H(actor(s) + A_FLAGS) ^ LEFT);
        for (v[COUNT] = 0; v[COUNT] < AWAY_LONGEST; ++v[COUNT]) {
            PW(actor(s) + A_XSPEED, W(current(s) + C_FACING) == LEFT ? -v[VX] : v[VX]);
            PW(actor(s) + A_YSPEED, v[VY]);
            advance(s);
            SLEEP(20, 1);
            if (CALL(F_OUTSIDE, actor(s), OUTSIDE)) break;
        }
        goto done;

    reel:
        /* The end of the rope stays with the enemy whose reaction it is. */
        PW(actor(s) + A_XSPEED, 0);
        {
            const Word enemy = rope_hand(s) ? (Word)W(player(s) + C_ENEMY) : 0;
            if (!enemy || (Word)W(enemy + C_START) != act_start(ACT_REACTION, (unsigned)(book[shot[SHOT_STRIKE]].v[STRIKE_REACTION] - OWN_REACTION))) goto done;
            v[CLASS] = H(enemy + C_CLASS);
            if (v[CLASS] < FIRST_ENEMY || v[CLASS] > LAST_ENEMY) goto done;
            v[ENEMY] = (int32_t)enemy;
        }
        act_notes(s)->rope_enemy = v[ENEMY];
        if (art->tension_steps) {
            act_notes(s)->rope_tension = art->tension_steps;
            set_cursor(s, art->tension);
        }
        for (v[COUNT] = PULL_LONGEST + 2 + art->tension_steps; v[COUNT]; --v[COUNT]) {
            static const uint8_t place[] = {A_PATH, A_PATH_AT, A_X, A_Z};
            const Word enemy = (Word)v[ENEMY];
            if ((Word)CALL(F_FIND, (Word)v[CLASS], 0xffff) != enemy || (Word)act_notes(s)->rope_enemy != enemy) break;
            if (H(enemy + C_ACTION) != ROPE_ACTION &&
                (Word)W(enemy + C_START) != act_start(ACT_REACTION, (unsigned)(book[shot[SHOT_STRIKE]].v[STRIKE_REACTION] - OWN_REACTION)))
                break;
            const Word on = (Word)W(enemy + C_ACTOR);
            if (!on) break;
            for (int i = 0; i < 4; ++i) PW(actor(s) + place[i], W(on + place[i]));
            if (!rope_clip(s, rope[ROPE_REACH], art->tension_width)) break;
            advance(s);
            SLEEP(6, 1);
            if (act_notes(s)->rope_tension) act_notes(s)->rope_tension--;
        }

    done:
        if (rope) {
            act_notes(s)->rope_drawn = 0;
            act_notes(s)->rope_owner = 0;
            act_notes(s)->rope_enemy = 0;
        }
        if (h) act_notes(s)->target = 0;
        unbuild(x);
        if (rope) act_notes(s)->rope_pending = 0;
        act_notes(s)->alive[v[MOVE]] = 0;
        GONE(7);
    }
}

/* ---- What happens to the enemy --------------------------------------------- */

#define FACE_COLOR 0x80808080u
static void blink_process(Act *x)
{
    enum { ENEMY, ON, WAS_LIT, COUNT };
    Machine *s = x->s;
    int32_t *v = x->v;
    const int32_t *blink = own_step(x);
    switch (x->at) {
    case 0:
        v[ENEMY] = W(current(s) + C_ARG);
        v[ON] = W((Word)v[ENEMY] + C_ACTOR);
        v[WAS_LIT] = H((Word)v[ON] + A_FLAGS) & LIT;
        for (v[COUNT] = 0; v[COUNT] <= blink[BLINK_COUNT]; ++v[COUNT]) {
            const Word a = (Word)v[ON];
            if (W((Word)v[ENEMY] + C_ACTOR) != v[ON]) break;
            if (v[COUNT] & 1 || v[COUNT] == blink[BLINK_COUNT]) {
                if (!v[WAS_LIT]) tint(s, a, 0x808080);
                PH(a + A_FLAGS, H(a + A_FLAGS) | v[WAS_LIT]);
            } else {
                PH(a + A_FLAGS, H(a + A_FLAGS) & ~LIT);
                tint(s, a, (uint32_t)blink[BLINK_COLOR]);
            }
            if (v[COUNT] == blink[BLINK_COUNT]) break;
            SLEEP(1, blink[BLINK_STEPS]);
        }
        GONE(2);
    }
}
static void start_blink(Act *x, int32_t part)
{
    Machine *s = x->s;
    const Word c = part < 0 ? 0 : create(x, EFFECT_CLASS, ACT_BLINK, 0);
    if (!c) return;
    PW(c + C_ARG, current(s));
    PW(c + C_ARG + 4, part);
}
/* Some enemies keep a part of their animations in a file of their own, and
 * the ones that all share only in the other. */
static void whole_file(Machine *s)
{
    CALL(F_MONK, actor(s));
    CALL(F_GRUNT_DROP, actor(s));
}
static void pose(Machine *s, Word root)
{
    const Word file = (Word)W(actor(s) + A_FILE);
    PW(current(s) + C_CURSOR, file + (Word)W(file + 4 * root));
}
/* A pose that some files lack. */
static void rope_pose(Machine *s, bool last)
{
    const Word file = (Word)W(actor(s) + A_FILE);
    if (!file || W(file + 4 * 0x20) <= 0) return;
    pose(s, 0x20);
    if (last) CALL(F_SELECT_LAST, 0);
    advance(s);
}
static void held_in_air(Machine *s, Word a, int32_t y)
{
    PW(a + A_Y, y);
    PW(a + A_DRAWN + 4, y); /* it was moved there and didn't fall */
    PW(a + A_GRAVITY, 0);
    PW(a + A_YSPEED, 0);
    PH(current(s) + C_AIRBORNE, H(current(s) + C_AIRBORNE) + 1);
}

/* To a place on his level, but not into a wall. */
static void bring(Act *x, int32_t to)
{
    enum { WALL = 4 };
    Machine *s = x->s;
    const Word a = actor(s);
    const int32_t way = to - W(a + A_X), side = way < 0 ? -1 : 1;
    if (!way) return;
    /* A place can be below the floor, where the game finds no walls. */
    const int32_t y = W(a + A_Y), floor = ground_of(s);
    if (y > floor) PW(a + A_Y, floor);
    CALL(F_ROOM, a, x->frame + F_LEFT, x->frame + F_RIGHT);
    int32_t room = W(x->frame + (way < 0 ? F_LEFT : F_RIGHT)) - WALL;
    PW(a + A_Y, y);
    if (room < 0) room = 0;
    PW(a + A_X, way * side >> 8 > room ? W(a + A_X) + side * room * 256 : to);
}

/* Away from him, while something holds him up. `rest` keeps what is less than half a dot. */
static void drift(Machine *s, const int32_t *lifted, int32_t step, int32_t *rest)
{
    if (!lifted[LIFTED_DRIFT] || step < lifted[LIFTED_FROM]) return;
    *rest += lifted[LIFTED_DRIFT] * 3;
    CALL(F_OFFSET, actor(s), (Word) - (*rest >> 16), 0);
    *rest &= 0xffff;
}

static void reaction(Act *x)
{
    enum { X, Y, GRAVITY, DISTANCE, COUNT, GAP, STALLED, SOUND_IN, SPEED, FROM_X, FROM_Y, FROM_LEFT };
    enum { FALL_POSE = 0x1e, HIT_POSE = 0x20, NEAR_WALL = 16, STALLS = 3, PULL_LONGEST = 40, DEEPEST = 0x3000 };
    Machine *s = x->s;
    int32_t *v = x->v;
    const SoulStep *r = &x->cast->book[x->cast->reaction[x->who]];
    switch (x->at) {
    case 0:
        act_notes(s)->stricken = current(s);
        if (r->form == TO_STAGGER) goto stagger;
        if (r->form == TO_FREEZE_FRAME) goto stand;
        if (r->form == TO_CARRIED) goto carried;
        if (r->form == TO_SHOCKED) goto shocked;
        if (r->form == TO_REELED) goto reeled;
        if (r->form == TO_LIFTED) goto lifted;
        if (r->form == TO_DAZED) goto dazed;
        if (r->form == TO_LED) goto led;
        v[X] = r->v[KNOCK_X];
        v[Y] = r->v[KNOCK_Y];
        v[GRAVITY] = r->v[KNOCK_GRAVITY];

    fall:
        /* As the game's reaction_metal_launch_toward, with its own speeds. */
        whole_file(s);
        {
            const Word pan = (Word)(Signed)(int8_t)CALL(F_PAN, 0), c = current(s), a = actor(s);
            fifth(s, (Word)H(a + A_KIND));
            CALL(F_PLAY_RANDOM_KIND, 6, 2, 0, pan);
            PW(c + C_CURSOR, CALL(F_SIDE, c));
            PW(c + 0x714, W(a + A_X));
            PW(c + 0x718, W(a + A_Y));
            PW(c + C_ARG, W(a + A_Z));
            CALL(F_CREATE, PICTURE_CLASS, VA(F_BLOOD));
        }
        DO(1, F_REACT, 0, 0, 1, 0);
        PW(current(s) + C_EACH_STEP, act_start(ACT_FLIGHT, 0));
        more(x, 0, 5);
        more(x, 1, FALL_POSE);
        apart(s);
        DO(2, F_JUMP, actor(s), (Word)v[X], (Word)v[Y], (Word)v[GRAVITY]);
        PW(current(s) + C_EACH_STEP, 0);
        DO(3, F_LAND, 0);
        leave(x, 0);
        return;

    stagger:
        if (r->v[STAGGER_AT]) /* the blow brings the enemy near first */
            bring(x, W(player_actor(s) + A_X) + (W(actor(s) + A_X) < W(player_actor(s) + A_X) ? -r->v[STAGGER_AT] : r->v[STAGGER_AT]) * 256);
        if (r->v[STAGGER_GRAVITY] && H(current(s) + C_AIRBORNE)) goto pushed;
        /* As its reaction_delayed_stumble, without the delay. */
        start_blink(x, r->v[STAGGER_BLINK]);
        {
            const Word pan = (Word)(Signed)(int8_t)CALL(F_PAN, 0), kind = (Word)H(actor(s) + A_KIND);
            if (W(VA(G_STAGE)) == 8) CALL(F_PLAY_KIND, 16, 0, pan, kind);
            else {
                fifth(s, kind);
                CALL(F_PLAY_RANDOM_KIND, 4, 2, 0, pan);
            }
        }
        DO(4, F_REACT, 0, VA(F_FALL_DOWN), 0, 0);
        PW(current(s) + C_ARG, H(actor(s) + A_FLAGS) & LEFT ? r->v[STAGGER_PUSH] : -r->v[STAGGER_PUSH]);
        CALL(F_MONK, actor(s));
        CALL(F_SPEED, actor(s), (Word)W(current(s) + C_ARG));
        if (r->v[STAGGER_STEPS]) {
            /* As long as it is told, and the pose stays at its last picture. */
            pose(s, HIT_POSE);
            for (v[COUNT] = 0; v[COUNT] < r->v[STAGGER_STEPS]; ++v[COUNT]) {
                say(x, &r->v[STAGGER_SOUND], v[COUNT]);
                if (v[COUNT] % 3 == 0 && W(W(current(s) + C_CURSOR))) advance(s);
                SLEEP(22, 1);
            }
            halt(s);
        } else
            DO(5, F_PLAY_PRIMARY, 6, HIT_POSE);
        DO(6, F_EXIT, actor(s));
        leave(x, 0);
        return;

    pushed:
        /* Somebody in the air is pushed on his level, and falls then. */
        whole_file(s);
        halt(s);
        pose(s, HIT_POSE);
        start_blink(x, r->v[STAGGER_BLINK]);
        v[Y] = W(actor(s) + A_Y);
        v[SPEED] = H(actor(s) + A_FLAGS) & LEFT ? r->v[STAGGER_PUSH] : -r->v[STAGGER_PUSH];
        for (v[COUNT] = 0; v[COUNT] < r->v[STAGGER_STEPS]; ++v[COUNT]) {
            say(x, &r->v[STAGGER_SOUND], v[COUNT]);
            if (v[COUNT] % 3 == 0 && W(W(current(s) + C_CURSOR))) advance(s);
            bring(x, W(actor(s) + A_X) + v[SPEED] / 256 * 3);
            held_in_air(s, actor(s), v[Y]);
            SLEEP(23, 1);
        }
        v[X] = v[Y] = 0;
        v[GRAVITY] = r->v[STAGGER_GRAVITY];
        goto fall;

    stand:
        DO(7, F_QUAKE_ONE, 0);
        DO(8, F_REACT, 0, VA(F_FALLING), 0, 0);
        halt(s);
        PW(actor(s) + A_RENDER, W(actor(s) + A_RENDER) | 4);
        for (v[COUNT] = r->v[FREEZE_STEPS]; v[COUNT]; --v[COUNT]) SLEEP(9, 1);
        DO(10, F_EXIT, actor(s));
        leave(x, 0);
        return;

    carried:
        /* As long as the player's `carry` goes on and there is no wall. */
        whole_file(s);
        halt(s);
        pose(s, FALL_POSE);
        advance(s);
        v[DISTANCE] = W(actor(s) + A_X) - W(player_actor(s) + A_X);
        for (v[COUNT] = r->v[CARRIED_STEPS]; act_notes(s)->carry && v[COUNT]; --v[COUNT]) {
            CALL(F_ROOM, actor(s), x->frame + F_LEFT, x->frame + F_RIGHT);
            if (W(x->frame + (H(player_actor(s) + A_FLAGS) & LEFT ? F_LEFT : F_RIGHT)) < r->v[CARRIED_MARGIN]) break;
            PW(actor(s) + A_X, W(player_actor(s) + A_X) + v[DISTANCE]);
            held_in_air(s, actor(s), W(actor(s) + A_Y));
            SLEEP(11, 1);
        }
        act_notes(s)->carry = 0;
        v[X] = v[Y] = 0;
        v[GRAVITY] = r->v[CARRIED_GRAVITY];
        goto fall;

    shocked:
        whole_file(s);
        halt(s);
        pose(s, HIT_POSE);
        advance(s);
        start_blink(x, r->v[SHOCKED_BLINK]);
        if (!((H(player_actor(s) + A_FLAGS) ^ H(actor(s) + A_FLAGS)) & LEFT)) CALL(F_FLIP, actor(s));
        for (v[COUNT] = r->v[SHOCKED_STEPS]; v[COUNT]; --v[COUNT]) {
            const Word him = player_actor(s);
            const int32_t ahead = r->v[SHOCKED_X] * 256;
            PW(actor(s) + A_X, W(him + A_X) + (H(him + A_FLAGS) & LEFT ? -ahead : ahead));
            v[Y] = W(him + A_Y) + r->v[SHOCKED_Y] * 256;
            held_in_air(s, actor(s), v[Y] + (v[COUNT] / r->v[SHOCKED_EVERY] & 1) * r->v[SHOCKED_SWAY] * 256);
            SLEEP(12, 1);
        }
        PW(actor(s) + A_Y, v[Y]);
        PW(actor(s) + A_DRAWN + 4, v[Y]);
        v[X] = v[Y] = 0;
        v[GRAVITY] = r->v[SHOCKED_GRAVITY];
        goto fall;

    lifted:
        whole_file(s);
        halt(s);
        pose(s, FALL_POSE);
        advance(s);
        start_blink(x, r->v[LIFTED_BLINK]);
        v[Y] = W(actor(s) + A_Y);
        for (v[COUNT] = r->v[LIFTED_RISE]; v[COUNT]; --v[COUNT]) {
            v[Y] -= r->v[LIFTED_HEIGHT] * 256 / r->v[LIFTED_RISE];
            held_in_air(s, actor(s), v[Y]);
            drift(s, r->v, v[DISTANCE]++, &v[X]);
            SLEEP(16, 1);
        }
        for (v[COUNT] = r->v[LIFTED_STEPS]; v[COUNT]; --v[COUNT]) {
            held_in_air(s, actor(s), v[Y] + (v[COUNT] / r->v[LIFTED_EVERY] & 1) * r->v[LIFTED_SWAY] * 256);
            drift(s, r->v, v[DISTANCE]++, &v[X]);
            SLEEP(17, 1);
        }
        v[X] = r->v[LIFTED_X];
        v[Y] = r->v[LIFTED_Y];
        v[GRAVITY] = r->v[LIFTED_GRAVITY];
        goto fall;

    led:
        /* Along with him, from place to place, as long as his move goes on. */
        whole_file(s);
        halt(s);
        pose(s, HIT_POSE);
        advance(s);
        start_blink(x, r->v[LED_BLINK]);
        if (r->v[LED_TURN] && !((H(player_actor(s) + A_FLAGS) ^ H(actor(s) + A_FLAGS)) & LEFT)) CALL(F_FLIP, actor(s));
        v[X] = W(actor(s) + A_X) - W(player_actor(s) + A_X);
        if (H(player_actor(s) + A_FLAGS) & LEFT) v[X] = -v[X];
        v[Y] = W(actor(s) + A_Y) - W(player_actor(s) + A_Y);
        if (r->v[LED_ALONE]) { /* from where he was, whatever the other one does now */
            v[FROM_LEFT] = v[X] < 0 ? !(H(player_actor(s) + A_FLAGS) & LEFT) : (H(player_actor(s) + A_FLAGS) & LEFT) != 0;
            v[FROM_X] = W(actor(s) + A_X);
            v[FROM_Y] = W(actor(s) + A_Y);
            v[X] = v[Y] = 0;
        }
        v[GAP] = -1;
        for (v[COUNT] = 0;; v[COUNT] += 2) {
            const int32_t *at = NULL;
            int from = 0, i = r->v[LED_PLACES];
            for (; x->cast->book[i].form != SOUL_NONE; from += at[LEAD_TICKS], ++i) {
                at = x->cast->book[i].v;
                if (v[COUNT] < from + at[LEAD_TICKS]) break;
            }
            if (x->cast->book[i].form == SOUL_NONE || (!r->v[LED_ALONE] && H(player(s) + C_ACTION) != SPECIAL)) break;
            if (v[GAP] != i) {
                /* Two places may share a step. */
                for (int k = v[GAP] < 0 ? r->v[LED_PLACES] : v[GAP] + 1; k <= i; ++k) {
                    const int32_t *there = x->cast->book[k].v;
                    play(x, there[LEAD_SOUND]);
                    if (!there[LEAD_DAMAGE]) continue;
                    PH(x->frame + F_LEFT, there[LEAD_DAMAGE]);
                    CALL(F_DAMAGE, current(s), x->frame + F_LEFT);
                }
                v[GAP] = i;
                if (at[LEAD_POSE] == LEAD_HIT || at[LEAD_POSE] == LEAD_FALL) pose(s, at[LEAD_POSE] == LEAD_HIT ? HIT_POSE : FALL_POSE);
                if (at[LEAD_POSE] != LEAD_SAME) advance(s);
            }
            /* The rest of the way to this place, a part of it in each step. */
            const int32_t rest = from + at[LEAD_TICKS] - v[COUNT];
            v[X] += (at[LEAD_X] * 256 - v[X]) / (rest > 2 ? rest : 2) * 2;
            v[Y] += (at[LEAD_Y] * 256 - v[Y]) / (rest > 2 ? rest : 2) * 2;
            const Word him = player_actor(s);
            const bool alone = r->v[LED_ALONE];
            bring(x, (alone ? v[FROM_X] : W(him + A_X)) + ((alone ? v[FROM_LEFT] : H(him + A_FLAGS) & LEFT) ? -v[X] : v[X]));
            int32_t y = (alone ? v[FROM_Y] : W(him + A_Y)) + v[Y];
            /* The game takes an enemy away who is far below its view, and that can jump up with the player. */
            const int32_t deepest = ground_of(s) + DEEPEST;
            if (y > deepest) y = deepest;
            held_in_air(s, actor(s), y);
            SLEEP(21, 1);
        }
        if (r->v[LED_ALONE]) {
            v[X] = W(actor(s) + A_X) - W(player_actor(s) + A_X);
            if (v[FROM_LEFT]) v[X] = -v[X];
        }
        v[X] = v[X] < 0 ? -r->v[LED_X] : r->v[LED_X]; /* the game counts away from the player, who may have thrown him behind */
        v[Y] = r->v[LED_Y];
        v[GRAVITY] = r->v[LED_GRAVITY];
        goto fall;

    dazed:
        start_blink(x, r->v[DAZED_BLINK]);
        DO(18, F_REACT, 0, VA(F_FALLING), 0, 0);
        whole_file(s);
        halt(s);
        rope_pose(s, false);
        for (v[COUNT] = 0; v[COUNT] < r->v[DAZED_STEPS]; ++v[COUNT]) {
            say(x, &r->v[DAZED_SOUND], v[COUNT]);
            if (r->v[DAZED_SPIN] && v[COUNT] && v[COUNT] % r->v[DAZED_SPIN] == 0) CALL(F_FLIP, actor(s));
            if (r->v[DAZED_SWAY]) CALL(F_OFFSET, actor(s), (Word)(v[COUNT] & 2 ? -r->v[DAZED_SWAY] : r->v[DAZED_SWAY]), 0);
            if (r->v[DAZED_PULL]) {
                /* Pushed away first, then drawn to him faster and faster, but not farther than to his arms. */
                const int32_t off = W(actor(s) + A_X) - W(player_actor(s) + A_X);
                const int side = off < 0 ? -1 : 1;
                v[X] = v[COUNT] ? v[X] - r->v[DAZED_PULL] : r->v[DAZED_PUSH];
                int32_t next = off * side + v[X] / 256 * 3;
                if (v[X] < 0 && next < r->v[DAZED_STOP] * 256) next = off * side < r->v[DAZED_STOP] * 256 ? off * side : r->v[DAZED_STOP] * 256;
                bring(x, W(player_actor(s) + A_X) + side * next);
            }
            SLEEP(19, 1);
        }
        DO(20, F_EXIT, actor(s));
        leave(x, 0);
        return;

    reeled:
        if ((Word)act_notes(s)->rope_enemy != current(s) || !H(current(s) + C_HEALTH) || H(current(s) + C_AIRBORNE)) goto free;
        PH(current(s) + C_ACTION, ROPE_ACTION);
        whole_file(s);
        halt(s);
        rope_pose(s, false);
        v[GAP] = 0x7fffffff;
        v[STALLED] = STALLS;
        v[SOUND_IN] = r->v[REELED_SOUND] < 0 ? 0 : r->v[REELED_AFTER];
        for (v[COUNT] = PULL_LONGEST; v[COUNT];) {
            const Word hand = (Word)act_notes(s)->rope_enemy == current(s) ? rope_hand(s) : 0;
            if (!hand || W(hand + A_PATH) != W(actor(s) + A_PATH)) goto free;
            if (act_notes(s)->rope_tension) {
                SLEEP(13, 1);
                continue;
            }
            const int32_t d = W(hand + A_X) - W(actor(s) + A_X), gap = d < 0 ? -d : d;
            if (gap <= r->v[REELED_STOP] * 256) break;
            if (gap < v[GAP]) v[STALLED] = STALLS;
            else if (!--v[STALLED]) break;
            v[GAP] = gap;
            CALL(F_ROOM, actor(s), x->frame + F_LEFT, x->frame + F_RIGHT);
            if (W(x->frame + (d < 0 ? F_LEFT : F_RIGHT)) < NEAR_WALL) break;
            CALL(F_SPEED, actor(s), (Word)(d < 0 ? -r->v[REELED_SPEED] : r->v[REELED_SPEED]));
            SLEEP(14, 1);
            if (v[SOUND_IN] && !--v[SOUND_IN]) {
                if ((Word)act_notes(s)->rope_enemy != current(s)) goto free;
                play(x, r->v[REELED_SOUND]);
            }
            --v[COUNT];
        }
        act_notes(s)->rope_enemy = 0;
        halt(s);
        rope_pose(s, true);
        act_notes(s)->rope_pending = 0; /* the player is free as the daze begins */
        for (v[COUNT] = r->v[REELED_DAZE]; v[COUNT]; --v[COUNT]) SLEEP(15, 1);
    free:
        if ((Word)act_notes(s)->rope_enemy == current(s)) act_notes(s)->rope_enemy = 0;
        if (H(current(s) + C_ACTION) == ROPE_ACTION) PH(current(s) + C_ACTION, 0);
        s->cpu.r[4] = actor(s);
        leave(x, VA(F_EXIT));
    }
}

/* ---- A throw in the air ------------------------------------------------------ */

enum { GRAB_ROOT = 0x26, FALL_RATE = 0xfff, LAND_RATE = 5, LAND_POSE = 0x1e };
static const int32_t *grab_of(const Cast *cast)
{
    return cast->book[cast->move[cast->grab].v[MOVE_GRAB]].v;
}
static bool in_the_air(Machine *s, Word c, Word a, int32_t height)
{
    return H(c + C_AIRBORNE) && !H(c + C_HANGING) && !W(a + A_PATH) && W(c + C_GROUND) < NO_FLOOR && W(c + C_GROUND) - W(a + A_Y) >= height * 512;
}
/* The nearest enemy whom he can take now. */
static Word in_reach(Machine *s, const Cast *cast, Word c)
{
    const int32_t *g = grab_of(cast);
    if (!H(c + C_HEALTH) || H(c + C_STATE) & 0x1c || H(VA(G_LOCK))) return 0;
    const Word a = (Word)W(c + C_ACTOR);
    if (!a || !in_the_air(s, c, a, g[GRAB_HEIGHT])) return 0;
    int32_t nearest = g[GRAB_REACH_X] * 512;
    Word best = 0;
    for (Word class = FIRST_ENEMY; class < LAST_ENEMY; ++class) {
        const Word enemy = (Word)CALL(F_FIND, class, 0xffff);
        if (!enemy || !H(enemy + C_HEALTH) || H(enemy + C_STATE) & 0x18 || H(enemy + C_ACTION) == HELD_ACTION) continue;
        const Word on = (Word)W(enemy + C_ACTOR);
        if (!on || !in_the_air(s, enemy, on, g[GRAB_ENEMY_HEIGHT])) continue;
        const int32_t depth = W(a + A_Z) - W(on + A_Z);
        if ((depth < 0 ? -depth : depth) >= 0x2000) continue;
        const Word kind = (Word)H(on + A_KIND), root = kind < GRAB_KINDS ? cast->grab_roots[kind] : 0;
        if (!root) continue;
        Word file = (Word)W(on + A_FILE);
        if (kind == 2) { /* he lets his staff go, which takes a process */
            file = (Word)W(VA(G_MONK_FILE));
            if (!W(VA(G_FREE_CONTROLLERS))) continue;
        }
        if (!file || (Word)W(file + 4 * GRAB_ROOT) != root) continue;
        int32_t dy = W(a + A_Y) - W(on + A_Y), dx = W(a + A_X) - W(on + A_X);
        if (dy < 0) dy = -dy;
        if (dx < 0) dx = -dx;
        if (dy >= g[GRAB_REACH_Y] * 512 || dx >= nearest) continue;
        nearest = dx;
        best = enemy;
    }
    return best;
}
/* How long a frame shows, when each has `rate` half steps. */
static int frame_steps(int frame, int rate)
{
    return ((frame + 1) * rate + 1) / 2 - (frame * rate + 1) / 2;
}
static int32_t grab_time(const Cast *cast)
{
    const int32_t *g = grab_of(cast);
    return (cast->animation[g[GRAB_REACHING]].frames * g[GRAB_REACHING_RATE] + 1) / 2 +
           (cast->animation[g[GRAB_HOLDING]].frames * g[GRAB_HOLDING_RATE] + 1) / 2 + g[GRAB_PAUSE] + 8;
}
/* A function of the game for another process than the current one. */
static void call_as(Machine *s, Word c, Word f, Word a)
{
    const Word now = current(s);
    PW(VA(G_CURRENT), c);
    CALL(f, a);
    PW(VA(G_CURRENT), now);
}
static void enemy_step(Machine *s, Word enemy)
{
    if (W(W(enemy + C_CURSOR))) call_as(s, enemy, F_ADVANCE, (Word)W(enemy + C_ACTOR));
}

static void grab_process(Act *x)
{
    enum { ENEMY, ON, CLASS, PART, AT, COUNT };
    Machine *s = x->s;
    int32_t *v = x->v;
    const int32_t *g = grab_of(x->cast);
    switch (x->at) {
    case 0:
        v[ENEMY] = (int32_t)in_reach(s, x->cast, current(s));
        if (!v[ENEMY]) goto falls;
        {
            const Word c = current(s), a = actor(s), enemy = (Word)v[ENEMY], on = (Word)W(enemy + C_ACTOR);
            v[ON] = (int32_t)on;
            v[CLASS] = H(enemy + C_CLASS);
            if (H(on + A_KIND) == 2) call_as(s, enemy, F_MONK, on);
            PW(c + C_ENEMY, enemy);
            PW(c + C_PARENT, on);
            PW(enemy + C_ENEMY, c);
            PW(enemy + C_PARENT, a);
            const int faces = W(on + A_X) < W(a + A_X) ? LEFT : 0;
            if ((H(a + A_FLAGS) & LEFT) != faces) CALL(F_FLIP, a);
            if ((H(on + A_FLAGS) & LEFT) == faces) CALL(F_FLIP, on);
            CALL(F_INPUT, a, VA(BUSY_INPUT));
            if (!act_rival(s)) PH(VA(G_LOCK), 1);
            CALL(F_STOP, a);
            PH(c + C_STATE, H(c + C_STATE) | 0x10);
            PH(c + C_ACTION, HELD_ACTION);
            CALL(F_STOP, on);
            PH(enemy + C_STATE, H(enemy + C_STATE) | 4);
            PH(enemy + C_ACTION, HELD_ACTION);
            PW(on + A_RENDER, W(on + A_RENDER) | 0x100);
            CALL(F_INSTALL, enemy, act_start(ACT_GRABBED, 0));
            const Word file = (Word)W(on + A_FILE);
            PW(enemy + C_CURSOR, file + (Word)W(file + 4 * GRAB_ROOT));
            enemy_step(s, enemy);
        }
        for (v[PART] = 0; v[PART] < 2; ++v[PART]) {
            if (v[PART])
                for (v[COUNT] = g[GRAB_PAUSE]; v[COUNT]; --v[COUNT]) SLEEP(1, 1);
            set_cursor(s, x->cast->animation[g[v[PART] ? GRAB_HOLDING : GRAB_REACHING]].at);
            for (v[AT] = 0; v[AT] < x->cast->animation[g[v[PART] ? GRAB_HOLDING : GRAB_REACHING]].frames; ++v[AT]) {
                if ((Word)CALL(F_FIND, (Word)v[CLASS], 0xffff) != (Word)v[ENEMY] || W((Word)v[ENEMY] + C_ACTOR) != v[ON] ||
                    H((Word)v[ENEMY] + C_ACTION) != HELD_ACTION || !H((Word)v[ENEMY] + C_HEALTH))
                    goto falls;
                advance(s);
                if (v[PART]) enemy_step(s, (Word)v[ENEMY]);
                for (v[COUNT] = frame_steps(v[AT], g[v[PART] ? GRAB_HOLDING_RATE : GRAB_REACHING_RATE]); v[COUNT]; --v[COUNT]) SLEEP(2, 1);
            }
        }
        if ((Word)CALL(F_FIND, (Word)v[CLASS], 0xffff) != (Word)v[ENEMY] || W((Word)v[ENEMY] + C_ACTOR) != v[ON] ||
            H((Word)v[ENEMY] + C_ACTION) != HELD_ACTION || !H((Word)v[ENEMY] + C_HEALTH))
            goto falls;
        CALL(F_INSTALL, (Word)v[ENEMY], act_start(ACT_RELEASED, 0));
        for (v[COUNT] = g[GRAB_AFTER]; v[COUNT]; --v[COUNT]) SLEEP(3, 1);
    falls:
        PH(current(s) + C_ACTION, FALL_ACTION);
        PW(current(s) + C_EACH_STEP, 0);
        more(x, 0, FALL_RATE);
        more(x, 1, (Word)-1);
        DO(4, F_JUMP, actor(s), 0, (Word)g[GRAB_DROP_Y], (Word)g[GRAB_DROP_GRAVITY]);
        DO(5, F_EXIT, actor(s));
        PW(current(s) + C_CALLBACK, VA(F_CONTROL));
        CALL(F_INSTALL, current(s), VA(F_CONTROL));
        for (;;) DO(6, F_SWITCH, current(s) + 8);
    }
}

static const SoulStep *bounce_of(const Act *x, int n)
{
    return &x->cast->book[grab_of(x->cast)[GRAB_BOUNCES] + n];
}
static void grabbed_process(Act *x, bool released)
{
    enum { COUNT, HIM };
    Machine *s = x->s;
    int32_t *v = x->v;
    const int32_t *g = grab_of(x->cast);
    const SoulStep *bounce;
    switch (x->at) {
    case 0:
        if (!released) {
            v[HIM] = W(current(s) + C_ENEMY);
            for (v[COUNT] = grab_time(x->cast); v[COUNT]; --v[COUNT]) {
                const Word him = (Word)v[HIM];
                if (!player(s) || player(s) != him || (Word)W(him + C_ENEMY) != current(s) || W(him + C_ACTOR) != W(current(s) + C_PARENT) ||
                    H(him + C_ACTION) != HELD_ACTION)
                    break;
                SLEEP(1, 1);
            }
        }
        PW(actor(s) + A_NO_FLOOR, 0);
        PW(actor(s) + A_RENDER, W(actor(s) + A_RENDER) & ~0x100);
        PH(current(s) + C_ACTION, FALL_ACTION);
        PW(current(s) + C_EACH_STEP, 0);
        more(x, 0, FALL_RATE);
        more(x, 1, (Word)-1);
        if (!released) {
            DO(2, F_JUMP, actor(s), 0, 0, (Word)bounce_of(x, 0)->v[BOUNCE_GRAVITY]);
            goto out;
        }
        DO(3, F_JUMP, actor(s), (Word)g[GRAB_SLAM_X], (Word)g[GRAB_SLAM_Y], (Word)g[GRAB_SLAM_GRAVITY]);
        DO(4, F_IMPACT, 0);
        CALL(F_EXPERIENCE, current(s), 12); /* as for the usual throw */
        PH(x->frame + F_LEFT, g[GRAB_DAMAGE]);
        CALL(F_DAMAGE, current(s), x->frame + F_LEFT);
        for (v[COUNT] = 0; bounce_of(x, v[COUNT])->form != SOUL_NONE; ++v[COUNT]) {
            bounce = bounce_of(x, v[COUNT]);
            PW(current(s) + C_EACH_STEP, 0);
            more(x, 0, LAND_RATE);
            more(x, 1, LAND_POSE);
            DO(5, F_JUMP, actor(s), (Word)bounce->v[BOUNCE_X], (Word)bounce->v[BOUNCE_Y], (Word)bounce->v[BOUNCE_GRAVITY]);
        }
    out:
        DO(6, F_EXIT, actor(s));
        for (;;) SLEEP(7, 1);
    }
}

/* ---- Cryo Overdrive --------------------------------------------------------- */

enum { PULSE_STALE = 16, PULSE_SOUND = 0x3b, FREEZE = 0x2c, BLOCK_AND_RUN = 0xc, REFUSED = 0x4000, ALLOWED = 0x8000 };
static bool pulsing(Machine *s)
{
    return act_notes(s)->pulse_left > 0 && W(VA(G_PAUSED_CLOCK)) - act_notes(s)->pulse_beat < PULSE_STALE;
}
static void pulse_begin(Act *x)
{
    Machine *s = x->s;
    const Word c = player(s);
    if (pulsing(s) || !c || H(c + C_ICE) < ICE_FULL) return;
    PH(c + C_ICE, 0);
    act_notes(s)->pulse_left = x->cast->overdrive.time;
    act_notes(s)->pulse_beat = W(VA(G_PAUSED_CLOCK));
    act_notes(s)->pulse_at = 0;
    create(x, PULSE_CLASS, ACT_PULSE, 0);
    CALL(F_PLAY, PULSE_SOUND, 0, (Word)(Signed)(int8_t)CALL(F_PAN, 0));
}
static void pulse_process(Act *x)
{
    Machine *s = x->s;
    const unsigned colors = x->cast->overdrive.colors, fade = (unsigned)x->cast->overdrive.fade;
    switch (x->at) {
    case 0:
        for (;;) {
            const int32_t now = W(VA(G_PAUSED_CLOCK)), passed = now - act_notes(s)->pulse_beat, left = act_notes(s)->pulse_left - (passed < 0 || passed >= PULSE_STALE ? 0 : passed);
            const Word him = player(s) ? player_actor(s) : 0;
            act_notes(s)->pulse_beat = now;
            act_notes(s)->pulse_left = left > 0 ? left : 0;
            if (left <= 0 && him) {
                PH(him + A_FLAGS, H(him + A_FLAGS) | LIT);
                tint(s, him, 0x808080);
            }
            if (left <= 0 || !him) break;
            const unsigned at = (unsigned)act_notes(s)->pulse_at % (colors * fade), t = at % fade;
            const uint32_t from = x->cast->overdrive.color[at / fade], to = x->cast->overdrive.color[(at / fade + 1) % colors];
            uint32_t rgb = 0;
            for (int i = 16; i >= 0; i -= 8) rgb |= ((from >> i & 0xff) * (fade - t) * 2 + (to >> i & 0xff) * t * 2 + fade) / (2 * fade) << i;
            PH(him + A_FLAGS, H(him + A_FLAGS) & ~LIT);
            tint(s, him, rgb);
            act_notes(s)->pulse_at = (at + 1) % (colors * fade);
            SLEEP(1, 1);
        }
        GONE(2);
    }
}

/* ---- Beside the player -------------------------------------------------------- */

/* Smoke around him, from time to time. The scheduler has just finished. */
static void puff(Machine *s, const Cast *cast)
{
    Act act = {.s = s, .cast = cast};
    if (H(VA(G_STATE)) >= 2 || H(VA(G_STAGE_STATE)) != 2) return;
    const Word c = player(s);
    if (!c || !H(c + C_HEALTH) || H(c + C_SEEN) & STEALTH) return;
    const Word a = (Word)W(c + C_ACTOR), file = owner_file(s);
    if (!a || a != (Word)W(VA(G_PLAYER_ACTOR)) || H(a + A_KIND) != PLAYER_KIND || !file || file != (Word)W(a + A_FILE)) return;
    if (act_notes(s)->puff_wait) {
        act_notes(s)->puff_wait--;
        return;
    }
    const SoulStep *bursts = &cast->book[cast->puffs[PUFFS_BURSTS]], *burst = &bursts[act_notes(s)->puff_burst];
    act_notes(s)->puff_wait = burst->v[BURST_STEPS] - 1;
    act_notes(s)->puff_burst = burst[1].form == SOUL_NONE ? 0 : act_notes(s)->puff_burst + 1;
    /* Only when none of the last ones is left, so that the textures come back
     * in the right order. The menu has another list of processes. */
    bool here = false;
    int most = 64;
    for (Word at = (Word)W(VA(G_CONTROLLERS)); at; at = (Word)W(at)) {
        if (!most--) return;
        here |= at == c;
        if (H(at + C_CLASS) == EFFECT_CLASS && W(at + 0x700) == cast->puffs[PUFFS_EFFECT] + 1) return;
    }
    if (!here) return;
    /* No process runs now, and a new one goes behind the current one. */
    PW(VA(G_CURRENT), VA(G_CONTROLLERS));
    for (int i = 0; i < 4; i += 2)
        effect(&act, a, cast->puffs[PUFFS_EFFECT], burst->v[BURST_X1 + i] + cast->puffs[PUFFS_X], burst->v[BURST_Y1 + i] + cast->puffs[PUFFS_Y], FRONT, ACT_EFFECT, 0);
    PW(VA(G_CURRENT), 0);
}

enum { HIT_SEAM = 0x2df14, THROW_REACHES = 0x5bcd4, THROW_THROWS = 0x5bdc8, THROW_RELEASES = 0x5bdf8, ROPE_DRAW = 0x188c8, SCHEDULED = 0x131ac };

/* ---- Between two calls --------------------------------------------------------- */

ActKind act_kind(Machine *s, Word pc)
{
    if (pc != VA(ACT_DISPATCH + ACT_NEXT)) return ACTS;
    return (ActKind)(word_at(s, s->cpu.r[29] + F_WHO) / ACT_EACH);
}

/* The human binding and opponent use the same scheduler continuation. */
static void technique(Act *x)
{
    Machine *s = x->s;
    const Word a = actor(s);
    const NativeMove *move = native_move(H(a + A_KIND), (unsigned)x->who - 1);
    if (!move) machine_fail(s, "Invalid native command", x->who);
    switch (x->at) {
    case 0:
        CALL(F_BEGIN, a);
        PH(current(s) + C_ACTION, SPECIAL);
        DO(1, move->entry, 0);
        s->cpu.r[4] = a;
        leave(x, VA(F_EXIT));
        break;
    }
}

/* Reactions and recovery can replace this idle process at any wait. */
static void drive(Act *x)
{
    Machine *s = x->s;
    Fighters *p = fighters(s);
    Fighter *f = &p->fighter[1];
    const Word a = actor(s);
    switch (x->at) {
    case 0:
        CALL(0x8408, 0);
        CALL(F_STOP, a);
        PH(current(s) + C_STATE, H(current(s) + C_STATE) & ~0x1c);
        CALL(0x2ff50, 0);
        x->v[0] = STILL;
        for (;;) {
            SLEEP(1, 1);
            if (s->step < 60 && p->training) continue;
            const int mode = !f->scripted ? p->lesson.behavior :
                f->pending || (f->pressed & 0xf0) ? ATTACKING :
                f->pad & 8 ? BLOCKING : f->pad & 0x1000 ? JUMPING : f->pad & 0xa000 ? FOLLOWING : STILL;
            if (mode != STILL && H(a + A_KIND) == 2) CALL(F_MONK, a);
            const int dx = (W(player_actor(s) + A_X) >> 8) - (W(W(target(s) + C_ACTOR) + A_X) >> 8);
            const int distance = dx < 0 ? -dx : dx;
            CALL(F_FACE, a);
            if (mode == BLOCKING) {
                if (x->v[0] != BLOCKING) {
                    x->v[0] = BLOCKING;
                    DO(2, 0x32810, 0);
                }
                continue;
            }
            /* Stop outside ordinary body contact. Walking at a stationary
             * player through the separation radius pushes both to the wall. */
            const bool follow = f->scripted ? mode == FOLLOWING :
                (mode == FOLLOWING && distance > 96) || (mode == ATTACKING && distance > 65);
            if (x->v[0] != (follow ? FOLLOWING : STILL)) {
                CALL(F_STOP, a);
                if (follow) {
                    CALL(0x30484, 1);
                    CALL(F_RATE, 3);
                    PH(current(s) + C_ACTION, 0x305);
                } else CALL(0x2ff50, 0);
                x->v[0] = follow ? FOLLOWING : STILL;
            }
            if (follow) {
                const bool left = f->scripted ? (f->pad & 0x8000) != 0 : dx > 0;
                PW(a + A_XSPEED, left ? -0x38000 : 0x38000);
            }
            CALL(0x3174c, 0);
            if (!f->scripted && s->step < f->next) continue;
            if (mode == JUMPING) {
                s->cpu.r[4] = 0;
                f->next = s->step + 36;
                leave(x, VA(0x31fb4));
                return;
            }
            if (mode != ATTACKING) continue;
            const unsigned count = p->training ? native_count_moves(p->lesson.enemy, p->training == TRAINING_V3) : 0;
            const unsigned command = f->scripted ? fighter_command(s, f, count) :
                count && !(f->choice & 1) && distance < 220 ? (f->choice / 2) % count + 1 : 0;
            if (command) {
                f->choice++;
                f->next = s->step + 48;
                leave(x, act_start(ACT_DRIVE, command));
                return;
            }
            if (f->scripted) {
                if (f->pending && f->pending <= x->cast->moves) {
                    x->who = (int)f->pending - 1;
                    if (x->cast->move[x->who].v[MOVE_PROGRAM] >= 0 && allowed(x)) {
                        leave(x, act_start(ACT_MOVE, (unsigned)x->who));
                        return;
                    }
                }
                if (!(f->pressed & 0xf0)) continue;
                leave(x, VA(f->pressed & 0x60 ? 0x4d280 : 0x4d3a8));
                return;
            }
            if (x->cast->moves && !(f->choice & 1)) {
                for (unsigned i = 0; i < x->cast->moves; i++) {
                    const unsigned move = (f->choice / 2 + i) % x->cast->moves;
                    x->who = (int)move;
                    if (x->cast->move[move].v[MOVE_PROGRAM] < 0 || !allowed(x)) continue;
                    ++f->choice;
                    f->next = s->step + 40;
                    leave(x, act_start(ACT_MOVE, move));
                    return;
                }
            }
            if (follow) continue;
            const bool kick = (f->choice++ & 2) != 0;
            f->next = s->step + 32;
            leave(x, VA(kick ? 0x4d280 : 0x4d3a8));
            return;
        }
    }
}

static void act_next(Machine *s, const Cast *cast)
{
    Act act = {.s = s, .cast = cast, .frame = s->cpu.r[29], .result = (int32_t)s->cpu.r[2]}, *x = &act;
    const Word given[4] = {s->cpu.r[4], s->cpu.r[5], s->cpu.r[6], s->cpu.r[7]};
    const Word who = word_at(s, x->frame + F_WHO);
    const ActKind kind = (ActKind)(who / ACT_EACH);
    x->who = (int)(who % ACT_EACH);
    x->at = (int)word_at(s, x->frame + F_AT);
    for (Word i = 0; x->at && i < STATE; ++i) x->v[i] = (int32_t)word_at(s, x->frame + F_STATE + 4 * i);
    if (kind == ACT_DRIVE && x->who > 0) technique(x);
    else if (kind == ACT_DRIVE) drive(x);
    else if (kind == ACT_MOVE) action(x);
    else if (kind == ACT_TEST) {
        const CastCommand *c = &cast->command[x->who];
        if (((Word)H(VA(G_HELD) - (act_rival(s) ? 2 : 0)) & c->held) != c->held || elsewhere(x, c->move)) { /* the lines after it */
            s->cpu.r[4] = c->next;
            leave(x, VA(F_PARSE));
        } else {
            x->who = c->move;
            x->result = allowed(x) ? ALLOWED : REFUSED;
            leave(x, 0);
        }
    } else if (kind == ACT_TRANSFER) {
        if (act_rival(s)) leave(x, act_start(ACT_MOVE, (unsigned)x->who));
        else {
            /* The table has room for few, so each takes the same place in turn. */
            PW(VA(G_TRANSFERS) + 4 * FIRST_TRANSFER, act_start(ACT_MOVE, (unsigned)x->who));
            s->cpu.r[4] = FIRST_TRANSFER;
            leave(x, VA(F_TRANSFER));
        }
    } else if (kind == ACT_SHOT) shot_process(x);
    else if (kind == ACT_REACTION) reaction(x);
    else if (kind == ACT_EFFECT || kind == ACT_MARKER) effect_process(x, kind == ACT_MARKER);
    else if (kind == ACT_HELD) held_process(x);
    else if (kind == ACT_BLINK) blink_process(x);
    else if (kind == ACT_VANISH) vanish_process(x);
    else if (kind == ACT_AFTERIMAGE) afterimage_process(x);
    else if (kind == ACT_QUAKE) quake_process(x);
    else if (kind == ACT_JUMP) jump_step(x);
    else if (kind == ACT_PULSE) pulse_process(x);
    else if (kind == ACT_PULSE_TEST) {
        /* It never becomes an action, so the game goes on as before. */
        pulse_begin(x);
        x->result = REFUSED;
        leave(x, 0);
    } else if (kind == ACT_RUN || kind == ACT_STICK || kind == ACT_LETGO) {
        const Word table = kind == ACT_RUN ? cast->run_table : kind == ACT_STICK ? cast->stick_table : cast->release_table;
        s->cpu.r[4] = table;
        leave(x, kind != ACT_RUN || (H(VA(G_HELD)) & BLOCK_AND_RUN) == BLOCK_AND_RUN ? VA(F_PARSE) : 0);
    } else if (kind == ACT_PUNCH) {
        act_press_punch(s, act_notes(s));
        for (int i = 0; i < 4; ++i) s->cpu.r[4 + i] = given[i];
        leave(x, VA(F_STOCK_PUNCH));
    } else if (kind == ACT_BLOCK) {
        const Word c = (Word)W(current(s) + C_JUMP_OWNER);
        const bool his = c && c == player(s) && CALL(F_TIER, (Word)W(VA(G_EXPERIENCE))) >= SH(VA(cast->move[cast->grab].gate) + 2) && in_reach(s, cast, c);
        for (int i = 0; i < 4; ++i) s->cpu.r[4 + i] = given[i];
        if (his) {
            s->cpu.r[4] = 1;
            s->cpu.r[5] = cast->move[cast->grab].v[MOVE_PROGRAM] >= 0 ? act_start(ACT_MOVE, (unsigned)cast->grab) : act_start(ACT_GRAB, 0);
        }
        leave(x, his ? VA(F_INPUT_TRANSFER) : VA(F_STOCK_BLOCK));
    } else if (kind == ACT_SAY) { /* a script's sound: the word after it says which */
        const Word at = (Word)W(current(s) + C_CURSOR);
        PW(current(s) + C_CURSOR, at + 4);
        play(x, W(at));
        leave(x, 0);
    } else if (kind == ACT_FLIGHT) {
        apart(s);
        leave(x, 0);
    } else if (kind == ACT_GRAB) grab_process(x);
    else if (kind == ACT_SHIELD) shield_process(x);
    else grabbed_process(x, kind == ACT_RELEASED);
    for (Word i = 0; i < STATE; ++i) put32(s, x->frame + F_STATE + 4 * i, (Word)x->v[i]);
    put32(s, x->frame + F_AT, (Word)x->at);
    s->cpu.r[2] = (Word)x->result;
    s->cpu.r[25] = x->to;
}

/* ---- Hooks ------------------------------------------------------------------------ */

/* File 0x23 aliases several poses to +0x474. For the armed guard's
 * launch this would select a descriptor at +0x20002, past the 0x1c7c0
 * bytes in the file. Wait for the first frame read to preserve replays
 * through the preceding tick, when the guard is still armed. */
static void fortress_launch_frame(Machine *s, Word a)
{
    enum { LAUNCH = 30, ALIAS = 0x474 };
    const Word file = (Word)W(VA(G_FORTRESS_WEAPON_FILE));
    const Word c = current(s);
    if (!file || !c || (Word)W(c + C_CURSOR) != file + ALIAS) return;
    if (a != actor(s) || H(a + A_KIND) != 15 || (Word)W(a + A_FILE) != file) return;
    if (H(c + C_ACTION) != 0x503 || !H(c + C_AIRBORNE)) return;
    if (W(file + 4 * LAUNCH) != ALIAS || W(file + ALIAS) != 0x20002) return;

    /* grunt_drop_weapon switches to file 0x22 and selects idle. Restore
     * the launch cursor in that file, then let animation_advance run. */
    CALL(F_GRUNT_DROP, a);
    pose(s, LAUNCH);
}

unsigned act_hooks(const Cast *cast, ExtensionHook *hooks)
{
    const struct {
        Word pc;
        bool wanted;
    } all[ACT_HOOKS] = {{ACT_DISPATCH + ACT_NEXT, true}, {HIT_SEAM, cast->overdrive.colors != 0}, {SCHEDULED, cast->puffing},
                        {ROPE_DRAW, true}, {THROW_REACHES, cast->throw_sound[0] >= 0}, {THROW_THROWS, cast->throw_sound[1] >= 0},
                        {THROW_RELEASES, cast->throw_sound[2] >= 0}, {F_HIGH_LAUNCH, true}, {F_ADVANCE, true}};
    unsigned n = 0;
    bool ropes = false;
    for (unsigned i = 0; i < cast->shots; ++i) ropes |= cast->shot[i][SHOT_ROPE] >= 0;
    for (unsigned i = 0; i < ACT_HOOKS; ++i)
        if (all[i].wanted && (all[i].pc != ROPE_DRAW || ropes))
            hooks[n++] = (ExtensionHook){VA(all[i].pc), all[i].pc == F_ADVANCE ? FORTRESS_BANK : 0};
    return n;
}

bool act_service(Machine *s, Word pc, const Cast *cast)
{
    const Word at = pc - 0x80000000u;
    if (at == ACT_DISPATCH + ACT_NEXT) {
        act_next(s, cast);
        return true;
    }
    if (at == F_HIGH_LAUNCH) {
        /* SOUL combo strike 3 can reach reaction_heavy_high_launch
         * against a partial weapon bank. Its airborne motion selects
         * primary 30. Let the victim's own process switch to the complete
         * bank and spawn the detached weapon before the original reaction.
         * Never replace an available animation or hide a bad descriptor. */
        const Word a = actor(s);
        const int kind = H(a + A_KIND);
        if ((kind == 2 || kind == 5) && W((Word)W(a + A_FILE) + 4 * 30) == -1)
            CALL(F_MONK, a);
    } else if (at == F_ADVANCE) {
        fortress_launch_frame(s, s->cpu.r[4]);
    } else if (at == HIT_SEAM) {
        /* The strike's reaction has just been read, and its damage waits in
         * the caller's frame. */
        if (pulsing(s) && s->cpu.r[30] != player(s)) {
            s->cpu.r[2] = FREEZE << 8 | (s->cpu.r[2] & 0xff);
            put16(s, s->cpu.r[29] + 0x36, 0);
        }
    } else if (at == SCHEDULED)
        puff(s, cast);
    else if (at == ROPE_DRAW)
        rope_drawn(s, s->cpu.r[17]);
    else {
        const int stage = at == THROW_REACHES ? 0 : at == THROW_THROWS ? 1 : 2;
        Act act = {.s = s, .cast = cast};
        if (player(s) == (stage == 1 ? s->cpu.r[16] : current(s))) play(&act, cast->throw_sound[stage]);
    }
    return false;
}

/* ---- Instructions ---------------------------------------------------------------- */

Word act_start(ActKind kind, unsigned index)
{
    return VA(ACT_DISPATCH) + ACT_STARTS + 8 * (kind * ACT_EACH + index);
}

static void store(uint8_t *p, Word word)
{
    for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(word >> (24 - 8 * i));
}

void act_code(uint8_t out[ACT_SIZE], bool independent)
{
    /* t9: which start this was, and later where to go. */
    const Word code[] = {
        0x27bd0000 | (-FRAME & 0xffff),                    /* addiu sp, sp, -FRAME */
        0xafbf0000 | F_BACK, 0xafb90000 | F_WHO,           /* sw ra; sw t9 */
        0xafa00000 | F_AT,                                 /* sw zero */
        0x0c000000 | ((ACT_DISPATCH + ACT_NEXT) >> 2), 0,           /* jal next */
        0x0320f809, 0,                                     /* jalr t9 */
        0x08000000 | ((ACT_DISPATCH + 0x10) >> 2), 0,   /* j to the call of next */
        0, 0, 0, 0, 0, 0,
        0x8fb90000 | F_TAIL, 0x8fbf0000 | F_BACK,          /* lw t9; lw ra */
        0x03200008, 0x27bd0000 | FRAME, 0, 0,              /* jr t9; addiu sp, sp, FRAME */
        0x03e00008, 0                                      /* next: act_service is there first */
    };
    /* Older clips see exactly their original set of entry points. */
    const Word starts = (independent ? ACTS : ACT_DRIVE) * ACT_EACH;
    memset(out, 0, ACT_STARTS + 8 * starts);
    for (size_t i = 0; i < sizeof code / sizeof *code; ++i) store(out + 4 * i, code[i]);
    for (Word i = 0; i < starts; ++i) {
        store(out + ACT_STARTS + 8 * i, 0x08000000 | (ACT_DISPATCH >> 2)); /* j entry */
        store(out + ACT_STARTS + 8 * i + 4, 0x24190000 | i);                  /* addiu t9, zero, i */
    }
}
