#include "build.h"
#include "extension.h"
#include <stdlib.h>
#include <string.h>

/* Resident code and data: from an address to the place in the cartridge. */
#define ROM(va) ((Word)(va) - 0x7ffff400u)
#define TEMPLE(va) ((Word)(va) - 0x802eda3cu + 0xcb11c) /* the function of the opening */
#define EARTH(va) ((Word)(va) - 0x802ece30u + 0xd8b90)
#define HERE(b) ((b)->at + (b)->size)

/* ---- Writing ----------------------------------------------------------------- */

static void half_to(uint8_t *p, Word n)
{
    p[0] = (uint8_t)(n >> 8);
    p[1] = (uint8_t)n;
}
static void word_to(uint8_t *p, Word n)
{
    half_to(p, n >> 16);
    half_to(p + 2, n);
}
static Word word_from(const uint8_t *p)
{
    return (Word)p[0] << 24 | (Word)p[1] << 16 | (Word)p[2] << 8 | p[3];
}

/* A build owns a single data allocation. Remember offsets or guest
 * addresses across writes, since growth can move its host buffer. */
static bool begin_build(Build *b, Regions *owner, Word initial)
{
    b->owner = owner;
    b->region = region_new(owner, initial);
    if (!b->region) return false;
    b->at = b->region->base;
    return true;
}

static bool finish_build(Build *b)
{
    return !b->full && region_resize(b->region, b->size);
}

static uint8_t *room(Build *b, unsigned size)
{
    if (b->full || size > UINT32_MAX - b->size) {
        b->full = true;
        return NULL;
    }
    Word need = b->size + size, capacity = b->region->size;
    if (need > capacity) {
        Word more = capacity + capacity / 2;
        if (!(more > need && region_resize(b->region, more)) && !region_resize(b->region, need)) {
            if (b->region->next && need > b->region->next->base - b->at) b->retry_size = need;
            b->full = true;
            return NULL;
        }
    }
    uint8_t *p = b->region->bytes + b->size;
    b->size = need;
    return p;
}
static void put(Build *b, Word n)
{
    uint8_t *p = room(b, 4);
    if (p) word_to(p, n);
}
static void align(Build *b, unsigned to)
{
    if (b->size % to) room(b, to - b->size % to);
}
/* A word that says where `to` lies, seen from his file. */
static void note(Build *b, Word at, Word to)
{
    if (b->words == b->words_room) {
        const unsigned more = b->words_room ? 2 * b->words_room : 4096;
        BuildWord *grown = realloc(b->word, more * sizeof *grown);
        if (!grown) {
            b->full = true;
            return;
        }
        b->word = grown;
        b->words_room = more;
    }
    b->word[b->words++] = (BuildWord){at, to};
}
static void link(Build *b, Word to)
{
    note(b, HERE(b), to);
    put(b, 0);
}

/* ---- The body ---------------------------------------------------------------- */

enum { MOST_LOWERED = 128, PHASES_OF_GAME = 8 };
typedef struct {
    const Character *c;
    Build *b;
    uint32_t image[SPRITES_MOST]; /* addresses */
    Word shape[SPRITES_MOST], clear;
    struct {
        int sprite, down;
        Word shape;
    } lowered[MOST_LOWERED];
    unsigned lowered_count;
    Word token[TOKENS_MOST]; /* where each lies, 0: nowhere yet */
    Word say; /* the place of what plays a script's sound among the game's callbacks */
    bool silent;     /* his scripts play nothing */
    Word lying;      /* in the script of a fall */
    int fall_frames; /* in that script */
} Body;

/* A frame is a list of parts, here one. The word before a part is where the
 * game notes its texture. */
static Word shape(Build *b, Word image, int width, int height, int x, int y)
{
    const Word at = HERE(b);
    link(b, at + 8);
    put(b, 0);
    link(b, image);
    put(b, (Word)width << 16 | (Word)height);
    put(b, (Word)x << 16 | ((Word)y & 0xffff));
    return at;
}
static Word sprite_shape(Body *y, int sprite, int down)
{
    const CharacterPicture *p = &y->c->sprite[sprite];
    if (!down) {
        if (!y->shape[sprite]) y->shape[sprite] = shape(y->b, y->image[sprite], p->width, p->height, p->x, p->y);
        return y->shape[sprite];
    }
    for (unsigned i = 0; i < y->lowered_count; ++i)
        if (y->lowered[i].sprite == sprite && y->lowered[i].down == down) return y->lowered[i].shape;
    const Word at = shape(y->b, y->image[sprite], p->width, p->height, p->x, p->y - down);
    if (y->lowered_count < MOST_LOWERED) {
        y->lowered[y->lowered_count].sprite = sprite;
        y->lowered[y->lowered_count].down = down;
        y->lowered[y->lowered_count++].shape = at;
    }
    return at;
}

/* The token and the picture that a frame of the animation shows. */
static int frame_token(const Character *c, int animation, int frame)
{
    for (int t = c->animation[animation].first;; ++t)
        if ((c->token[t].kind == TOKEN_SHOW || c->token[t].kind == TOKEN_QUICK) && !frame--) return t;
}
static Word frame_shape(Body *y, int animation, int frame)
{
    const CharacterToken *t = &y->c->token[frame_token(y->c, animation, frame)];
    return sprite_shape(y, t->a, t->b);
}

static void body_pictures(Body *y)
{
    size_t size = 0;
    uint32_t *at = malloc(SPRITES_MOST * sizeof *at);
    uint8_t *data = at ? body_encode(y->c->sprite, y->c->sprites, at, &size) : NULL;
    align(y->b, 16);
    const Word base = HERE(y->b);
    uint8_t *to = data && size <= UINT32_MAX ? room(y->b, (unsigned)size) : NULL;
    if (!to || y->b->full) y->b->full = true;
    else memcpy(to, data, size);
    for (unsigned i = 0; data && i < y->c->sprites; ++i) y->image[i] = base + at[i];
    free(at);
    free(data);
}

/* Which animation comes to lie where: twice the same way, first only to
 * learn the places. */
static void scripts(Body *y, bool write)
{
    static const uint8_t words[] = {[TOKEN_END] = 1, [TOKEN_SHOW] = 1, [TOKEN_QUICK] = 2, [TOKEN_GO] = 2, [TOKEN_FLIP] = 1, [TOKEN_MOVE] = 2, [TOKEN_RATE] = 3, [TOKEN_SOUND] = 3};
    const Character *c = y->c;
    Build *b = y->b;
    const int stance = character_animation(c, "stance"), lying = character_animation(c, "lying");
    Word at = HERE(b);
    for (unsigned i = 0; i < c->animations; ++i) {
        const int first = c->animation[i].first;
        bool again = false;
        for (unsigned k = 0; k < i && !again; ++k) again = c->animation[k].first == first;
        if (again) continue;
        /* The game plays some scripts back to their start, picking something up
         * for one, and stops at the end of whatever lies before them. When he
         * stops blocking it begins two pictures before the end, which is
         * already outside if there is only one. */
        if (write) put(b, 0), put(b, 0);
        at += 8;
        /* It ends where the next one begins. */
        unsigned end = c->tokens, phases = 0, last = c->tokens;
        for (unsigned k = 0; k < c->animations; ++k)
            if (c->animation[k].first > first && (unsigned)c->animation[k].first < end) end = (unsigned)c->animation[k].first;
        for (unsigned t = (unsigned)first; t < end; ++t) {
            const CharacterToken *k = &c->token[t];
            phases += k->kind == TOKEN_END;
            if (k->kind == TOKEN_SOUND && y->silent) {
                y->token[t] = at;
                continue;
            }
            if (k->kind == TOKEN_SHOW || k->kind == TOKEN_QUICK) last = t;
            if (!write) {
                y->token[t] = at;
                at += 4u * words[k->kind];
                continue;
            }
            switch ((TokenKind)k->kind) {
            case TOKEN_END: put(b, 0); break;
            case TOKEN_SHOW: link(b, sprite_shape(y, k->a, k->b)); break;
            case TOKEN_QUICK: put(b, 5), link(b, sprite_shape(y, k->a, k->b)); break;
            case TOKEN_GO: put(b, 1), link(b, y->token[k->a]); break;
            case TOKEN_FLIP: put(b, 2); break;
            case TOKEN_MOVE: put(b, 3), put(b, (Word)(Signed)k->a); break;
            case TOKEN_RATE: put(b, 6), put(b, 1), put(b, (Word)k->a); break;
            case TOKEN_SOUND: {
                /* Keep loop targets and random choices. Even a reused dash sample
                 * should still play during an attack. */
                const bool stride = (int)i == character_animation(c, "run") ||
                                    (int)i == character_animation(c, "run-start") ||
                                    (int)i == character_animation(c, "walk-forward") ||
                                    (int)i == character_animation(c, "walk-backward");
                put(b, 6), put(b, y->say), put(b, (Word)k->a | (stride ? QUIET_STRIDE : 0));
                break;
            }
            }
        }
        /* The game goes on from the end of a fall to the picture after it. */
        const bool falls = character_animation(c, "knockdown") == (int)i;
        if (falls) {
            if (write) {
                y->lying = HERE(b);
                y->fall_frames = c->animation[i].frames;
                link(b, lying < 0 ? frame_shape(y, (int)i, c->animation[i].frames - 1) : frame_shape(y, lying, 0));
                put(b, 0);
            }
            at += 8;
            ++phases;
        }
        /* A state can ask for a phase that a character doesn't have. The game
         * looks for the end of the stance behind its sixth word, also when the
         * stance is shorter, so what follows is the way back to it. */
        const Word start = y->token[first];
        for (; phases < PHASES_OF_GAME; ++phases) {
            const bool back = (int)i == stance;
            at += back ? 12 : 8;
            if (!write) continue;
            if (back) put(b, 1), link(b, start);
            else link(b, frame_shape(y, stance, 0));
            put(b, 0);
        }
        /* Who asks for still more stays on the last picture. */
        if (last < end) {
            if (write) put(b, 1), link(b, y->token[last]);
            at += 8;
        }
    }
}

/* ---- His file --------------------------------------------------------------------- */

enum { FIRST_ENTRIES = 0x41, SECOND_ENTRIES = 0x2b, SECOND_TABLE = 0x104, STOCK_SCRIPTS = 0x1b0, STOCK_SCRIPTS_END = 0x14ac, MOST_ROLES = 128, STOCK_EFFECTS = 0x3e544,
       FIRST_EFFECT = 0x1394 }; /* pictures of effects that stand before the scripts' end */
static Word entry_of(const StateSlot *s)
{
    return (s->table ? SECOND_TABLE : 0) + 4u * s->slot;
}
static bool stock_frame(const uint8_t *file, Word v)
{
    if (v < STOCK_SCRIPTS_END || v + 16 > FIGHTER_FILE_SIZE || v & 3 || word_from(file + v) != v + 8 || word_from(file + v + 4)) return false;
    const Word image = word_from(file + v + 8);
    return image + 4 <= FIGHTER_FILE_SIZE && file[image] == 5;
}

/* Which of so many pictures is the k-th of `count`. */
static int spread(unsigned k, unsigned count, int pictures)
{
    return count > 1 ? (int)((2 * k * (unsigned)(pictures - 1) + count - 1) / (2 * (count - 1))) : 0;
}

/* Scripts of the game that stay, since what they show in between isn't his,
 * and where the pictures of him lie in them. An animation of this name takes
 * these places, evenly if it has more or fewer pictures. The other one stands
 * in for a character without it. On a rope every picture has a second part,
 * the leg behind the rope, which an animation doesn't have. */
enum { PLACES_MOST = 13 };
static const struct {
    const char *name, *other;
    uint16_t at[PLACES_MOST]; /* 0 behind the last */
} placed[] = {
    {"rope-climb", "jump", {0x334, 0x340, 0x34c, 0x358, 0x364, 0x370, 0x37c, 0x388}},
    {"rope-turn", "rope-climb", {0x39c, 0x3a8, 0x3b4}},
    {"rope-catch", "rope-climb", {0x320, 0x324}},
    {"rope-hit", "hit-high", {0x84c, 0x850, 0x854}},
    {"ledge-grab", "jump", {0x290, 0x294, 0x298, 0x29c, 0x2a0, 0x2a4, 0x2a8, 0x2ac}},
    {"ledge-hang", "ledge-grab", {0x2b4, 0x2b8, 0x2bc, 0x2c0, 0x2c4, 0x2c8}},
    {"duck", NULL, {0x2e4, 0xf2c}},
    {"balance", NULL, {0xf30, 0xf34, 0xf38, 0xf3c, 0xf4c}},
    {"cast", "throw", {0xda0, 0xda4, 0xda8, 0xdac, 0xdb0, 0xdcc, 0xdd0, 0xdf8, 0xe14, 0xe18, 0xe40, 0xe44, 0xe48}},
};

/* The tables point to his own scripts. What the game's other scripts still
 * show, such as him in the hands of a boss, becomes the picture of his that
 * is nearest to it. */
static void his_file(Body *y, const uint8_t *file)
{
    static const char *const roles[] = {"flipped", "knockdown", "stumble", "forward-flip", "back-flip", "lying", "long-fall"};
    enum { TWO_PARTS = 16 };
    const Character *c = y->c;
    Build *b = y->b;
    struct {
        Word was, now;
    } role[MOST_ROLES];
    unsigned known = 0;
    const int stance = character_animation(c, "stance");
    const Word standing = frame_shape(y, stance, 0);
    for (Word at = 0; at < 4 * (FIRST_ENTRIES + SECOND_ENTRIES); at += 4) {
        /* The state with this place, or else one that the game gives the same script. */
        const StateSlot *found = NULL;
        for (const StateSlot *s = state_slots; s->name; ++s) {
            if (entry_of(s) == at) {
                found = s;
                break;
            }
            if (!found && word_from(file + at) && word_from(file + entry_of(s)) == word_from(file + at)) found = s;
        }
        if (!found) continue;
        const int own = character_animation(c, found->name), falls = character_animation(c, "knockdown");
        if (own < 0 && falls >= 0 && !strcmp(found->name, "impaled")) /* the end of a fall */
            note(b, at, y->token[frame_token(c, falls, c->animation[falls].frames - 1)]);
        if (own < 0 && !word_from(file + at)) continue;
        note(b, at, y->token[c->animation[own < 0 ? stance : own].first]);
    }
    for (unsigned r = 0; r < sizeof roles / sizeof *roles; ++r) {
        const StateSlot *s = state_slots;
        while (strcmp(s->name, roles[r])) ++s;
        const int own = character_animation(c, roles[r]);
        Word at = word_from(file + entry_of(s));
        unsigned frames = 0;
        while (own >= 0 && stock_frame(file, word_from(file + at + 4 * frames))) ++frames;
        for (unsigned k = 0; k < frames && known < MOST_ROLES; ++k) {
            const int place = spread(k, frames, c->animation[own].frames);
            const Word was = word_from(file + at + 4 * k);
            bool seen = false;
            for (unsigned i = 0; i < known; ++i) seen |= role[i].was == was;
            if (seen) continue;
            role[known].was = was;
            role[known++].now = frame_shape(y, own, place);
        }
    }
    Word done[STOCK_SCRIPTS_END / 4] = {0};
    for (unsigned i = 0; i < sizeof placed / sizeof *placed; ++i) {
        int own = character_animation(c, placed[i].name);
        for (const char *other = placed[i].other; own < 0 && other;) {
            own = character_animation(c, other);
            const char *next = NULL;
            for (unsigned k = 0; k < sizeof placed / sizeof *placed; ++k)
                if (!strcmp(placed[k].name, other)) next = placed[k].other;
            other = next;
        }
        unsigned count = 0;
        while (count < PLACES_MOST && placed[i].at[count]) ++count;
        for (unsigned k = 0; own >= 0 && k < count; ++k) {
            const Word at = placed[i].at[k], was = word_from(file + at);
            if (!stock_frame(file, was)) continue;
            done[at / 4] = frame_shape(y, own, spread(k, count, c->animation[own].frames));
            bool seen = known == MOST_ROLES;
            for (unsigned n = 0; n < known; ++n) seen |= role[n].was == was;
            if (seen) continue;
            role[known].was = was;
            role[known++].now = done[at / 4];
        }
    }
    for (Word at = STOCK_SCRIPTS; at < STOCK_SCRIPTS_END; at += 4) {
        const Word v = word_from(file + at);
        if (!stock_frame(file, v) || v >= STOCK_EFFECTS) continue;
        Word now = standing;
        for (unsigned i = known; i-- > 0;)
            if (role[i].was == v) now = role[i].now;
        if (done[at / 4]) now = done[at / 4];
        if (word_from(file + at - 4) == TWO_PARTS) now = y->clear;
        note(b, at, now);
    }
}

/* ---- Pictures of moves ---------------------------------------------------------------- */

typedef struct {
    int picture, shift, down;
    Word image, shape;
} Drawn;
typedef struct {
    Drawn drawn[2 * ROWS_MOST];
    unsigned count;
} Drawings;

static Word drawing(Build *b, const Character *c, Drawings *d, int picture, int shift, int down)
{
    const CharacterPicture *p = &c->picture[picture];
    Word image = 0;
    for (unsigned i = 0; i < d->count; ++i) {
        if (d->drawn[i].picture != picture || d->drawn[i].shift != shift) continue;
        if (d->drawn[i].down == down) return d->drawn[i].shape;
        image = d->drawn[i].image;
    }
    if (!image) {
        const unsigned stride = ((unsigned)p->width + 3) & ~3u, size = 4 + stride * (unsigned)p->height;
        align(b, 4);
        image = HERE(b);
        uint8_t *to = room(b, size);
        if (b->full) return 0;
        for (int v = 0; v < p->height; ++v)
            for (int u = 0; u < p->width; ++u) {
                const uint8_t color = p->pixels[v * p->width + u];
                to[4 + (unsigned)v * stride + (unsigned)u] = (uint8_t)(color ? color + shift : 0);
            }
    }
    put(b, 0);
    const Word at = shape(b, image, p->width, p->height, p->x, p->y - down);
    if (d->count < sizeof d->drawn / sizeof *d->drawn) d->drawn[d->count++] = (Drawn){picture, shift, down, image, at};
    return at;
}

/* Logical count 64. palette_upload can still read 256 colors, as can
 * effect_process. Give each transfer its own zero-filled tail. */
static Word palette(Build *b, const CharacterPalette *first, const CharacterPalette *second)
{
    enum { SECOND = ART_COLORS_MOST, COPIED = 64 };
    put(b, COPIED);
    const Word at = HERE(b);
    uint8_t *to = room(b, PALETTE_BYTES);
    if (!to) return 0;
    for (int i = 0; i < COPIED; ++i) half_to(to + 2 * i, i < first->count ? first->color[i] : second && i >= SECOND && i < SECOND + second->count ? second->color[i - SECOND] : 0);
    return at;
}

/* A picture for each step. Afterwards it goes on from `loop`, or stops. */
typedef struct {
    Word at;
    int steps, width, height;
} Script;
static Script script(Build *b, const Character *c, Drawings *d, RowList rows, int shift, int loop, bool timed)
{
    Word shapes[ROWS_MOST];
    Script out = {0};
    for (int i = 0; i < rows.count; ++i) {
        const CharacterRow *r = &c->row[rows.first + i];
        const CharacterPicture *p = &c->picture[r->picture];
        shapes[i] = drawing(b, c, d, r->picture, shift, r->down);
        if (p->width > out.width) out.width = p->width;
        if (p->height > out.height) out.height = p->height;
    }
    out.at = HERE(b);
    Word again = 0;
    for (int i = 0; i < rows.count; ++i) {
        if (i == loop) again = HERE(b);
        const int steps = timed ? c->row[rows.first + i].steps : 1;
        for (int k = 0; k < steps; ++k) link(b, shapes[i]);
        out.steps += steps;
    }
    if (loop == rows.count) again = HERE(b) - 4; /* the last one stays */
    if (again) {
        put(b, 1);
        link(b, again);
    }
    put(b, 0);
    return out;
}
enum { STOPS = -1 };

static void arts(Build *b, const Character *c, Drawings *d)
{
    for (unsigned i = 0; i < c->arts; ++i) {
        const CharacterArt *a = &c->art[i];
        CastArt *out = &b->cast.art[i];
        const bool other = a->impact_palette >= 0 && a->impact_palette != a->palette;
        const RowList *lists[] = {&a->flight, &a->held, &a->tension, &a->impact, &a->away};
        out->palette = palette(b, &c->palette[a->palette], other ? &c->palette[a->impact_palette] : NULL);
        Script s = script(b, c, d, a->flight, 0, a->loop, true);
        out->flight = s.at;
        out->entry = HERE(b);
        link(b, out->flight);
        for (int k = 0; k < ART_DIRECTIONS; ++k)
            if (a->direction[k].count) out->direction[k] = script(b, c, d, a->direction[k], 0, 0, true).at;
        if (a->held.count) {
            out->held = script(b, c, d, a->held, 0, STOPS, false).at;
            out->held_frames = a->held.count;
        }
        if (a->tension.count) {
            s = script(b, c, d, a->tension, 0, a->tension.count, true);
            out->tension = s.at;
            out->tension_steps = s.steps;
            out->tension_width = s.width;
        }
        if (a->away.count) out->away = script(b, c, d, a->away, 0, 0, true).at;
        if (a->impact.count) {
            s = script(b, c, d, a->impact, other ? ART_COLORS_MOST : 0, STOPS, true);
            out->impact = s.at;
            out->impact_steps = s.steps;
        }
        /* One texture for all of its pictures. */
        for (unsigned k = 0; k < 5 + ART_DIRECTIONS; ++k) {
            const RowList rows = k < 5 ? *lists[k] : a->direction[k - 5];
            for (int n = 0; n < rows.count; ++n) {
                const CharacterPicture *p = &c->picture[c->row[rows.first + n].picture];
                if (p->width > out->width) out->width = p->width;
                if (p->height > out->height) out->height = p->height;
            }
        }
    }
    for (unsigned i = 0; i < c->effects; ++i) {
        const CharacterEffect *e = &c->effect[i];
        CastEffect *out = &b->cast.effect[i];
        const Script s = script(b, c, d, e->frames, 0, STOPS, false);
        *out = (CastEffect){.script = s.at, .palette = palette(b, &c->palette[e->palette], NULL), .width = s.width, .height = s.height, .steps = e->steps,
                            .reserve = e->reserve, .drift_x = e->drift[0], .drift_y = e->drift[1], .keep = e->keep};
    }
}

/* ---- Strikes and combos --------------------------------------------------------------------- */

/* Entries of the reaction table that wait without end and that no strike of
 * the game names. 0x0D waits too, but two enemies hold the player with it.
 * From 0x40 on they are entries of the blocked table behind it: 0x49 and 0x4D
 * wait as well, but code loads them by their own address. */
static const uint8_t reaction_slots[REACTIONS_MOST] = {0x2b, 0x23, 0x4c, 0x4e, 0x53, 0x54};
enum { REACTION_TABLE = 0xa1d90, BLOCKED_REACTION = 5 };

static void strike_record(Build *b, int32_t *box, const int32_t *strike, int32_t *place)
{
    align(b, 16);
    *place = (int32_t)HERE(b);
    for (int i = 0; i < 2; ++i) put(b, (Word)box[2 * i] << 16 | ((Word)box[2 * i + 1] & 0xffff));
    const int reaction = strike[STRIKE_REACTION];
    put(b, (Word)(reaction >= OWN_REACTION ? reaction_slots[reaction - OWN_REACTION] : reaction) << 24 | BLOCKED_REACTION << 16 |
               (Word)strike[STRIKE_DAMAGE] << 8 | (Word)strike[STRIKE_CHIP]);
    put(b, (strike[STRIKE_GRAB] ? 3u : 1u) << 16);
}
static void strike_part(Build *b, int32_t part)
{
    if (part < 0) return;
    int32_t *v = b->cast.book[part].v;
    strike_record(b, v, v, &v[STRIKE_PLACE]);
}
typedef struct {
    Build *b;
    CastMove *move;
    Body *body;
} Walk;
static void step_strikes(void *context, SoulStep *s)
{
    const Walk *w = context;
    if (s->form == DO_RISE) strike_part(w->b, s->v[RISE_STRIKE]);
    if (s->form == DO_LEAP) strike_part(w->b, s->v[LEAP_STRIKE]);
    if (s->form == DO_STRIKE) strike_part(w->b, s->v[TRY_STRIKE]);
    if (s->form == DO_MOTION) {
        strike_part(w->b, s->v[MOTION_STRIKE]);
        for (SoulStep *p = &w->b->cast.book[s->v[MOTION_POSES]]; p->form != SOUL_NONE; ++p) {
            if (p->v[POSE_PICTURE] < 0 && !p->v[POSE_HIDDEN]) continue;
            const Word drawn = p->v[POSE_HIDDEN] ? w->body->clear : sprite_shape(w->body, p->v[POSE_PICTURE], p->v[POSE_DOWN]);
            align(w->b, 4);
            put(w->b, 0);
            const Word one = HERE(w->b); /* a script of one picture, which stays */
            link(w->b, drawn);
            put(w->b, 1);
            link(w->b, one);
            p->v[POSE_PICTURE] = (int32_t)one;
        }
    }
    w->move->moves |= s->form == DO_MOVE || s->form == DO_MOTION;
    w->move->passes |= s->form == DO_PASS || (s->form == DO_MOTION && s->v[MOTION_PASSES]);
}

static void combos(Build *b, const Character *c, Image *image)
{
    enum { ROOTS = 0xa1c70, KICK_ROOT = 0xa1ce8, KNOCKBACK_STRIKE = KNOCKBACK_RECORD + 0xc00, DAMAGE = 10, OPTION = 16, LAST = 0x80 };
    static const uint32_t stock[2] = {0x800b10b0, 0x800b10f0};
    align(b, 16);
    const Word base = HERE(b);
    for (unsigned i = 0; i < c->options; ++i) {
        const ComboOption *o = &c->option[i];
        put(b, (o->last ? (Word)LAST << 24 : 0) | (Word)o->within << 16 | o->hit);
        put(b, (Word)o->rate << 24 | (Word)o->button << 16 | o->recover);
        put(b, (Word)o->strike << 24 | (Word)o->when << 16);
        put(b, o->then >= 0 ? base + OPTION * (Word)o->then : (Word)o->wait);
    }
    for (int i = 0; i < 2; ++i)
        if (c->combo[i] >= 0) {
            b->cast.combo[i] = base + OPTION * (Word)c->combo[i];
            if (image) image_expect(image, i ? KICK_ROOT : ROOTS, stock[i], b->cast.combo[i]);
        }
    if (image && c->knockback_damage && !*image->error) image->data[KNOCKBACK_STRIKE + DAMAGE] = (uint8_t)c->knockback_damage;
}

uint32_t character_walk(const Character *c, unsigned back)
{
    const Word base = back ? 0x00042066 : 0x00032ecc;
    const Word rate = c && c->walk_rate[back] ? (Word)c->walk_rate[back] : base >> 16;
    const Word speed = c && c->walk_speed[back] ? (Word)c->walk_speed[back] : base & 0xffff;
    return rate << 16 | speed;
}

/* The blows that everybody has. The game keeps their records for the player alone; only how far
 * they reach is the fighter's own, what they do stays as it is balanced for the game's enemies. */
static void normals(const Character *c, Image *image)
{
    static const struct {
        uint32_t at, x_y;
    } normal_records[NORMAL_STRIKES] = {
        {0xb0134, 0x00420006}, {0xb0144, 0x00470014}, {0xb0104, 0x003c000a}, {0xb0114, 0x004f002a}, {0xb01e4, 0x004a0000}, {0xb0154, 0x00550067}, {0xb0194, 0x0030ffee},
        {0xb0164, 0x004d0034}, {0xb0184, 0x004e0060}, {0xb0174, 0x004d0035}, {0xb01b4, 0x0040ffef}, {0xb01a4, 0x0041000c}, {0xb01d4, 0x0041000c}, {0xb01c4, 0x0042001f}};
    for (int i = 0; i < NORMAL_STRIKES; ++i) {
        const int16_t *box = c->strike[i];
        if (!box[2]) continue;
        image_expect(image, normal_records[i].at, normal_records[i].x_y, (Word)box[0] << 16 | ((Word)box[1] & 0xffff));
        image_put(image, normal_records[i].at + 4, (Word)box[2] << 16 | (Word)box[3]);
    }
    enum { STANCE_RATES = 0xa044c + 4, FOUR_KINDS = 0x06060606 };
    image_expect(image, STANCE_RATES, FOUR_KINDS, (FOUR_KINDS & 0xffffff) | (Word)c->stance_rate << 25);
    /* How he walks forward and back: steps for each picture, and the speed. */
    for (unsigned i = 0; i < 2; i++)
        image_expect(image, i ? 0xa04f4 : 0xa047c, character_walk(NULL, i), character_walk(c, i));
}

/* ---- Commands ----------------------------------------------------------------------------------- */

enum { COMMAND_SIZE = 0x2c };
static void command(Build *b, uint16_t mask, bool air, Word condition, Word action, int window, const uint8_t *right, const uint8_t *left, int count)
{
    uint8_t *p = room(b, COMMAND_SIZE);
    if (!p) return;
    memset(p, 0, COMMAND_SIZE);
    half_to(p, mask);
    half_to(p + 2, mask);
    word_to(p + 4, air);
    word_to(p + 8, condition);
    word_to(p + 12, action);
    half_to(p + 16, (Word)window);
    for (int i = 0; i < count; ++i) {
        half_to(p + 18 + 2 * i, right[i]);
        half_to(p + 30 + 2 * i, left[i]);
    }
}

static void commands(Build *b, const Character *c, Image *image, const uint8_t *clean)
{
    static const struct {
        uint8_t table;
        unsigned keep;
        Word record;
    } kept[] = {{TABLE_HIGH_PUNCH, KEEP_SPINE_RIP, 0x800b1028}, {TABLE_HIGH_PUNCH, KEEP_POLAR_BLAST, 0x800b1054}, {TABLE_HIGH_PUNCH, KEEP_FREEZE_ON_CONTACT, 0x800b1080},
                {TABLE_LOW_PUNCH, KEEP_ICE_CLONE, 0x800b0f0c}, {TABLE_LOW_PUNCH, KEEP_ICE_BLAST, 0x800b0f38}};
    static const struct {
        Word load, table;
    } loads[TABLES] = {{0x8003c88c, 0x800b1028}, {0x8003c9d8, 0x800b0f0c}, {0x8003c95c, 0x800b0f68}, {0x8003c850, 0x800b0f98}};
    enum { TWICE_WINDOW = 60, BLOCK_AND_RUN = 0xc };
    Cast *cast = &b->cast;
    Word at[TABLES_ALL] = {0};
    bool aside = false, upward = false, downward = false;
    align(b, 16);
    for (unsigned i = 0; i < c->commands; ++i) cast->command[i] = (CastCommand){c->command[i].move, c->command[i].held, 0};
    cast->commands = c->commands;
    for (int t = 0; t < TABLES_ALL; ++t) {
        const Word start = HERE(b);
        if (t == TABLE_RUN && c->overdrive.colors) {
            static const uint8_t right[] = {9, 9}, left[] = {8, 8};
            command(b, BLOCK_AND_RUN, false, act_start(ACT_PULSE_TEST, 0), 0, TWICE_WINDOW, right, left, 2);
        }
        for (unsigned i = 0; i < c->commands; ++i) {
            const CharacterCommand *k = &c->command[i];
            if (k->table != t) continue;
            command(b, k->mask, c->move[k->move].v[MOVE_AIR] || c->move[k->move].v[MOVE_AIR_ONLY], act_start(ACT_TEST, i), act_start(ACT_TRANSFER, (unsigned)k->move), k->window, k->right, k->left, k->count);
            cast->command[i].next = HERE(b);
            if (t == TABLE_STICK) {
                aside |= k->mask == 0xa000;
                upward |= k->right[0] == 6;
                downward |= k->right[0] == 7;
            }
        }
        for (unsigned i = 0; i < sizeof kept / sizeof *kept; ++i)
            if (kept[i].table == t && c->keeps >> kept[i].keep & 1) {
                uint8_t *p = room(b, COMMAND_SIZE);
                if (!p) return;
                memcpy(p, clean + ROM(kept[i].record), COMMAND_SIZE);
            }
        if (HERE(b) == start && t >= TABLES) continue;
        put(b, 0); /* no buttons: the end */
        at[t] = start;
    }
    memcpy(cast->attacks, at, sizeof cast->attacks);
    cast->run_table = at[TABLE_RUN];
    cast->stick_table = at[TABLE_STICK];
    cast->release_table = at[TABLE_RELEASE];
    if (!image) return; /* A second player owns tables without changing P1's loads. */
    for (int t = 0; t < TABLES; ++t) {
        const Word lui = 0x3c04800b, low = 0x24840000 | (loads[t].table & 0xffff);
        image_expect(image, ROM(loads[t].load), lui, 0x3c040000 | (at[t] + 0x8000) >> 16);
        image_expect(image, ROM(loads[t].load) + 4, low, 0x24840000 | (at[t] & 0xffff));
    }
    /* What the game does when a button goes down or up. */
    const struct {
        bool wanted;
        Word at, old;
        ActKind act;
    } events[] = {{at[TABLE_RUN] != 0, 0x800a0434, 0x8003c7e8, ACT_RUN}, {cast->grab >= 0, 0x800a059c, 0x8003c984, ACT_BLOCK},
                  {at[TABLE_RELEASE] != 0, 0x800a04ac, 0x8003c870, ACT_PUNCH}, {at[TABLE_RELEASE] != 0, 0x800a0a7c, 0, ACT_LETGO},
                  {aside, 0x800a07f4, 0, ACT_STICK}, {aside, 0x800a086c, 0, ACT_STICK}, {upward, 0x800a0704, 0x8003c7f0, ACT_STICK},
                  {downward, 0x800a077c, 0, ACT_STICK}};
    for (unsigned i = 0; i < sizeof events / sizeof *events; ++i)
        if (events[i].wanted) image_expect(image, ROM(events[i].at), events[i].old, act_start(events[i].act, 0));
}

/* ---- Help ------------------------------------------------------------------------------------------ */

static void help(Build *b, const Character *c, Image *image, const uint8_t *clean)
{
    enum { HELP = 0xa78a0, LINES = 64 };
    for (Word place = 0; place < POWERS; ++place) { /* the table may be in another order by now */
        const Word old = image_word(image, HELP + 4 * place);
        Word power = 0;
        while (power < POWERS && word_from(clean + HELP + 4 * power) != old) ++power;
        if (power == POWERS) {
            image_fail(image, "The help of a power has changed", HELP + 4 * place);
            return;
        }
        const char *text = c->help[power];
        if (*text == '=') continue;
        Word line[LINES];
        unsigned count = 0;
        while (*text && count + 2 < LINES) {
            const size_t size = strcspn(text, "/|");
            line[count++] = HERE(b);
            uint8_t *to = room(b, (unsigned)(size + 4) & ~3u);
            if (!to) return;
            memcpy(to, text, size);
            text += size;
            if (*text == '|') line[count++] = 1; /* a gap between parts */
            text += *text != 0;
        }
        image_put(image, HELP + 4 * place, HERE(b));
        for (unsigned i = 0; i < count; ++i) put(b, line[i]);
        put(b, 0);
    }
}

/* ---- All of it --------------------------------------------------------------------------------------- */

/* Where the game asks for a power's place in the order of experience. */
static const Word gates[POWERS] = {0x4a418, 0, 0x4a4f4, 0x4a3bc, 0x4a2a8, 0x509a0, 0x3cb28, 0x5a9dc, 0x4a6b4};

static void grab_files(Cast *cast, const Image *image)
{
    static const uint8_t files[][2] = {{0, 0x88}, {1, 0x89}, {2, 0x89}, {3, 0x8b}, {9, 0x25}, {0xd, 0x1f}, {0xe, 0x22}, {0x14, 0x8e}, {0x1a, 0x8c}};
    for (unsigned i = 0; i < sizeof files / sizeof *files; ++i) {
        uint32_t start, end;
        image_file(image, files[i][1], &start, &end);
        cast->grab_roots[files[i][0]] = image_word(image, start + 4 * 0x26);
    }
}

/* The game shows whoever is frozen in one row of blues, from dark to light.
 * His colors get those that the game's own fighter has for the same light. */
static void freeze(uint8_t *file, const uint16_t *color)
{
    uint8_t ice[2 * BODY_COLORS];
    memcpy(ice, file + FROZEN_PALETTE, sizeof ice);
#define LIGHT(n) (2 * ((n) & 31) + 5 * ((n) >> 5 & 31) + ((n) >> 10 & 31))
    for (int i = 1; i < BODY_COLORS; ++i) {
        int best = 1, least = 1 << 20;
        for (int k = 1; k < BODY_COLORS; ++k) {
            const uint8_t *p = file + FIGHTER_PALETTE + 2 * k;
            const int away = LIGHT(color[i]) - LIGHT(p[0] << 8 | p[1]);
            if (away * away < least) {
                least = away * away;
                best = k;
            }
        }
        memcpy(file + FROZEN_PALETTE + 2 * i, ice + 2 * best, 2);
    }
#undef LIGHT
}

/* Pictures and scripts of the body. The shapes come first, since a script's
 * words have to follow each other. */
static void body(Body *y)
{
    const Character *c = y->c;
    Build *b = y->b;
    body_pictures(y);
    b->blank = HERE(b);
    room(b, 4 + 64);
    put(b, 0);
    y->clear = shape(b, b->blank, 8, 8, 0, 0);
    b->sprites = c->sprites;
    for (unsigned i = 0; i < c->sprites; ++i) b->image[i] = y->image[i];
    for (unsigned t = 0; t < c->tokens; ++t)
        if (c->token[t].kind == TOKEN_SHOW || c->token[t].kind == TOKEN_QUICK) sprite_shape(y, c->token[t].a, c->token[t].b);
    scripts(y, false);
    scripts(y, true);
}

/* The game picks pictures of a fall by their places in its script. */
static const struct {
    Word at, frame;
} picks[RIVAL_HOOKS] = {{0x8003636c, 1}, {0x8004f188, 3}, {0x80036310, 4}, {0x80036644, 7}, {0x800699dc, 7}};
static Word pick(const Body *y, Word start, unsigned i)
{
    const Word last = (Word)y->fall_frames - 1;
    return picks[i].frame == 7 ? y->lying - start : 4 * (picks[i].frame < last ? picks[i].frame : last);
}

static void falls(const Body *y, Image *image)
{
    const int fall = character_animation(y->c, "knockdown");
    if (fall < 0) return;
    const Word start = y->token[y->c->animation[fall].first];
    for (unsigned i = 0; i < RIVAL_HOOKS; ++i)
        image_expect(image, ROM(picks[i].at), 0x24420000 | 4 * picks[i].frame, 0x24420000 | pick(y, start, i));
}

static void programs(Body *y, Drawings *d)
{
    Build *b = y->b;
    Cast *cast = &b->cast;
    const Character *c = y->c;
    arts(b, c, d);
    cast->arts = c->arts;
    cast->effects = c->effects;

    /* Moves and what hangs on them. */
    cast->moves = c->moves;
    for (unsigned i = 0; i < c->moves; ++i) {
        CastMove *m = &cast->move[i];
        memcpy(m->v, c->move[i].v, sizeof m->v);
        m->gate = gates[m->v[MOVE_POWER]];
        if (m->v[MOVE_GRAB] >= 0) cast->grab = (int)i;
        if (m->v[MOVE_PROGRAM] >= 0) {
            Character view = {.book = {.step = cast->book}};
            character_steps(&view, m->v[MOVE_PROGRAM], step_strikes, &(Walk){b, m, y});
        }
    }
    cast->shots = c->shots;
    memcpy(cast->shot, c->shot, sizeof cast->shot);
    for (unsigned i = 0; i < c->shots; ++i) {
        const int32_t strike = cast->shot[i][SHOT_STRIKE], checks = cast->shot[i][SHOT_CHECKS];
        strike_part(b, strike);
        strike_part(b, cast->shot[i][SHOT_BLAST]);
        for (int32_t k = checks; k >= 0 && cast->book[k].form != SOUL_NONE; ++k)
            strike_record(b, cast->book[k].v, cast->book[strike].v, &cast->book[k].v[STRIKE_PLACE]);
    }
    cast->reactions = c->reactions;
    memcpy(cast->reaction, c->reaction, sizeof cast->reaction);
}

void character_build(Build *b, Regions *layout, const Character *c, Image *image, const uint8_t *clean)
{
    enum { PATCHED_RATE = 0x2f7a0, FILE_BASE = 0xa0f34, TRANSFER_LIMIT = 0x4b654 };
    Body *y = calloc(1, sizeof *y);
    Drawings *d = calloc(1, sizeof *d);
    Cast *cast = &b->cast;
    memset(b, 0, sizeof *b);
    cast->book = malloc((c->book.count + 1) * sizeof *cast->book);
    if (!y || !d || !cast->book || !begin_build(b, layout, 4096)) {
        image_fail(image, "no memory", 0);
        free(y);
        free(d);
        return;
    }
    y->c = c;
    y->b = b;
    memcpy(cast->book, c->book.step, c->book.count * sizeof *cast->book);
    cast->grab = -1;
    character_sounds(b, c, image);
    enum { CALLBACKS = (int)0x8009f95c }; /* the game reads a script's callback there, and the words go on to ours */
    align(b, 4);
    y->say = (HERE(b) - (Word)CALLBACKS) / 4;
    put(b, act_start(ACT_SAY, 0));
    cast->sounds = c->sounds;

    body(y);
    for (unsigned i = 0; i < c->animations; ++i) cast->animation[i] = (CastAnimation){y->token[c->animation[i].first], c->animation[i].frames};
    cast->animations = c->animations;
    uint8_t *file = image->data + FIGHTER_FILE_ROM;
    if (memcmp(file, clean + FIGHTER_FILE_ROM, FIGHTER_FILE_SIZE)) image_fail(image, "The fighter's file has changed", FIGHTER_FILE_ROM);
    his_file(y, clean + FIGHTER_FILE_ROM);
    freeze(file, c->body_color);
    for (int i = 0; i < BODY_COLORS; ++i) half_to(file + FIGHTER_PALETTE + 2 * i, c->body_color[i]);
    falls(y, image);

    programs(y, d);
    for (unsigned i = 0; i < c->reactions; ++i) image_expect(image, REACTION_TABLE + 4u * reaction_slots[i], 0x8004e0c0, act_start(ACT_REACTION, i));
    combos(b, c, image);
    normals(c, image);
    commands(b, c, image, clean);
    image_expect(image, TRANSFER_LIMIT, 0x2cc20003, 0x2cc20004);
    for (int i = 0; i < POWERS; ++i)
        if (c->needs[i] >= 0 && gates[i] && gates[c->needs[i]]) image_put(image, gates[i] + 0xc00, image_word(image, gates[c->needs[i]] + 0xc00));
    grab_files(cast, image);

    /* The rest of what is his. */
    cast->puffing = c->puffing;
    memcpy(cast->puffs, c->puffs, sizeof cast->puffs);
    memcpy(cast->throw_sound, c->throw_sound, sizeof cast->throw_sound);
    cast->overdrive.time = c->overdrive.time;
    cast->overdrive.fade = c->overdrive.fade;
    cast->overdrive.colors = c->overdrive.colors;
    memcpy(cast->overdrive.color, c->overdrive.color, sizeof cast->overdrive.color);
    image_expect(image, PATCHED_RATE, 0x24040002, 0x24040000 | (Word)c->run_rate);
    image_expect(image, FILE_BASE, 0, 0x80291c10);
    /* Who falls onto the spikes in Earth is shown by a picture of the game's
     * own fighter from another file. If its colors can't be had, the game
     * shows a state of the player instead. So they never can, and the state
     * is "impaled", from its start. */
    image_expect(image, EARTH(0x802f4828), 0x0c00714a, 0x00001021);
    image_expect(image, EARTH(0x802f4870), 0x24050008, 0x2405000d);
    image_expect(image, EARTH(0x802f4880), 0x2442001c, 0x24420000);
    help(b, c, image, clean);
    if (!finish_build(b)) image_fail(image, "Cannot allocate character data", b->size);
    if (!*image->error && !character_icons(image, c, clean)) image_fail(image, "The icons don't fit", 0);
    free(y);
    free(d);
}

void build_free(Build *b)
{
    if (b->region) region_remove(b->owner, b->region);
    free(b->word);
    free(b->cast.book);
    memset(b, 0, sizeof *b);
}

void build_arrives(Machine *s, const Build *b, Word address)
{
    memcpy(span_out(s, b->at, b->size), b->region->bytes, b->size);
    for (unsigned i = 0; address && i < b->words; ++i) {
        const BuildWord *w = &b->word[i];
        put32(s, w->at & 0x80000000u ? w->at : address + w->at, w->to - (0x80000000u | (address & 0x7fffffffu)));
    }
}

/* ---- The rival ------------------------------------------------------------ */

/* P2 uses a separate set of normal records. Use the same selector
 * mapping and baseline rules as P1, without inheriting P1's geometry or
 * changing a native Scorpion in the other slot. */
static void rival_normals(Rival *r, const Character *c, const uint8_t *clean)
{
    const int box_index[] = {2, 3, 0, 1, 5, 7, 9, 8, 6, 11, 10, 13, 12, 4, -1, -1};
    const Word lists = ROM(0x800af340);
    const Word player = ROM(word_from(clean + lists + 4 * 4));
    const Word host = ROM(word_from(clean + lists + 4 * 0x12));
    Build *b = &r->body;
    align(b, 4);
    for (unsigned i = 0; i < RIVAL_NORMALS; i++) {
        const Word at = ROM(word_from(clean + player + 4 * i));
        r->original[i] = word_from(clean + host + 4 * i);
        r->normal[i] = HERE(b);
        const int16_t *box = box_index[i] < 0 ? NULL : c->strike[box_index[i]];
        if (box && box[2]) {
            put(b, (Word)box[0] << 16 | ((Word)box[1] & 0xffff));
            put(b, (Word)box[2] << 16 | (Word)box[3]);
        } else {
            put(b, word_from(clean + at));
            put(b, word_from(clean + at + 4));
        }
        put(b, word_from(clean + at + 8));
        put(b, word_from(clean + at + 12));
    }
    /* combo_run uses the shared knockback record after the opener. */
    r->original[RIVAL_NORMALS] = 0x80000000u | KNOCKBACK_RECORD;
    r->normal[RIVAL_NORMALS] = HERE(b);
    uint8_t *record = room(b, 16);
    if (record) {
        memcpy(record, clean + KNOCKBACK_RECORD + 0xc00, 16);
        if (c->knockback_damage) record[10] = (uint8_t)c->knockback_damage;
    }
}

static bool try_rival(Rival *r, Regions *layout, const Character *c, const uint8_t *clean, Word initial, Image *duel, bool human)
{
    Build *b = &r->body;
    memset(r, 0, sizeof *r);
    Body *y = calloc(1, sizeof *y);
    if (!y || !begin_build(b, layout, initial)) {
        free(y);
        return false;
    }
    /* Temple reads 256 colors starting at DOUBLE_PALETTE. The frozen
     * effect starts even later. The end of the file is not the end of
     * the transfer. Keep both reads inside this allocation. */
    b->size = FROZEN_PALETTE + PALETTE_BYTES;
    uint8_t *file = b->region->bytes;
    memcpy(file, clean + FIGHTER_FILE_ROM, FIGHTER_FILE_SIZE);
    if (c) {
        y->c = c;
        y->b = b;
        y->silent = !duel;
        if (duel) {
            y->say = (HERE(b) - 0x8009f95cu) / 4;
            put(b, act_start(ACT_SAY, 0));
        }
        body(y);
        his_file(y, clean + FIGHTER_FILE_ROM);
        file = b->region->bytes; /* body and his_file can both grow the region */
        freeze(file, c->body_color);
        for (int i = 0; i < BODY_COLORS; ++i) {
            half_to(file + FIGHTER_PALETTE + 2 * i, c->body_color[i]);
            half_to(file + DOUBLE_PALETTE + 2 * i, c->body_color[i]);
        }
        const int fall = character_animation(c, "knockdown");
        if (fall >= 0) r->fall = y->token[c->animation[fall].first];
        for (unsigned i = 0; r->fall && i < RIVAL_HOOKS; ++i) r->fall_at[i] = r->fall + pick(y, r->fall, i);
        if (duel) {
            Cast *cast = &b->cast;
            Drawings *d = calloc(1, sizeof *d);
            cast->book = malloc((c->book.count + 1) * sizeof *cast->book);
            if (!d || !cast->book) {
                free(d);
                free(y);
                return false;
            }
            memcpy(cast->book, c->book.step, c->book.count * sizeof *cast->book);
            cast->grab = -1;
            cast->animations = c->animations;
            for (unsigned i = 0; i < c->animations; ++i)
                cast->animation[i] = (CastAnimation){y->token[c->animation[i].first], c->animation[i].frames};
            programs(y, d);
            free(d);
            combos(b, c, NULL);
            if (human) {
                commands(b, c, NULL, clean);
                grab_files(cast, duel);
                cast->overdrive.time = c->overdrive.time;
                cast->overdrive.fade = c->overdrive.fade;
                cast->overdrive.colors = c->overdrive.colors;
                memcpy(cast->overdrive.color, c->overdrive.color, sizeof cast->overdrive.color);
            }
            rival_normals(r, c, clean);
            for (unsigned i = 0; i < c->reactions; i++) {
                const Word at = REACTION_TABLE + 4u * reaction_slots[i];
                if (image_word(duel, at) != act_start(ACT_REACTION, i))
                    image_expect(duel, at, 0x8004e0c0, act_start(ACT_REACTION, i));
            }
            for (unsigned i = 0; i < 2; i++)
                if (cast->combo[i]) image_put(duel, (i ? 0xa1cd8u : 0xa1c60u) + 4 * 0x12, cast->combo[i]);
            memcpy(cast->throw_sound, c->throw_sound, sizeof cast->throw_sound);
            cast->sounds = c->sounds;
        }
    } else {
        r->fall = b->at + word_from(file + 4 * 0x1e);
        for (unsigned i = 0; i < RIVAL_HOOKS; ++i) r->fall_at[i] = r->fall + 4 * picks[i].frame;
    }
    align(b, 4);
    r->pointer = HERE(b);
    put(b, b->at);
    free(y);
    return finish_build(b);
}

bool rival_build(Rival *r, Regions *layout, const Character *c, const uint8_t *clean)
{
    /* The final size depends on the encoder. A replacement can outgrow
     * a gap after embedding its own addresses. Discard just this attempt
     * and rebuild in the next fitting gap. The minimum strictly increases.
     * A real allocation failure or invalid body is final. */
    Word initial = FROZEN_PALETTE + PALETTE_BYTES;
    while (!try_rival(r, layout, c, clean, initial, NULL, false)) {
        initial = r->body.retry_size;
        rival_free(r);
        if (!initial) return false;
    }
    return true;
}

bool rival_fighter(Rival *r, Regions *layout, const Character *c, Image *image, const uint8_t *clean, bool human)
{
    /* Always built last, so there is no neighboring allocation to grow into. */
    return try_rival(r, layout, c, clean, FROZEN_PALETTE + PALETTE_BYTES, image, human);
}

void rival_bind(const Rival *r, Image *image)
{
    /* Where the game finds the file of a fighter by his kind, and what the
     * places of kind 0x12 name: the player's. */
    static const Word slots[] = {0x800a036c, 0x800b1508};
    static const Word of_scorpion = 0x802e6e48;
    /* In Temple's opening he stands in the player's file with its second
     * palette. These are the pairs of instructions that load where it is. */
    static const Word loads[] = {0x802eda64, 0x802eda9c, 0x802edac8, 0x802edc38, 0x802edc5c};
    const Word high = (r->pointer + 0x8000) >> 16, low = r->pointer & 0xffff;
    for (unsigned i = 0; i < sizeof loads / sizeof *loads; ++i) {
        const Word at = TEMPLE(loads[i]), reg = loads[i] == 0x802eda9c ? 17 : 2; /* s1, v0 */
        image_expect(image, at, 0x3c008029 | reg << 16, 0x3c000000 | reg << 16 | high);
        image_expect(image, at + 4, 0x8c001c10 | reg << 21 | reg << 16, 0x8c000000 | reg << 21 | reg << 16 | low);
    }
    for (unsigned i = 0; i < sizeof slots / sizeof *slots; ++i) image_expect(image, ROM(slots[i]), of_scorpion, r->pointer);
}

void rival_free(Rival *r)
{
    build_free(&r->body);
}

void rival_arrives(Machine *s, const Rival *r)
{
    build_arrives(s, &r->body, r->body.at);
}

unsigned rival_hooks(ExtensionHook *hooks)
{
    for (unsigned i = 0; i < RIVAL_HOOKS; ++i) hooks[i] = (ExtensionHook){picks[i].at, 0};
    return RIVAL_HOOKS;
}

/* The picture's place is added to the start of the script, whoever falls.
 * It's the player's, so he gets the difference before. */
bool rival_service(Machine *s, Word pc, const Rival *r)
{
    for (unsigned i = 0; i < RIVAL_HOOKS; ++i)
        if (picks[i].at == pc && s->cpu.r[2] == r->fall) s->cpu.r[2] = r->fall_at[i] - (word_at(s, pc) & 0xffff);
    return false;
}

int build_shows(Machine *s, const Build *b, Word actor)
{
    enum { A_FRAME = 0x74, A_FILE = 0x98 };
    const Word file = word_at(s, actor + A_FILE), frame = word_at(s, actor + A_FRAME);
    const Word pixels = frame ? file + word_at(s, file + word_at(s, frame)) : 0;
    if (b->blank && pixels == b->blank) return SHOWS_NOTHING;
    const Word at = frame - file;
    if ((file == word_at(s, 0x80291c10) || file == b->at) && ((at >= STOCK_EFFECTS && at < FIGHTER_FILE_SIZE) || (at >= FIRST_EFFECT && at < STOCK_SCRIPTS_END))) return SHOWS_AN_EFFECT;
    for (unsigned i = 0; i < b->sprites; ++i)
        if (pixels == b->image[i]) return (int)i;
    return SHOWS_THE_GAMES;
}
