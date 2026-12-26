#include "character.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const StateSlot state_slots[] = {
    {"stance", 0, 0x00}, {"walk-forward", 0, 0x01}, {"walk-backward", 0, 0x02}, {"turn", 0, 0x03}, {"duck", 0, 0x04}, {"duck-turn", 0, 0x05},
    {"duck-block", 0, 0x06}, {"duck-hit", 0, 0x07}, {"duck-punch", 0, 0x08}, {"duck-high-kick", 0, 0x09}, {"duck-low-kick", 0, 0x0a},
    {"uppercut", 0, 0x0b}, {"block", 0, 0x0c}, {"high-punch", 0, 0x0e}, {"low-punch", 0, 0x0f}, {"combo", 0, 0x10}, {"high-kick", 0, 0x11},
    {"low-kick", 0, 0x12}, {"knee", 0, 0x13}, {"sweep-kick", 0, 0x14}, {"roundhouse", 0, 0x15}, {"jump", 0, 0x16}, {"jump-kick", 0, 0x17},
    {"flip-punch", 0, 0x18}, {"flip-kick", 0, 0x19}, {"forward-flip", 0, 0x1a}, {"back-flip", 0, 0x1b}, {"hit-high", 0, 0x1c},
    {"hit-low", 0, 0x1d}, {"knockdown", 0, 0x1e}, {"sweep-fall", 0, 0x1f}, {"stumble", 0, 0x20}, {"getup", 0, 0x21}, {"sweep-getup", 0, 0x22},
    {"throw", 0, 0x23}, {"death", 0, 0x2a}, {"run", 0, 0x2b}, {"flipped", 0, 0x2e}, {"slide", 1, 0x01}, {"pickup", 1, 0x03},
    {"long-fall", 1, 0x08}, {"lying", 1, 0x09}, {"run-start", 1, 0x27},
    /* Places that the game leaves empty: for one that a stage of the game has
     * for its own fighter, and for the combos of who has many. */
    {"impaled", 1, 0x0d}, {"combo-2", 0, 0x32}, {"combo-3", 0, 0x33}, {"combo-4", 0, 0x34}, {NULL, 0, 0}};

/* ---- Files ------------------------------------------------------------------ */

typedef struct {
    Character *c;
    SoulPackage package;
    JsonFile file[16]; /* each stays open: names in complaints point into it */
    char name[16][64];
    unsigned files;
    const Json *palettes, *origins;
} Reading;

static bool wrong(const Reading *r)
{
    return *r->c->book.error != 0;
}

static bool complain(Reading *r, const Json *where, const char *format, const char *name)
{
    return soul_complain(&r->c->book, where, format, name);
}

static Json *json(Reading *r, const char *name)
{
    SoulBook *book = &r->c->book;
    if (*book->error || r->files == sizeof r->file / sizeof *r->file) return NULL;
    snprintf(r->name[r->files], sizeof *r->name, "%s", name);
    book->file = r->name[r->files];
    if (!soul_json(&r->package, name, &r->file[r->files], book->error)) return NULL;
    Json *root = r->file[r->files++].root;
    if (root->kind != JSON_OBJECT) complain(r, root, "this file has to be an object%s", "");
    return root;
}

/* A value that a form doesn't know, out of its object. */
static Json *take(Json *object, const char *key)
{
    for (Json **at = object ? &object->first : NULL; at && *at; at = &(*at)->next)
        if ((*at)->key && !strcmp((*at)->key, key)) {
            Json *found = *at;
            *at = found->next;
            --object->count;
            return found;
        }
    return NULL;
}

static bool proper_name(Reading *r, const Json *j, const char *text)
{
    if (!text) return complain(r, j, "a name has to come here%s", "");
    if (!*text || strlen(text) >= SOUL_ID) return complain(r, j, "\"%.60s\" is too long a name", text);
    return true;
}

static int number(Reading *r, const Json *object, const char *key, int least, int most, int other)
{
    const Json *j = json_get(object, key);
    char text[120];
    if (!j) return other;
    if (j->kind == JSON_NUMBER && j->number >= least && j->number <= most && j->number == floor(j->number)) return (int)j->number;
    snprintf(text, sizeof text, "\"%s\" has to be a whole number from %d to %d", key, least, most);
    complain(r, j, "%s", text);
    return other;
}

static bool flag(const Json *object, const char *key)
{
    const Json *j = json_get(object, key);
    return j && j->kind == JSON_BOOL && j->number != 0;
}

/* Everything in an object has to be known, so that a spelling mistake shows. */
static void only(Reading *r, const Json *object, const char *words)
{
    for (const Json *j = object ? object->first : NULL; j; j = j->next) {
        const size_t size = strlen(j->key);
        const char *at = words;
        while (at && !(!strncmp(at, j->key, size) && (at[size] == ' ' || !at[size]))) {
            at = strchr(at, ' ');
            if (at) ++at;
        }
        if (!at && strcmp(j->key, "note")) complain(r, j, "nothing here is called \"%.60s\"", j->key);
    }
}

static int word(const char *words, const char *text)
{
    int n = 0;
    for (const char *at = words; text && at; ++n) {
        const size_t size = strcspn(at, " ");
        if (strlen(text) == size && !strncmp(at, text, size)) return n;
        at = at[size] ? at + size + 1 : NULL;
    }
    return -1;
}

#define FIND(list, count, wanted) \
    do { \
        for (unsigned i = 0; i < (count); ++i) \
            if (!strcmp((list)[i].name, (wanted))) return (int)i; \
        return -1; \
    } while (0)

int character_animation(const Character *c, const char *name)
{
    FIND(c->animation, c->animations, name);
}
static int find_sound(const Character *c, const char *name)
{
    FIND(c->sound, c->sounds, name);
}
static int find_art(const Character *c, const char *name)
{
    FIND(c->art, c->arts, name);
}
static int find_effect(const Character *c, const char *name)
{
    FIND(c->effect, c->effects, name);
}
static int find_palette(const Character *c, const char *name)
{
    FIND(c->palette, c->palettes, name);
}
static int find_move(const Character *c, const char *name)
{
    FIND(c->move, c->moves, name);
}

static int find_name(const CharacterName *list, unsigned count, const char *name)
{
    for (unsigned i = 0; i < count; ++i)
        if (!strcmp(list[i], name)) return (int)i;
    return -1;
}

static int sprite(Reading *r, const Json *j, const char *name);
static int find(void *context, int sort, const char *name)
{
    Reading *r = context;
    const Character *c = r->c;
    int n;
    switch ((NameSort)sort) {
    case NAME_ANIMATION: return character_animation(c, name);
    case NAME_SOUND: return find_sound(c, name);
    case NAME_ART: return find_art(c, name);
    case NAME_EFFECT: return find_effect(c, name);
    case NAME_PROJECTILE: return find_name(c->shot_name, c->shots, name);
    case NAME_MOVE: return find_move(c, name);
    case NAME_PICTURE: n = sprite(r, NULL, name); return wrong(r) ? SOUL_NONE : n;
    case NAME_REACTION: return (n = find_name(c->reaction_name, c->reactions, name)) >= 0 ? OWN_REACTION + n : stock_reaction(name);
    }
    return SOUL_NONE;
}

/* ---- Colors and pictures ------------------------------------------------------ */

static uint16_t narrow(int32_t rgb)
{
    return (uint16_t)(0x8000 | (rgb & 0xff) >> 3 << 10 | (rgb >> 8 & 0xff) >> 3 << 5 | (rgb >> 16 & 0xff) >> 3);
}

static int colors(Reading *r, const char *name, unsigned most, uint16_t *out)
{
    const Json *list = json_get(r->palettes, name);
    unsigned n = 1;
    if (!list || list->kind != JSON_LIST || !list->count || list->count >= most) {
        complain(r, list ? list : r->palettes, "\"%.60s\" has to be a list of up to 31 colors", name);
        return 0;
    }
    out[0] = 0;
    for (const Json *j = list->first; j; j = j->next, ++n) {
        const int32_t c = j->kind == JSON_TEXT ? soul_color(j->text) : -1;
        if (c < 0) complain(r, j, "a color is written like \"#ff8000\"%s", "");
        out[n] = narrow(c);
    }
    return (int)n;
}

static int palette(Reading *r, const Json *where, const char *name)
{
    Character *c = r->c;
    int n = name ? find_palette(c, name) : -1;
    if (n >= 0 || !proper_name(r, where, name)) return n;
    if (c->palettes == PALETTES_MOST) return complain(r, where, "there are too many palettes%s", ""), -1;
    CharacterPalette *p = &c->palette[n = (int)c->palettes++];
    snprintf(p->name, sizeof p->name, "%s", name);
    p->count = colors(r, name, ART_COLORS_MOST, p->color);
    return n;
}

static int nearest(const uint8_t rgba[4], const uint16_t *color, int count, int same)
{
    int best = 0;
    long distance = 0;
    if (rgba[3] < 128) return 0;
    for (int pass = 0; pass <= count; ++pass) { /* its own number first */
        const int i = pass ? pass - 1 : same;
        if (i < 1 || i >= count) continue;
        long d = 0;
        for (int k = 0; k < 3; ++k) {
            const long one = (rgba[k] >> 3) - (color[i] >> 5 * k & 31);
            d += one * one;
        }
        if (best && d >= distance) continue;
        best = i;
        distance = d;
    }
    return best;
}

/* Without an origin a sprite stands with its feet on the ground, which lies
 * this far below the player's place, and other pictures lie around theirs. */
enum { SPRITE_SIDE = 256, PICTURE_SIDE = 256, FEET = 117, GROUND = 119 };

static void picture(Reading *r, const Json *where, CharacterPicture *out, const char *folder, const char *name, const uint16_t *color, int count, int most)
{
    char path[80], error[SOUL_REASON];
    size_t size;
    SoulPicture p = {0};
    snprintf(out->name, sizeof out->name, "%s", name);
    snprintf(path, sizeof path, "%s/%s.png", folder, name);
    uint8_t *data = soul_read(&r->package, path, &size, error);
    if (!data || !soul_png_read(data, size, &p, error)) {
        char text[2 * SOUL_REASON];
        snprintf(text, sizeof text, "%s: %s", path, error);
        complain(r, where, "%s", text);
        free(data);
        return;
    }
    free(data);
    if (p.width > most || p.height > most) complain(r, where, "the picture %s is too large", path);
    out->width = p.width;
    out->height = p.height;
    out->pixels = p.colors ? p.pixels : malloc((size_t)p.width * (size_t)p.height);
    if (!out->pixels) complain(r, where, "no memory%s", "");
    uint8_t to[256];
    for (int i = 0; i < p.colors; ++i) to[i] = (uint8_t)nearest(p.palette[i], color, count, i);
    for (int i = 0; out->pixels && i < p.width * p.height; ++i)
        out->pixels[i] = p.colors ? to[p.pixels[i]] : (uint8_t)nearest(p.pixels + 4 * i, color, count, 0);
    if (!p.colors) free(p.pixels);
    const Json *origin = json_get(json_get(r->origins, folder), name);
    out->x = p.width / 2;
    out->y = strcmp(folder, "sprites") ? p.height / 2 : p.height - FEET;
    if (!origin) return;
    if (origin->kind != JSON_LIST || origin->count != 2 || fabs(origin->first->number) > 1000 || fabs(origin->first->next->number) > 1000)
        complain(r, where, "the origin of %s has to be two numbers", path);
    else {
        out->x = (int)origin->first->number;
        out->y = (int)origin->first->next->number;
        out->told = true;
    }
}


static int sprite(Reading *r, const Json *j, const char *name)
{
    Character *c = r->c;
    if (wrong(r) || !proper_name(r, j, name)) return 0;
    for (unsigned i = 0; i < c->sprites; ++i)
        if (!strcmp(c->sprite[i].name, name)) return (int)i;
    if (c->sprites == SPRITES_MOST) return complain(r, j, "there are too many pictures%s", "");
    picture(r, j, &c->sprite[c->sprites++], "sprites", name, c->body_color, c->body_colors, SPRITE_SIDE);
    return (int)c->sprites - 1;
}

/* A picture of a move belongs to one palette: the first that uses it. */
static int shown(Reading *r, const Json *j, const char *name, int with)
{
    Character *c = r->c;
    if (wrong(r) || with < 0 || !proper_name(r, j, name)) return 0;
    for (unsigned i = 0; i < c->pictures; ++i)
        if (!strcmp(c->picture[i].name, name)) return (int)i;
    if (c->pictures == PICTURES_MOST) return complain(r, j, "there are too many pictures%s", "");
    picture(r, j, &c->picture[c->pictures++], "art", name, c->palette[with].color, c->palette[with].count, PICTURE_SIDE);
    return (int)c->pictures - 1;
}

/* ---- Animations ----------------------------------------------------------------- */

typedef struct {
    int first[PHASES_MOST], count[PHASES_MOST], phases;
} Phases;

static void token(Reading *r, const Json *j, TokenKind kind, int a, int b)
{
    Character *c = r->c;
    if (c->tokens == TOKENS_MOST) complain(r, j, "the animations are too long%s", "");
    else c->token[c->tokens++] = (CharacterToken){(uint8_t)kind, (int16_t)a, (int16_t)b};
}

static void item(Reading *r, const Json *j)
{
    const Json *k = j->kind == JSON_OBJECT ? j->first : NULL;
    if (j->kind == JSON_TEXT) token(r, j, TOKEN_SHOW, sprite(r, j, j->text), 0);
    else if (!k) complain(r, j, "a picture's name or one of loop, go, show, quick, do, move, rate and sound has to come here%s", "");
    else if (json_get(j, "show")) {
        only(r, j, "show down");
        token(r, j, TOKEN_SHOW, sprite(r, j, json_text(j, "show", NULL)), number(r, j, "down", -1000, 1000, 0));
    } else if (json_get(j, "quick")) {
        only(r, j, "quick");
        token(r, j, TOKEN_QUICK, sprite(r, j, json_text(j, "quick", NULL)), 0);
    } else if (json_get(j, "loop") || json_get(j, "go")) {
        only(r, j, "loop go");
        token(r, j, TOKEN_GO, 0, 0); /* later, when all places are known */
    } else if (json_get(j, "move")) {
        only(r, j, "move");
        const double n = k->number * 2;
        if (k->kind != JSON_NUMBER || fabs(n) > 1000 || n != floor(n)) complain(r, j, "\"move\" counts in halves of a dot%s", "");
        token(r, j, TOKEN_MOVE, (int)n, 0);
    } else if (json_get(j, "rate")) {
        only(r, j, "rate");
        token(r, j, TOKEN_RATE, number(r, j, "rate", 1, 99, 1), 0);
    } else if (json_get(j, "sound")) {
        only(r, j, "sound");
        const int n = proper_name(r, j, json_text(j, "sound", NULL)) ? find_sound(r->c, json_text(j, "sound", "")) : -1;
        if (n < 0) complain(r, j, "there is no such sound%s", "");
        token(r, j, TOKEN_SOUND, n, 0);
    } else if (!strcmp(json_text(j, "do", ""), "flip")) {
        only(r, j, "do");
        token(r, j, TOKEN_FLIP, 0, 0);
    } else
        complain(r, j, "nothing here is called \"%.60s\"", k->key);
}

static void animations(Reading *r)
{
    Character *c = r->c;
    const Json *root = json(r, "animations.json");
    Phases *at = calloc(ANIMATIONS_MOST, sizeof *at);
    if (!root || !at) {
        free(at);
        return;
    }
    for (const Json *a = root->first; a && !wrong(r); a = a->next) {
        if (!proper_name(r, a, a->key)) break;
        if (c->animations == ANIMATIONS_MOST) {
            complain(r, a, "there are too many animations%s", "");
            break;
        }
        CharacterAnimation *out = &c->animation[c->animations];
        Phases *p = &at[c->animations++];
        snprintf(out->name, sizeof out->name, "%s", a->key);
        out->first = -1;
        if (a->kind == JSON_TEXT) continue;
        if (a->kind != JSON_LIST || !a->count || a->count > PHASES_MOST) {
            complain(r, a, "\"%.60s\" has to be a list of up to 32 phases, each a list", a->key);
            break;
        }
        out->first = (int)c->tokens;
        out->plain = true;
        for (const Json *phase = a->first; phase && !wrong(r); phase = phase->next, ++p->phases) {
            if (phase->kind != JSON_LIST || !phase->count) {
                complain(r, phase, "a phase of \"%.60s\" has to be a list of pictures", a->key);
                break;
            }
            p->first[p->phases] = (int)c->tokens;
            p->count[p->phases] = (int)phase->count;
            for (const Json *j = phase->first; j && !wrong(r); j = j->next) {
                item(r, j);
                const int kind = c->token[c->tokens - 1].kind;
                if (p->phases) continue;
                if (kind == TOKEN_SHOW || kind == TOKEN_QUICK) ++out->frames;
                if (kind != TOKEN_SHOW && kind != TOKEN_GO) out->plain = false;
            }
            token(r, phase, TOKEN_END, 0, 0);
        }
        if (!out->frames) complain(r, a, "the first phase of \"%.60s\" shows nothing", a->key);
    }
    /* Where the jumps go, and which names mean another animation. */
    int n = 0;
    for (const Json *a = root->first; a && !wrong(r); a = a->next, ++n) {
        if (a->kind == JSON_TEXT) {
            const int other = character_animation(c, a->text);
            if (other < 0 || c->animation[other].first < 0) complain(r, a, "there is no animation \"%.60s\"", a->text);
            else {
                c->animation[n].first = c->animation[other].first;
                c->animation[n].frames = c->animation[other].frames;
                c->animation[n].plain = c->animation[other].plain;
            }
            continue;
        }
        int t = c->animation[n].first, phase = 0;
        for (const Json *list = a->first; list; list = list->next, ++phase, ++t)
            for (const Json *j = list->first; j; j = j->next, ++t) {
                if (c->token[t].kind != TOKEN_GO) continue;
                const Json *go = json_get(j, "go"), *loop = json_get(j, "loop");
                int to = n, in = phase, place = loop && loop->kind == JSON_NUMBER ? (int)loop->number : -1;
                if (go && go->kind == JSON_LIST && go->count == 3 && go->first->kind == JSON_TEXT) {
                    to = character_animation(c, go->first->text);
                    in = (int)go->first->next->number;
                    place = (int)go->first->next->next->number;
                }
                /* It has to reach a picture, or the game would never come back. */
                if (to < 0 || in < 0 || in >= at[to].phases || place < 0 || place >= at[to].count[in] ||
                    c->token[at[to].first[in] + place].kind != TOKEN_SHOW)
                    complain(r, j, "a jump has to go to a picture: \"loop\": item, or \"go\": [\"animation\", phase, item], all counted from 0%s", "");
                else c->token[t].a = (int16_t)(at[to].first[in] + place);
            }
    }
    if (!wrong(r) && character_animation(c, "stance") < 0) complain(r, root, "there is no animation \"stance\"%s", "");
    free(at);
}

/* ---- Pictures of moves ------------------------------------------------------------- */

static RowList rows(Reading *r, const Json *list, int with, bool timed)
{
    Character *c = r->c;
    RowList out = {(int16_t)c->rows, 0};
    if (!list) return out;
    if (list->kind != JSON_LIST || !list->count) {
        complain(r, list, "\"%.60s\" has to be a list of pictures", list->key ? list->key : "this");
        return out;
    }
    for (const Json *j = list->first; j && !wrong(r); j = j->next) {
        CharacterRow row = {.steps = 1};
        if (c->rows == ROWS_MOST) complain(r, j, "there are too many pictures%s", "");
        else if (!timed) row.picture = (int16_t)shown(r, j, j->text, with);
        else if (j->kind != JSON_LIST || j->count < 2 || j->count > 3 || j->first->next->number < 1 || j->first->next->number > 99)
            complain(r, j, "a picture here is written [\"name\", steps] or [\"name\", steps, dots down]%s", "");
        else {
            row.picture = (int16_t)shown(r, j, j->first->text, with);
            row.steps = (int16_t)j->first->next->number;
            if (j->count == 3) row.down = (int16_t)fmax(-500, fmin(500, j->first->next->next->number));
        }
        if (wrong(r)) break;
        c->row[c->rows++] = row;
        ++out.count;
    }
    return out;
}

static void arts(Reading *r)
{
    Character *c = r->c;
    const Json *root = json(r, "art.json");
    for (const Json *a = root ? root->first : NULL; a && !wrong(r); a = a->next) {
        if (!proper_name(r, a, a->key)) return;
        if (c->arts == ARTS_MOST) {
            complain(r, a, "there is too much here%s", "");
            return;
        }
        CharacterArt *out = &c->art[c->arts++];
        const Json *directions = json_get(a, "directions");
        only(r, a, "palette flight loop directions held tension impact impact_palette away");
        snprintf(out->name, sizeof out->name, "%s", a->key);
        out->palette = palette(r, a, json_text(a, "palette", a->key));
        out->impact_palette = json_get(a, "impact") ? palette(r, a, json_text(a, "impact_palette", json_text(a, "palette", a->key))) : -1;
        out->flight = rows(r, json_get(a, "flight"), out->palette, true);
        out->loop = number(r, a, "loop", 0, out->flight.count ? out->flight.count - 1 : 0, 0);
        out->held = rows(r, json_get(a, "held"), out->palette, false);
        out->tension = rows(r, json_get(a, "tension"), out->palette, true);
        out->impact = rows(r, json_get(a, "impact"), out->impact_palette, true);
        out->away = rows(r, json_get(a, "away"), out->palette, true);
        if (!out->flight.count) complain(r, a, "\"%.60s\" needs \"flight\"", a->key);
        if (directions && (directions->kind != JSON_LIST || directions->count != ART_DIRECTIONS)) complain(r, a, "\"directions\" has to be 8 lists%s", "");
        for (unsigned i = 0; directions && i < ART_DIRECTIONS && !wrong(r); ++i) out->direction[i] = rows(r, json_at(directions, i), out->palette, true);
    }
}

static void effects(Reading *r)
{
    Character *c = r->c;
    const Json *root = json(r, "effects.json");
    for (const Json *e = root ? root->first : NULL; e && !wrong(r); e = e->next) {
        if (!proper_name(r, e, e->key)) return;
        if (c->effects == EFFECTS_MOST) {
            complain(r, e, "there is too much here%s", "");
            return;
        }
        CharacterEffect *out = &c->effect[c->effects++];
        const Json *drift = json_get(e, "drift");
        only(r, e, "palette frames steps reserve keep drift");
        snprintf(out->name, sizeof out->name, "%s", e->key);
        out->palette = palette(r, e, json_text(e, "palette", e->key));
        out->frames = rows(r, json_get(e, "frames"), out->palette, false);
        out->steps = number(r, e, "steps", 1, 99, 1);
        out->reserve = number(r, e, "reserve", 1, 32, 4);
        out->keep = flag(e, "keep");
        if (!out->frames.count) complain(r, e, "\"%.60s\" needs \"frames\"", e->key);
        if (drift && (drift->kind != JSON_LIST || drift->count != 2)) complain(r, drift, "\"drift\" has to be two numbers%s", "");
        for (unsigned i = 0; drift && i < 2 && !wrong(r); ++i) out->drift[i] = (int32_t)lround(fmax(-40, fmin(40, json_at(drift, i)->number)) * 65536 * 2 / 3);
    }
}

/* ---- Sounds ---------------------------------------------------------------------------- */

static int wave(Reading *r, const Json *where, const char *file)
{
    Character *c = r->c;
    char error[SOUL_REASON];
    size_t size;
    for (unsigned i = 0; i < c->waves; ++i)
        if (!strcmp(c->wave[i].file, file)) return (int)i;
    if (strlen(file) >= SOUL_ID) return complain(r, where, "\"%.60s\" is too long a name", file);
    if (c->waves == WAVES_MOST) return complain(r, where, "a character can have 28 sounds of his own%s", "");
    CharacterWave *w = &c->wave[c->waves++];
    snprintf(w->file, sizeof w->file, "%s", file);
    uint8_t *data = soul_read(&r->package, file, &size, error);
    if (!data || !soul_wav_read(data, size, &w->sound, error)) complain(r, where, "%s", error);
    else if (w->sound.rate < 2000 || w->sound.rate > 43000) complain(r, where, "%.60s has to have 2000 to 43000 samples in a second", file);
    free(data);
    return (int)c->waves - 1;
}

static void layer(Reading *r, const Json *j, SoundLayer *out)
{
    const Json *plays = json_get(j, "plays"), *length = json_get(j, "length");
    const char *file = json_text(j, "wave", NULL);
    if (!file) {
        complain(r, j, "a sound needs \"wave\", \"any\", \"layers\" or \"game\"%s", "");
        return;
    }
    out->wave = wave(r, j, file);
    if (wrong(r)) return;
    out->level = number(r, j, "level", 1, 127, 100);
    out->volume = number(r, j, "volume", 1, 127, 127);
    out->pitch = number(r, j, "pitch", -24, 24, 0);
    const SoulSound *s = &r->c->wave[out->wave].sound;
    if (!plays) {
        out->plays = 1;
        out->play[0][1] = length && length->kind == JSON_NUMBER ? length->number : (double)s->count / s->rate;
    } else if (plays->kind != JSON_LIST || !plays->count || plays->count > PLAYS_MOST)
        complain(r, plays, "\"plays\" has to be a list of up to 8 pairs: when, and how long%s", "");
    else
        for (const Json *p = plays->first; p; p = p->next, ++out->plays) {
            if (p->kind != JSON_LIST || p->count != 2) {
                complain(r, p, "a pair of seconds has to come here%s", "");
                return;
            }
            for (int i = 0; i < 2; ++i) out->play[out->plays][i] = i ? p->first->next->number : p->first->number;
        }
    double end = 0;
    for (int i = 0; i < out->plays; ++i) {
        if (!(out->play[i][0] >= end && out->play[i][1] > 0 && out->play[i][0] + out->play[i][1] <= 60)) complain(r, j, "a sound has to follow the one before, within a minute%s", "");
        end = out->play[i][0] + out->play[i][1];
    }
}

static void sounds(Reading *r)
{
    Character *c = r->c;
    const Json *root = json(r, "sounds.json");
    for (const Json *j = root ? root->first : NULL; j && !wrong(r); j = j->next) {
        if (!proper_name(r, j, j->key)) return;
        if (c->sounds == SOUNDS_MOST) {
            complain(r, j, "there are too many sounds%s", "");
            return;
        }
        CharacterSound *s = &c->sound[c->sounds++];
        const Json *any = json_get(j, "any"), *layers = json_get(j, "layers");
        snprintf(s->name, sizeof s->name, "%s", j->key);
        s->plain = flag(j, "plain");
        s->game = -1;
        if (json_get(j, "game")) {
            only(r, j, "game plain");
            s->game = number(r, j, "game", 0, 482, 0);
        } else if (any) {
            only(r, j, "any plain");
            if (any->kind != JSON_LIST || !any->count || any->count > ANY_MOST) complain(r, any, "\"any\" has to be a list of up to 4 sounds%s", "");
        } else if (layers) {
            only(r, j, "layers plain");
            if (layers->kind != JSON_LIST || !layers->count || layers->count > LAYERS_MOST) complain(r, layers, "\"layers\" has to be a list of up to 4%s", "");
            for (const Json *l = layers->first; l && !wrong(r); l = l->next) {
                only(r, l, "wave level volume pitch length plays");
                layer(r, l, &s->layer[s->layers++]);
            }
        } else {
            only(r, j, "wave level volume pitch length plays plain");
            layer(r, j, &s->layer[s->layers++]);
        }
    }
    int n = 0;
    for (const Json *j = root ? root->first : NULL; j && !wrong(r); j = j->next, ++n) {
        const Json *any = json_get(j, "any");
        for (const Json *a = any ? any->first : NULL; a; a = a->next) {
            const int one = a->kind == JSON_TEXT ? find_sound(c, a->text) : -1;
            if (one < 0 || (!c->sound[one].layers && c->sound[one].game < 0)) {
                complain(r, a, "\"any\" has to name sounds with waves%s", "");
                return;
            }
            c->sound[n].any[c->sound[n].any_count++] = one;
        }
    }
}

/* ---- Moves --------------------------------------------------------------------------------- */

void character_steps(Character *c, int first, StepVisit visit, void *context)
{
    for (int i = first; first >= 0 && c->book.step[i].form != SOUL_NONE; ++i) {
        SoulStep *s = &c->book.step[i];
        visit(context, s);
        if (s->form == DO_CARRY) character_steps(c, s->v[CARRY_EVERY], visit, context);
        if (s->form == DO_REPEAT) character_steps(c, s->v[REPEAT_STEPS], visit, context);
        if (s->form == DO_STRIKE)
            for (int k = TRY_EVERY; k <= TRY_BLOCKED; ++k) character_steps(c, s->v[k], visit, context);
        if (s->form == DO_MOTION)
            for (int k = MOTION_HIT; k <= MOTION_BLOCKED; ++k) character_steps(c, s->v[k], visit, context);
    }
}

typedef struct {
    Reading *r;
    const Json *where;
} Check;

static void takes_time(void *context, SoulStep *s)
{
    *(bool *)context |= (UINT64_C(1) << s->form & (UINT64_C(1) << DO_ANIMATE | UINT64_C(1) << DO_NEXT | UINT64_C(1) << DO_FINISH | UINT64_C(1) << DO_WAIT | UINT64_C(1) << DO_CARRY | UINT64_C(1) << DO_SINK | UINT64_C(1) << DO_RISE |
                                         UINT64_C(1) << DO_LEAP | UINT64_C(1) << DO_STRIKE | UINT64_C(1) << DO_SHAKE | UINT64_C(1) << DO_MOTION)) != 0;
}

static void plain(const Check *k, int animation, int frame)
{
    const CharacterAnimation *a = &k->r->c->animation[animation];
    char text[160];
    if (a->plain && frame < a->frames) return;
    snprintf(text, sizeof text, a->plain ? "\"%s\" has no picture %d" : "\"%s\" has to begin with a phase of nothing but pictures", a->name, frame);
    complain(k->r, k->where, "%s", text);
}

static void check_step(void *context, SoulStep *s)
{
    const Check *k = context;
    const Character *c = k->r->c;
    const int32_t *v = s->v;
    if (s->form == DO_SHOW) plain(k, v[SHOW_ANIMATION], v[SHOW_FRAME]);
    else if (s->form == DO_SINK || s->form == DO_RISE || s->form == DO_HOLD) plain(k, v[s->form == DO_HOLD ? HOLD_ANIMATION : SINK_ANIMATION], 0);
    if (s->form == DO_REPEAT) {
        bool good = false;
        character_steps(k->r->c, v[REPEAT_STEPS], takes_time, &good);
        if (!good) complain(k->r, k->where, "\"repeat\" has to hold a step that takes time%s", "");
    }
    if (s->form == DO_HOLD && !c->art[v[HOLD_ART]].held.count) complain(k->r, k->where, "\"%.60s\" has no \"held\" pictures", c->art[v[HOLD_ART]].name);
}

/* How many lists of steps are open at the deepest place. */
static int depth(const Character *c, int first)
{
    int most = 0;
    for (int i = first; first >= 0 && c->book.step[i].form != SOUL_NONE; ++i) {
        const SoulStep *s = &c->book.step[i];
        const int from = s->form == DO_CARRY ? CARRY_EVERY : s->form == DO_REPEAT ? REPEAT_STEPS : s->form == DO_STRIKE ? TRY_EVERY : s->form == DO_MOTION ? MOTION_HIT : 0;
        for (int k = from; from && k <= (s->form == DO_STRIKE ? TRY_BLOCKED : s->form == DO_MOTION ? MOTION_BLOCKED : from); ++k) {
            const int n = s->v[k] < 0 ? 0 : 1 + depth(c, s->v[k]);
            if (n > most) most = n;
        }
    }
    return most;
}

static void projectiles(Reading *r)
{
    Character *c = r->c;
    const Json *root = json(r, "projectiles.json");
    for (const Json *j = root ? root->first : NULL; j && !wrong(r); j = j->next) {
        if (!proper_name(r, j, j->key)) return;
        if (c->shots == SHOTS_MOST) {
            complain(r, j, "there are too many projectiles%s", "");
            return;
        }
        int32_t *v = c->shot[c->shots], values[SOUL_VALUES] = {0};
        snprintf(c->shot_name[c->shots], SOUL_ID, "%s", j->key);
        if (!soul_bind(&c->book, j, &projectile_form, values)) return;
        memcpy(v, values, sizeof *c->shot);
        ++c->shots;
        const Check k = {r, j};
        if (v[SHOT_ROPE] >= 0) {
            const int32_t *rope = c->book.step[v[SHOT_ROPE]].v;
            plain(&k, rope[ROPE_POSE], rope[ROPE_FRAME]);
        }
        if (v[SHOT_HOMING] >= 0 && !c->art[v[SHOT_ART]].direction[0].count) complain(r, j, "a homing projectile's art needs \"directions\"%s", "");
    }
}

static void reactions(Reading *r)
{
    Character *c = r->c;
    const Json *root = json(r, "reactions.json");
    for (const Json *j = root ? root->first : NULL; j; j = j->next) {
        if (!proper_name(r, j, j->key)) return;
        if (c->reactions == REACTIONS_MOST) {
            complain(r, j, "there are too many reactions%s", "");
            return;
        }
        snprintf(c->reaction_name[c->reactions++], SOUL_ID, "%s", j->key);
    }
    unsigned n = 0;
    c->book.steps = move_forms;
    c->book.steps_count = FORMS;
    for (const Json *j = root ? root->first : NULL; j && !wrong(r); j = j->next, ++n) {
        Json one = *j;
        one.next = NULL;
        const Json list = {.kind = JSON_LIST, .line = j->line, .first = &one, .count = 1};
        c->reaction[n] = soul_steps(&c->book, &list);
        if (!wrong(r) && c->book.step[c->reaction[n]].form < TO_KNOCKBACK) complain(r, j, "\"%.60s\" is not a reaction", json_text(j, "do", ""));
    }
    c->book.steps_count = STEP_FORMS;
}

/* In the order of normal_records in build.c. */
static const char normal_strikes[] =
    "high-punch low-punch high-kick low-kick roundhouse sweep-kick uppercut duck-punch duck-low-kick duck-high-kick jump-kick jump-punch flip-punch flip-kick";
static const char buttons[] = "high-punch low-punch block high-kick low-kick run";
static const uint16_t button_mask[] = {0x10, 0x80, 0x08, 0x20, 0x40, 0x04};
static const uint8_t button_table[] = {TABLE_HIGH_PUNCH, TABLE_LOW_PUNCH, TABLES_ALL, TABLE_HIGH_KICK, TABLE_LOW_KICK, TABLE_RUN};
enum { BUTTON_HIGH_PUNCH, BUTTON_BLOCK = 2, BUTTON_RUN = 5 };

static void command(Reading *r, const Json *j, int move)
{
    Character *c = r->c;
    const Json *press = json_get(j, "press"), *sequence = json_get(j, "sequence");
    CharacterCommand out = {.move = move};
    int first[2] = {-1, -1};
    only(r, j, "press hold release sequence window");
    out.window = number(r, j, "window", 0, 600, 0);
    if (press && press->kind == JSON_LIST && press->count == 2)
        for (unsigned i = 0; i < 2; ++i) first[i] = word(buttons, json_at(press, i)->text);
    else if (press && press->kind == JSON_TEXT) first[0] = word(buttons, press->text);
    if (press && (first[0] < 0 || (press->kind == JSON_LIST && first[1] < 0))) {
        complain(r, press, "\"press\" has to be one or two of: %s", buttons);
        return;
    }
    if (c->move[move].v[MOVE_GRAB] >= 0) {
        if (first[0] != BUTTON_BLOCK || sequence || press->kind == JSON_LIST) complain(r, j, "a throw in the air begins with {\"press\": \"block\"}%s", "");
        return; /* build.c looks at the move */
    }
    if (sequence && (sequence->kind != JSON_LIST || !sequence->count || sequence->count > TOKENS_IN_COMMAND)) {
        complain(r, sequence, "\"sequence\" has to be a list of up to 6 directions%s", "");
        return;
    }
    out.count = (uint8_t)(sequence ? sequence->count : 0);
    int newest = 0;
    for (unsigned i = 0; i < out.count; ++i) {
        const int d = word("up down forward back", json_at(sequence, i)->text);
        if (d < 0) complain(r, sequence, "a direction is up, down, forward or back%s", "");
        const unsigned place = out.count - 1 - i;
        out.right[place] = (uint8_t)(d < 2 ? 6 + d : d == 2 ? 9 : 8);
        out.left[place] = (uint8_t)(d < 2 ? 6 + d : d == 2 ? 8 : 9);
        newest = d;
    }
    const char *release = json_text(j, "release", NULL), *hold = json_text(j, "hold", NULL);
    if (release) {
        if (strcmp(release, "high-punch") || press || hold) complain(r, j, "only high-punch can be released, and nothing pressed%s", "");
        out.table = TABLE_RELEASE;
        out.mask = button_mask[BUTTON_HIGH_PUNCH];
    } else if (!press) {
        if (!sequence || hold) complain(r, j, "a command needs \"press\", \"release\" or \"sequence\"%s", "");
        out.table = TABLE_STICK;
        out.mask = newest < 2 ? 0x5000 : 0xa000;
    } else {
        const bool run = first[0] == BUTTON_RUN;
        if (run != (hold && !strcmp(hold, "block")) || (hold && !run) || first[0] == BUTTON_BLOCK || first[1] == BUTTON_BLOCK || first[1] == BUTTON_RUN)
            complain(r, j, "run is pressed while \"hold\": \"block\"; the others are punches and kicks%s", "");
        out.table = button_table[first[0]];
        out.mask = (uint16_t)(button_mask[first[0]] | (first[1] >= 0 ? button_mask[first[1]] : 0) | (run ? button_mask[BUTTON_BLOCK] : 0));
        if (first[1] >= 0) out.held = out.mask;
    }
    for (int i = 0; i < 2 && !wrong(r); ++i) {
        if (i && first[1] < 0) break;
        if (i) out.table = button_table[first[1]];
        if (c->commands == COMMANDS_MOST) complain(r, j, "there are too many commands%s", "");
        else c->command[c->commands++] = out;
    }
}

static void moves(Reading *r, const Json *names)
{
    Character *c = r->c;
    Json *list[MOVES_MOST] = {0};
    if (!names || names->kind != JSON_LIST || names->count > MOVES_MOST) {
        complain(r, names, "\"moves\" has to be a list of up to 12 names%s", "");
        return;
    }
    for (const Json *j = names->first; j; j = j->next) {
        if (!proper_name(r, j, j->kind == JSON_TEXT ? j->text : NULL)) return;
        snprintf(c->move[c->moves++].name, SOUL_ID, "%s", j->text);
    }
    for (unsigned i = 0; i < c->moves && !wrong(r); ++i) {
        CharacterMove *m = &c->move[i];
        char path[60];
        int32_t v[SOUL_VALUES] = {0};
        snprintf(path, sizeof path, "moves/%s.json", m->name);
        /* One after the other in the same place, since only a complaint needs it. */
        SoulBook *book = &c->book;
        JsonFile open = {0};
        book->file = path;
        if (!soul_json(&r->package, path, &open, book->error)) return;
        const Check k = {r, open.root};
        const Json *title = take(open.root, "title");
        list[i] = take(open.root, "commands");
        snprintf(m->title, sizeof m->title, "%s", title && title->text ? title->text : m->name);
        if (soul_bind(book, open.root, &move_form, v)) {
            memcpy(m->v, v, sizeof m->v);
            if (v[MOVE_POWER] == word(power_words, "slide")) complain(r, open.root, "slide has no place in the order of experience, so no move can take it%s", "");
            const int32_t *g = v[MOVE_GRAB] < 0 ? NULL : c->book.step[v[MOVE_GRAB]].v;
            if (v[MOVE_PROGRAM] < 0 && !g) complain(r, open.root, "a move needs \"program\" or \"grab\"%s", "");
            else if (v[MOVE_PROGRAM] >= 0) {
                character_steps(c, v[MOVE_PROGRAM], check_step, (void *)(uintptr_t)&k);
                if (depth(c, v[MOVE_PROGRAM]) > 4) complain(r, open.root, "too many lists of steps inside each other%s", "");
            } else if (g[GRAB_REACHING] < 0 || g[GRAB_HOLDING] < 0 || g[GRAB_BOUNCES] < 0) /* without a program it says all of it */
                complain(r, open.root, "a \"grab\" without a \"program\" needs \"reaching\", \"holding\" and \"bounces\"%s", "");
            else {
                plain(&k, g[GRAB_REACHING], 0);
                plain(&k, g[GRAB_HOLDING], 0);
            }
            if (!list[i] || list[i]->kind != JSON_LIST) complain(r, list[i], "a move needs a list of \"commands\"%s", "");
            for (const Json *j = list[i] ? list[i]->first : NULL; j && !wrong(r); j = j->next) command(r, j, (int)i);
        }
        json_free(&open);
    }
}

/* ---- The character himself --------------------------------------------------------------------- */

static int state(Reading *r, const Json *j)
{
    if (j && j->kind == JSON_LIST && j->count == 2 && j->first->text)
        for (const StateSlot *s = state_slots; s->name; ++s)
            if (!s->table && !strcmp(s->name, j->first->text) && character_animation(r->c, s->name) >= 0 && j->first->next->number >= 1 && j->first->next->number <= PHASES_MOST)
                return s->slot << 8 | (int)j->first->next->number;
    complain(r, j, "[\"animation\", phase] has to come here: one of the player's own, counted from 1%s", "");
    return 0;
}

static int options(Reading *r, const Json *list, int deep)
{
    Character *c = r->c;
    if (!list || list->kind != JSON_LIST || !list->count || deep > 8 || c->options + list->count > OPTIONS_MOST) {
        complain(r, list, "a list of up to 40 hits in all has to come here%s", "");
        return -1;
    }
    const unsigned first = c->options;
    unsigned n = first;
    c->options += list->count;
    for (const Json *j = list->first; j && !wrong(r); j = j->next, ++n) {
        ComboOption *o = &c->option[n];
        only(r, j, "press within hit rate recover strike when then wait");
        const int button = word(buttons, json_text(j, "press", "")), when = word("- away - toward down - up", json_text(j, "when", ""));
        const Json *strike = json_get(j, "strike");
        const int named = strike && strike->text ? word("hit stumble - - knockback uppercut", strike->text) : number(r, j, "strike", 0, 19, 0);
        if (button < 0 || button > 4 || button == BUTTON_BLOCK) complain(r, j, "\"press\" has to be a punch or a kick%s", "");
        if (named < 0 || (json_get(j, "when") && when < 1)) complain(r, j, "\"strike\" is hit, stumble, knockback or uppercut, and \"when\" is away, toward, down or up%s", "");
        o->button = (uint8_t)button;
        o->when = (uint8_t)(when > 0 ? when : 0);
        o->strike = (uint8_t)named;
        o->within = (uint8_t)number(r, j, "within", 1, 60, 9);
        o->rate = (uint8_t)number(r, j, "rate", 1, 20, 2);
        o->hit = (uint16_t)state(r, json_get(j, "hit"));
        o->recover = (uint16_t)state(r, json_get(j, "recover"));
        o->wait = number(r, j, "wait", 0, 99, 0);
        o->last = !j->next;
        const int then = json_get(j, "then") ? options(r, json_get(j, "then"), deep + 1) : -1;
        c->option[n].then = then;
    }
    return (int)first;
}

static void help(Reading *r, const Json *j, char *out)
{
    size_t n = 0;
    if (!j || (j->kind == JSON_TEXT && !strcmp(j->text, "stock"))) strcpy(out, "=");
    else if (j->kind == JSON_TEXT && !strcmp(j->text, "empty")) strcpy(out, "--");
    else if (j->kind != JSON_LIST || !j->count) complain(r, j, "\"help\" is \"stock\", \"empty\" or a list of parts, each a list of lines%s", "");
    else
        for (const Json *part = j->first; part && !wrong(r); part = part->next)
            for (const Json *line = part->first; line; line = line->next) {
                bool good = line->kind == JSON_TEXT && *line->text && strlen(line->text) < 20 && n + strlen(line->text) + 2 < HELP_SIZE;
                for (const char *p = line->kind == JSON_TEXT ? line->text : ""; *p && good; ++p) good = *p >= ' ' && *p < 'a' && !strchr("/|=", *p);
                if (!good) {
                    complain(r, line, "a line of help has up to 19 capital letters%s", "");
                    return;
                }
                n += (size_t)sprintf(out + n, "%s%s", line->text, line->next ? "/" : part->next ? "|" : "");
            }
}

static void powers(Reading *r, const Json *root)
{
    Character *c = r->c;
    if (root) only(r, root, power_words);
    for (int i = 0; i < POWERS && !wrong(r); ++i) {
        const Json *own = NULL;
        for (const Json *j = root ? root->first : NULL; j; j = j->next)
            if (word(power_words, j->key) == i) own = j;
        const char *icon = json_text(own, "icon", "stock");
        c->icon_look[i] = !strcmp(icon, "stock") ? LOOK_STOCK : !strcmp(icon, "empty") ? LOOK_EMPTY : LOOK_OWN;
        help(r, json_get(own, "help"), c->help[i]);
        if (c->icon_look[i] != LOOK_OWN) continue;
        size_t size;
        SoulPicture p = {0};
        char error[SOUL_REASON];
        uint8_t *data = soul_read(&r->package, icon, &size, error);
        if (!data || !soul_png_read(data, size, &p, error)) complain(r, own, "%s", error);
        else if (p.width != ICON_SIDE || p.height != ICON_SIDE) complain(r, own, "%.60s has to be 28 dots wide and high", icon);
        for (int k = 0; !wrong(r) && k < ICON_SIDE * ICON_SIDE; ++k) memcpy(c->icon[i][k], p.colors ? p.palette[p.pixels[k]] : p.pixels + 4 * k, 3);
        free(p.pixels);
        free(data);
    }
}

static int sound_of(Reading *r, const Json *j)
{
    const int n = j && j->kind == JSON_TEXT ? find_sound(r->c, j->text) : -1;
    if (n < 0 || r->c->sound[n].any_count || r->c->sound[n].game >= 0) complain(r, j, "a sound of his own has to come here%s", "");
    return n;
}

static void himself(Reading *r)
{
    static const struct {
        const char *name;
        int first, count;
    } said[] = {{"attack", 0, 2}, {"hit", 2, 4}, {"launched", 6, 2}, {"jump", 8, 1}, {"swept", 9, 1}, {"landing", 10, 1}, {"slide", 11, 1}};
    static const char *const stages[] = {"reach", "throw", "release"};
    Character *c = r->c;
    Json *root = json(r, "character.json");
    if (!root) return;
    only(r, root, "ground run_rate stance_rate walk strikes moves keeps needs powers voices throw_sounds combos outfit overdrive puffs");
    c->ground = number(r, root, "ground", 60, 200, GROUND);
    c->run_rate = number(r, root, "run_rate", 1, 20, 3);
    c->stance_rate = number(r, root, "stance_rate", 1, 20, 3);
    enum { SLOWEST = 1, FASTEST_WALK = 10 };
    static const char *const ways[2][2] = {{"forward", "back"}, {"forward_rate", "back_rate"}};
    const Json *walk = json_get(root, "walk");
    if (walk) only(r, walk, "forward back forward_rate back_rate");
    for (int i = 0; walk && i < 2; ++i) {
        const Json *speed = json_get(walk, ways[0][i]);
        c->walk_rate[i] = number(r, walk, ways[1][i], 1, 20, 0);
        if (!speed) continue;
        if (speed->kind != JSON_NUMBER || speed->number < SLOWEST || speed->number > FASTEST_WALK) complain(r, speed, "how fast he walks has to be from 1 to 10 dots in a step%s", "");
        else c->walk_speed[i] = (int)lround(speed->number * WALK_UNIT);
    }
    const Json *strikes = json_get(root, "strikes");
    if (strikes) only(r, strikes, normal_strikes);
    for (const Json *j = strikes ? strikes->first : NULL; j && !wrong(r); j = j->next) {
        const int n = word(normal_strikes, j->key);
        if (n < 0 || j->kind != JSON_LIST || j->count != 4) {
            complain(r, j, "a strike has to be four numbers: x, y, width and height%s", "");
            return;
        }
        for (unsigned i = 0; i < 4; ++i) {
            const Json *one = json_at(j, i);
            if (one->kind != JSON_NUMBER || one->number < (i < 2 ? -200 : 1) || one->number > 200) complain(r, one, "a strike's numbers have to be from -200 or 1 to 200%s", "");
            else c->strike[n][i] = (int16_t)lround(one->number);
        }
    }
    const Json *voices = json_get(root, "voices"), *thrown = json_get(root, "throw_sounds"), *combos = json_get(root, "combos");
    const Json *needs = json_get(root, "needs"), *keeps = json_get(root, "keeps"), *outfit = json_get(root, "outfit"), *pulse = json_get(root, "overdrive");
    if (voices) only(r, voices, "attack hit launched jump swept landing slide");
    for (int i = 0; i < 7; ++i) {
        const Json *v = json_get(voices, said[i].name);
        for (int k = 0; k < said[i].count; ++k)
            c->voice[said[i].first + k] = !v ? -1 : sound_of(r, v->kind == JSON_LIST && v->count ? json_at(v, (unsigned)k % v->count) : v);
    }
    if (thrown) only(r, thrown, "reach throw release");
    for (int i = 0; i < THROW_STAGES; ++i) c->throw_sound[i] = json_get(thrown, stages[i]) ? sound_of(r, json_get(thrown, stages[i])) : -1;
    if (combos) {
        only(r, combos, "high-punch high-kick knockback_damage");
        if (json_get(combos, "high-punch")) c->combo[0] = options(r, json_get(combos, "high-punch"), 0);
        if (json_get(combos, "high-kick")) c->combo[1] = options(r, json_get(combos, "high-kick"), 0);
        c->knockback_damage = number(r, combos, "knockback_damage", 0, 120, 0);
    }
    for (const Json *j = keeps ? keeps->first : NULL; j; j = j->next) {
        const int n = word("spine-rip polar-blast freeze-on-contact ice-clone ice-blast", j->text);
        if (n < 0) complain(r, j, "\"keeps\" can name spine-rip, polar-blast, freeze-on-contact, ice-clone and ice-blast%s", "");
        else c->keeps |= 1u << n;
    }
    for (const Json *j = needs ? needs->first : NULL; j; j = j->next) {
        const int of = word(power_words, j->key), on = word(power_words, j->text);
        if (of < 0 || on < 0) complain(r, j, "\"needs\" names powers: %s", power_words);
        else c->needs[of] = on;
    }
    if (outfit) {
        const Json *entries = json_get(outfit, "entries");
        const int own = word("- red green blue", json_text(outfit, "own", ""));
        only(r, outfit, "entries own");
        if (own < 1 || !entries || entries->kind != JSON_LIST || entries->count >= BODY_COLORS) complain(r, outfit, "\"outfit\" needs \"entries\", up to 31 colors, and \"own\": red, green or blue%s", "");
        c->clothes.own = (OwnColor)(own < 1 ? 1 : own);
        for (const Json *j = entries ? entries->first : NULL; j && !wrong(r); j = j->next) {
            if (j->number < 1 || j->number >= BODY_COLORS) complain(r, j, "the body's colors have the numbers 1 to 31%s", "");
            c->clothes.entry[c->clothes.count++] = (uint8_t)j->number;
        }
    }
    if (pulse) {
        const Json *list = json_get(pulse, "colors");
        only(r, pulse, "time fade colors");
        c->overdrive.time = number(r, pulse, "time", 1, 6000, 420);
        c->overdrive.fade = number(r, pulse, "fade", 1, 60, 5);
        if (!list || list->kind != JSON_LIST || !list->count || list->count > PULSE_COLORS) complain(r, pulse, "\"colors\" has to be a list of up to 8 colors%s", "");
        for (const Json *j = list ? list->first : NULL; j && !wrong(r); j = j->next) {
            const int32_t rgb = j->kind == JSON_TEXT ? soul_color(j->text) : -1;
            if (rgb < 0) complain(r, j, "a color is written like \"#ff8000\"%s", "");
            c->overdrive.color[c->overdrive.colors++] = (uint32_t)rgb;
        }
    }
    if (json_get(root, "puffs")) c->puffing = soul_bind(&c->book, json_get(root, "puffs"), &puffs_form, c->puffs);
    powers(r, json_get(root, "powers"));
    projectiles(r);
    c->book.file = "character.json";
    if (!wrong(r)) moves(r, json_get(root, "moves"));
}

/* ---- The ground ------------------------------------------------------------------ */

static void lower(int32_t *place, int32_t by)
{
    *place -= by;
}

static void settle_strike(Character *c, int32_t strike, int raise)
{
    if (strike >= 0) lower(&c->book.step[strike].v[STRIKE_Y], raise);
}

static void settle_step(void *context, SoulStep *s)
{
    Character *c = context;
    int32_t *v = s->v;
    const int raise = c->ground - GROUND;
    if (s->form == DO_STRIKE) settle_strike(c, v[TRY_STRIKE], raise);
    else if (s->form == DO_MOTION) settle_strike(c, v[MOTION_STRIKE], raise);
    else if (s->form == DO_RISE) settle_strike(c, v[RISE_STRIKE], raise);
    else if (s->form == DO_LEAP) settle_strike(c, v[LEAP_STRIKE], raise);
    else if (s->form == DO_HOLD) lower(&v[HOLD_Y], 2 * raise);
    else if (s->form == DO_EFFECT) lower(&v[EFFECT_Y], 2 * raise);
    else if (s->form == DO_AFTERIMAGE) {
        const RowList flight = c->art[v[AFTER_ART]].flight;
        for (int i = flight.first; i < flight.first + flight.count; ++i) c->picture[c->row[i].picture].leans = true;
    }
}

/* Another game puts a fighter's place at another height above the ground, often
 * another one for each fighter. Everything that hangs on his place goes along,
 * so that he and what he does stand on this game's ground. What a projectile
 * does once it flies hangs on its own place and stays as it is. */
static void settle(Character *c)
{
    const int raise = c->ground - GROUND;
    if (!raise) return;
    for (unsigned i = 0; i < c->sprites; ++i)
        if (c->sprite[i].told) c->sprite[i].y += raise;
    for (unsigned i = 0; i < c->moves; ++i) character_steps(c, c->move[i].v[MOVE_PROGRAM], settle_step, c);
    for (unsigned i = 0; i < c->pictures; ++i)
        if (c->picture[i].leans) c->picture[i].y += raise;
    for (unsigned i = 0; i < c->shots; ++i)
        if (c->shot[i][SHOT_PLACE] == PLACE_HIM) lower(&c->shot[i][SHOT_Y], 2 * raise);
    for (unsigned i = 0; i < c->reactions; ++i) {
        SoulStep *s = &c->book.step[c->reaction[i]];
        if (s->form == TO_SHOCKED) lower(&s->v[SHOCKED_Y], 2 * raise);
    }
    if (c->puffing) lower(&c->puffs[PUFFS_Y], 2 * raise);
}

Character *character_open(const char *path, char error[SOUL_REASON])
{
    Character *c = calloc(1, sizeof *c);
    Reading *r = calloc(1, sizeof *r);
    *error = 0;
    if (!c || !r) {
        snprintf(error, SOUL_REASON, "no memory");
        free(c);
        free(r);
        return NULL;
    }
    r->c = c;
    c->book = (SoulBook){.steps = move_forms, .steps_count = STEP_FORMS, .find = find, .context = r, .file = SOUL_MANIFEST};
    c->combo[0] = c->combo[1] = -1;
    for (int i = 0; i < POWERS; ++i) c->needs[i] = -1;
    for (int i = 0; i < VOICES_OF_PLAYER; ++i) c->voice[i] = -1;
    if (!soul_open(&r->package, path, error)) {
        free(r);
        free(c);
        return NULL;
    }
    snprintf(c->id, sizeof c->id, "%s", r->package.id);
    snprintf(c->name, sizeof c->name, "%s", r->package.name);
    if (strcmp(r->package.game, "mkmsz")) complain(r, NULL, "this character is for another game: %s", r->package.game);
    r->palettes = json(r, "palettes.json");
    if (!wrong(r)) c->body_colors = colors(r, "body", BODY_COLORS, c->body_color);
    r->origins = json(r, "origins.json");
    sounds(r);
    if (!wrong(r)) animations(r);
    if (!wrong(r)) arts(r);
    if (!wrong(r)) effects(r);
    if (!wrong(r)) reactions(r);
    if (!wrong(r)) himself(r);
    if (!wrong(r)) settle(c);
    snprintf(error, SOUL_REASON, "%s", c->book.error);
    for (unsigned i = 0; i < r->files; ++i) json_free(&r->file[i]);
    soul_close(&r->package);
    free(r);
    c->book.file = NULL;
    if (!*error) return c;
    character_close(c);
    return NULL;
}

void character_close(Character *c)
{
    if (!c) return;
    for (unsigned i = 0; i < c->sprites; ++i) free(c->sprite[i].pixels);
    for (unsigned i = 0; i < c->pictures; ++i) free(c->picture[i].pixels);
    for (unsigned i = 0; i < c->waves; ++i) free(c->wave[i].sound.samples);
    free(c->book.step);
    free(c);
}
