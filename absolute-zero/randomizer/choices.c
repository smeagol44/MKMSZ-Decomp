#include "choices.h"
#include "extract.h"
#include "voice.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const off_on[] = {"Off", "On"};
static const char *const levels[] = {"Very easy", "Easy", "Medium", "Hard", "Very hard"};
static const char *const needs[] = {"As in the game", "None", "1 power", "2 powers", "3 powers", "4 powers", "5 powers",
                                    "6 powers", "7 powers", "8 powers", "9 powers", "By seed"};
static const char *const reach[] = {"Everything", "The end"};
static const char sub_zero[] = "sub-zero";
static const char *const outfits[] = {"Own colors", "Red",  "Green",   "Purple",  "Orange",   "Yellow",
                                      "Cyan",       "Pink", "By seed", "Rainbow", "Any color"};
static const char *const turns[] = {"Turn button", "Automatic"}, *const styles[] = {"Classic", "Modern"};
static const char *const jumps[] = {"Up", "Kick buttons"}, *const runs[] = {"Hold", "Automatic"};
static const char *const after[] = {"Stage map", "Next stage"}, *const scenes[] = {"Skip", "Play"};

const ChoiceInfo choice_info[CHOICE_COUNT] = {
    [CHOICE_DIFFICULTY] = {"difficulty", "Difficulty", "Strength of the opponents", "Rules", 0, 4, 4, levels},
    [CHOICE_LIVES] = {"lives", "Lives", "Per continue", NULL, 1, 10, 5, NULL},
    [CHOICE_CONTINUES] = {"continues", "Continues", "The run ends when lives and continues are used up", NULL, 0, 5, 3, NULL},
    [CHOICE_HEALTH] = {"keep_health", "Keep health", "Health carries over from stage to stage", NULL, 0, 1, 1, off_on},
    [CHOICE_POWERS] = {"powers", "Powers as pickups", "Nine powers lie in the stages. Off: they come with experience",
                       "What is where", 0, 1, 1, off_on},
    [CHOICE_ORDER] = {"power_order", "Shuffled powers", "The powers come in another order", NULL, 0, 1, 0, off_on},
    [CHOICE_CLEARS] = {"clears", "Rewards for stages", "Clearing a stage gives something, too", NULL, 0, 1, 1, off_on},
    [CHOICE_ENEMIES] = {"enemies", "Shuffled enemies", "Other opponents wait in the stages", NULL, 0, 1, 0, off_on},
    [CHOICE_REQUIRED] = {"required", "Final door", "Powers needed to face the end of Fortress", NULL, 0, 11, 0, needs},
    [CHOICE_COMPLETE] = {"complete", "Always in reach", "What every seed guarantees to be reachable", NULL, 0, 1, 0, reach},
    [CHOICE_ALL_KEYS] = {"all_keys", "All keys", "Every door opens from the start", "For trying things out", 0, 1, 0, off_on},
    [CHOICE_ALL_POWERS] = {"all_powers", "All powers", "Every power from the start", NULL, 0, 1, 0, off_on},

    [CHOICE_FIGHTER] = {"fighter", "Fighter", "Who you play. More of them: main menu, Extras, S.O.U.L.", NULL, 0, 0, 0, NULL},
    [CHOICE_OUTFIT] = {"outfit", "Outfit", "Color of the clothing", "Fighter", 0, OUTFIT_HUE, 0, outfits},
    [CHOICE_HUE] = {"hue", "Color", "Around the color wheel, from red over green and blue", NULL, 0, 35, 20, NULL},
    [CHOICE_RIVAL] = {"rival", "Scorpion in Temple", "Who stands in for him. He fights the way Scorpion does", "Opponents", 0, 0, 0, NULL},
    [CHOICE_TURN] = {"turn", "Turning", "Automatic: face the way you walk, and hold Turn to walk backwards", "Controls", 0, 1, 0, turns},
    [CHOICE_ATTACK] = {"attack", "Attacks", "Modern: one attack button, and a direction decides the attack", NULL, 0, 1, 0, styles},
    [CHOICE_SPECIALS] = {"specials", "Special moves", "Modern: Low punch and a direction. For Sub-Zero", NULL, 0, 1, 0, styles},
    [CHOICE_JUMP] = {"jump", "Jumping", "The kick buttons need modern attacks and special moves", NULL, 0, 1, 0, jumps},
    [CHOICE_RUN] = {"run", "Running", "Automatic: run, and hold Run to walk", NULL, 0, 1, 0, runs},
    [CHOICE_MAP] = {"map", "Minimap", "The stage around you, with what still lies there", "Display", 0, 1, 1, off_on},
    [CHOICE_NEWS] = {"messages", "Messages", "Names what you find, and where it belongs", NULL, 0, 1, 1, off_on},
    [CHOICE_TOASTY] = {"toasty", "Toasty!", "With Mortal Kombat Trilogy imported from ROM", NULL, 0, 1, 1, off_on},
    [CHOICE_AFTER] = {"after", "After a stage", "Where a cleared stage leads", "Stages", 0, 1, 0, after},
    [CHOICE_STORY] = {"story", "Temple's opening", "The story and the walk to the gate", NULL, 0, 1, 0, scenes},
    [CHOICE_VOICE] = {"voice", "Opening voices", "One line of the opening, with Trilogy imported from ROM. The seed picks it", NULL, 0, 1, 1, off_on},
};

void choices_default(Choices *c)
{
    memset(c, 0, sizeof *c);
    for (int i = 0; i < CHOICE_COUNT; ++i) c->value[i] = choice_info[i].normal;
}

/* The rows that the story has. The others are about the way through a run. */
static bool told(int i)
{
    return i >= RUN_CHOICES && i != CHOICE_AFTER && i != CHOICE_STORY;
}

void choices_plain(Choices *c)
{
    choices_default(c);
    for (int i = RUN_CHOICES; i < CHOICE_COUNT; ++i)
        if (told(i) && i != CHOICE_HUE) c->value[i] = 0;
}

bool choices_original(const Choices *c)
{
    if (*c->absent) return false;
    for (int i = RUN_CHOICES; i < CHOICE_COUNT; ++i)
        if (told(i) && i != CHOICE_HUE && c->value[i]) return false;
    return true;
}

/* Its value counts the members of the roster, from 1. */
static bool of_roster(Choice which)
{
    return which == CHOICE_FIGHTER || which == CHOICE_RIVAL;
}

static int highest(const Choices *c, Choice which)
{
    return of_roster(which) ? c->roster ? (int)c->roster->ready : 0 : choice_info[which].high;
}

static const RosterMember *member_of(const Choices *c, Choice which)
{
    const int v = c->value[which];
    return of_roster(which) && v > 0 && v <= highest(c, which) ? &c->roster->member[v - 1] : NULL;
}

const RosterMember *choices_character(const Choices *c)
{
    return member_of(c, CHOICE_FIGHTER);
}

const RosterMember *choices_rival(const Choices *c)
{
    return member_of(c, CHOICE_RIVAL);
}

const char *choices_absent(const Choices *c)
{
    if (!*c->absent) return NULL;
    for (unsigned i = 0; extract_id(i); ++i)
        if (!strcmp(extract_id(i), c->absent)) return extract_name(i);
    return c->absent;
}

bool choice_open(const Choices *c, Choice which)
{
    const int *v = c->value;
    switch (which) {
    case CHOICE_JUMP: return v[CHOICE_ATTACK] && v[CHOICE_SPECIALS] && !v[CHOICE_FIGHTER];
    /* Modern special moves are Sub-Zero's own ones. */
    case CHOICE_SPECIALS: return !v[CHOICE_FIGHTER];
    case CHOICE_HUE: return v[CHOICE_OUTFIT] == OUTFIT_HUE;
    default: return true;
    }
}

/* Closed choices fall back, so that no other part has to know the rules. */
static void settle(Choices *c)
{
    if (!choice_open(c, CHOICE_SPECIALS)) c->value[CHOICE_SPECIALS] = 0;
    if (!choice_open(c, CHOICE_JUMP)) c->value[CHOICE_JUMP] = 0;
}

static void want(Choices *c, const char *id)
{
    const int at = *id && strcmp(id, sub_zero) ? roster_find(c->roster, id) : -1;
    c->value[CHOICE_FIGHTER] = at + 1;
    snprintf(c->absent, sizeof c->absent, "%s", at < 0 && strcmp(id, sub_zero) ? id : "");
}

void choices_roster(Choices *c, const Roster *roster)
{
    const RosterMember *before = choices_character(c), *rival = choices_rival(c);
    char id[SOUL_ID], other[SOUL_ID];
    snprintf(id, sizeof id, "%s", before ? before->file.id : c->absent);
    snprintf(other, sizeof other, "%s", rival ? rival->file.id : "");
    c->roster = roster;
    want(c, id);
    c->value[CHOICE_RIVAL] = roster_find(roster, other) + 1;
    settle(c);
}

void choice_step(Choices *c, Choice which, int direction)
{
    const ChoiceInfo *i = &choice_info[which];
    const int count = highest(c, which) - i->low + 1;
    int v = c->value[which] - i->low + (direction ? direction : 1);
    if (!choice_open(c, which)) return;
    if (which == CHOICE_FIGHTER && *c->absent) {
        *c->absent = 0; /* and Sub-Zero is next */
        return;
    }
    if (!direction || count == 2 || which == CHOICE_HUE) v = (v + count) % count;
    c->value[which] = i->low + (v < 0 ? 0 : v >= count ? count - 1 : v);
    settle(c);
}

void choice_text(const Choices *c, Choice which, char *text, size_t size)
{
    const int v = c->value[which];
    const RosterMember *member = member_of(c, which);
    if (which == CHOICE_FIGHTER && *c->absent) snprintf(text, size, "%s (missing)", choices_absent(c));
    else if (which == CHOICE_FIGHTER) snprintf(text, size, "%s", member ? member->file.name : "Sub-Zero");
    else if (which == CHOICE_RIVAL) snprintf(text, size, "%s", member ? member->file.name : "Himself");
    else if (choice_info[which].names) snprintf(text, size, "%s", choice_info[which].names[v]);
    else if (which == CHOICE_HUE) snprintf(text, size, "%d°", v * 10);
    else snprintf(text, size, "%d", v);
}

void choices_run(const Choices *c, RunOptions *o)
{
    const int *v = c->value;
    memset(o, 0, sizeof *o);
    seed_from_text(c->seed, o->plan.seed);
    o->plan.powers = v[CHOICE_POWERS] != 0;
    o->plan.clears = v[CHOICE_CLEARS] != 0;
    o->plan.beatable = v[CHOICE_COMPLETE] != 0;
    o->plan.required = v[CHOICE_REQUIRED] == 11 ? REQUIRED_BY_SEED : v[CHOICE_REQUIRED] - 1;
    o->plan.shuffle_powers = v[CHOICE_ORDER] != 0;
    o->plan.enemies = v[CHOICE_ENEMIES] != 0;
    o->difficulty = v[CHOICE_DIFFICULTY];
    o->lives = v[CHOICE_LIVES];
    o->continues = v[CHOICE_CONTINUES];
    o->keep_health = v[CHOICE_HEALTH] != 0;
    o->story = v[CHOICE_STORY] != 0;
    o->all_keys = v[CHOICE_ALL_KEYS] != 0;
    o->all_powers = v[CHOICE_ALL_POWERS] != 0;
}

void choices_extras(const Choices *c, Extras *x)
{
    const int *v = c->value;
    *x = (Extras){.moves = {v[CHOICE_TURN] != 0, v[CHOICE_ATTACK] != 0, choice_open(c, CHOICE_SPECIALS) && v[CHOICE_SPECIALS],
                            choice_open(c, CHOICE_JUMP) && v[CHOICE_JUMP],
                            v[CHOICE_RUN] != 0},
                   .toasty = v[CHOICE_TOASTY] != 0, .outfit = {.mode = v[CHOICE_OUTFIT], .hue = v[CHOICE_HUE] * 10.}};
    char seed[SEED_LENGTH + 1];
    seed_from_text(c->seed, seed);
    if (x->outfit.mode == OUTFIT_SEED) x->outfit.hue = outfit_seed_hue(seed);
    x->voice = v[CHOICE_VOICE] ? voice_of_seed(seed) : -1;
}

/* ---- Files ---------------------------------------------------------------- */

typedef struct {
    char *text;
    size_t size, length; /* length also counts what didn't fit */
} Out;

static void line(Out *o, const char *format, ...)
{
    va_list list;
    va_start(list, format);
    const size_t left = o->length < o->size ? o->size - o->length : 0;
    const int n = vsnprintf(left ? o->text + o->length : NULL, left, format, list);
    va_end(list);
    if (n > 0) o->length += (size_t)n;
}

/* The value of a key: its start in the text, up to the end of the line. */
static const char *seek(const char *text, const char *key)
{
    const size_t n = strlen(key);
    for (const char *p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL)
        if (!strncmp(p, key, n) && p[n] == '=') return p + n + 1;
    return NULL;
}

static bool ends(char c)
{
    return !c || c == '\n' || c == '\r';
}

/* A list of numbers within a range. A missing key leaves them alone. */
static bool numbers(const char *text, const char *key, long low, long high, long *to, unsigned count)
{
    const char *p = seek(text, key);
    if (!p) return false;
    for (unsigned i = 0; i < count; ++i) {
        char *end;
        to[i] = strtol(p, &end, 10);
        if (end == p || to[i] < low || to[i] > high) return false;
        p = end + (i + 1 < count && *end == ',');
    }
    return ends(*p);
}

static void write_choices(Out *o, const Choices *c, int from, int to)
{
    const RosterMember *member = choices_character(c), *rival = choices_rival(c);
    for (int i = from; i < to; ++i)
        if (i == CHOICE_FIGHTER) line(o, "%s=%s\n", choice_info[i].key, member ? member->file.id : *c->absent ? c->absent : sub_zero);
        else if (i == CHOICE_RIVAL) line(o, "%s=%s\n", choice_info[i].key, rival ? rival->file.id : "");
        else line(o, "%s=%d\n", choice_info[i].key, c->value[i]);
}

size_t choices_write(const Choices *c, int from, int to, char *text, size_t size)
{
    Out o = {text, size, 0};
    write_choices(&o, c, from, to);
    return o.length;
}

static void read_id(char id[SOUL_ID], const char *text)
{
    snprintf(id, SOUL_ID, "%.*s", (int)strcspn(text, "\r\n"), text);
}

/* In files from before the packages the four fighters had numbers. */
static void read_fighter(Choices *c, const char *text)
{
    static const char *const old[] = {sub_zero, "sektor", "reptile", "rayden", "cyber-smoke"};
    char id[SOUL_ID];
    read_id(id, text);
    if (*id >= '0' && *id <= '4' && !id[1]) snprintf(id, sizeof id, "%s", old[*id - '0']);
    want(c, id);
}

bool choices_read(Choices *c, int from, int to, const char *text)
{
    bool good = true;
    for (int i = from; i < to; ++i) {
        long v;
        const char *value = seek(text, choice_info[i].key);
        if (!value) continue;
        if (i == CHOICE_FIGHTER) read_fighter(c, value);
        else if (i == CHOICE_RIVAL) {
            char id[SOUL_ID];
            read_id(id, value);
            c->value[i] = roster_find(c->roster, id) + 1;
        }
        else if (numbers(text, choice_info[i].key, choice_info[i].low, choice_info[i].high, &v, 1)) c->value[i] = (int)v;
        else good = false;
    }
    settle(c);
    return good;
}

static void hex(Out *o, const char *key, const uint8_t *bytes, size_t count)
{
    line(o, "%s=", key);
    for (size_t i = 0; i < count; ++i) line(o, "%02x", bytes[i]);
    line(o, "\n");
}

static bool unhex(const char *text, const char *key, uint8_t *bytes, size_t count)
{
    const char *p = seek(text, key);
    for (size_t i = 0; p && i < count; ++i, p += 2) {
        unsigned v = 0;
        for (int j = 0; j < 2; ++j) {
            const char *digits = "0123456789abcdef", *at = p[j] ? strchr(digits, p[j]) : NULL;
            if (!at) return false;
            v = v << 4 | (unsigned)(at - digits);
        }
        bytes[i] = (uint8_t)v;
    }
    return p && ends(*p);
}

size_t run_write(const Choices *c, const Progress *run, char *text, size_t size)
{
    Out o = {text, size, 0};
    line(&o, "# Absolute Zero randomizer run\nversion=1\nseed=%s\n", c->seed);
    write_choices(&o, c, 0, RUN_CHOICES);
    hex(&o, "found", run->collected, sizeof run->collected);
    line(&o, "cleared=%d\npowers_found=%d\nsparks=%d\npage=%d\nstage=%d\nxp=%ld\nlives_left=%d\ncontinues_left=%d\nhealth=%d\n",
         run->cleared, run->powers, run->sparks, run->page, run->stage, (long)run->xp, run->lives, run->continues, run->health);
    line(&o, "over=%d\nwon=%d\nsteps=%lu\nfalls=%lu\n", run->over, run->won, (unsigned long)run->steps, (unsigned long)run->falls);
    for (int i = 0; i < BOXES; ++i) {
        line(&o, "box%d=", i + 1);
        for (int j = 0; j < SLOTS; ++j) line(&o, "%d%s", run->box[i][j], j + 1 < SLOTS ? "," : "\n");
    }
    line(&o, "owed_count=%d\n", run->owed_count);
    for (int i = 0; i < run->owed_count; ++i) line(&o, "owed%d=%d\n", i, run->owed[i]);
    return o.length;
}

bool run_read(Choices *c, Progress *run, const char *text)
{
    enum { MANY = 0x7fffffff };
    long v;
    char key[16];
    const char *seed = seek(text, "seed");
    if (!numbers(text, "version", 1, 1, &v, 1) || !seed || !choices_read(c, 0, RUN_CHOICES, text)) return false;
    size_t n = strcspn(seed, "\r\n");
    if (!n || n > SEED_TEXT) return false;
    memcpy(c->seed, seed, n);
    c->seed[n] = 0;

    memset(run, 0, sizeof *run);
    if (!unhex(text, "found", run->collected, sizeof run->collected)) return false;
#define FIELD(name, field, type, low, high)                      \
    if (!numbers(text, name, low, high, &v, 1)) return false;    \
    run->field = (type)v
    FIELD("cleared", cleared, uint8_t, 0, 255);
    FIELD("powers_found", powers, uint8_t, 0, POWERS);
    FIELD("sparks", sparks, uint8_t, 0, SPARKS);
    FIELD("page", page, uint8_t, 0, BOXES);
    FIELD("stage", stage, int8_t, -1, 9);
    FIELD("xp", xp, int32_t, 0, 99999);
    FIELD("lives_left", lives, int16_t, 0, 999);
    FIELD("continues_left", continues, int16_t, 0, 99);
    FIELD("health", health, int16_t, 0, 999);
    FIELD("over", over, bool, 0, 1);
    FIELD("won", won, bool, 0, 1);
    FIELD("steps", steps, uint32_t, 0, MANY);
    FIELD("falls", falls, uint32_t, 0, MANY);
    for (int i = 0; i < BOXES; ++i) {
        long slot[SLOTS];
        snprintf(key, sizeof key, "box%d", i + 1);
        if (!numbers(text, key, NO_ITEM, 0x7f, slot, SLOTS)) return false;
        for (int j = 0; j < SLOTS; ++j) {
            /* Only consumables are ever kept there. */
            const Reward r = reward_of_item((int)slot[j]);
            if (r >= FIRST_KEY && r < REWARDS) return false;
            run->box[i][j] = (int8_t)slot[j];
        }
    }
    FIELD("owed_count", owed_count, uint8_t, 0, PLACES_WITH_CLEARS);
    for (int i = 0; i < run->owed_count; ++i) {
        snprintf(key, sizeof key, "owed%d", i);
        FIELD(key, owed[i], uint8_t, 0, PLACES_WITH_CLEARS - 1);
    }
#undef FIELD
    return true;
}
