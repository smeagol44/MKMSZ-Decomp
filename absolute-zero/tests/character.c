/* Character packages without any media: the starter, what is wrong with a
 * package, the installed ones and a move's steps.
 *   character_test FOLDER    (made anew, in the build folder) */
#include "character.h"
#include "roster.h"
#include "starter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) \
    if (!(x)) return fprintf(stderr, "line %d: %s (%s)\n", __LINE__, #x, error), 1

static char error[SOUL_REASON], root[900];

static const char *in(const char *name)
{
    static char path[4][1200];
    static int next;
    char *p = path[next++ & 3];
    snprintf(p, sizeof path[0], "%s/%s", root, name);
    return p;
}

/* Put `now` in the place of `was` in one file, and say why the package is
 * refused, or "" if it isn't. The file is as before afterwards. */
static const char *spoiled(const char *file, const char *was, const char *now)
{
    static char reason[SOUL_REASON];
    char path[200];
    size_t size = 0;
    snprintf(path, sizeof path, "ada/%s", file);
    char *text = (char *)soul_load(in(path), 1 << 20, &size), *at = text ? strstr(text, was) : NULL, *other = malloc(size + strlen(now) + 1);
    strcpy(reason, "nothing to change");
    if (at && other) {
        const size_t before = (size_t)(at - text), after = size - before - strlen(was);
        memcpy(other, text, before);
        memcpy(other + before, now, strlen(now));
        memcpy(other + before + strlen(now), at + strlen(was), after);
        soul_save(in(path), other, before + strlen(now) + after);
        character_close(character_open(in("ada"), reason));
        soul_save(in(path), text, size);
    }
    free(text);
    free(other);
    return reason;
}

static int starter(void)
{
    CHECK(!starter_write(root, "No Spaces", "Ada", error) && !starter_write(root, "ada", "Quote\"", error));
    CHECK(starter_write(root, "ada", "Ada", error));
    CHECK(!starter_write(root, "ada", "Ada", error)); /* never over another one */
    Character *c = character_open(in("ada"), error);
    CHECK(c && !strcmp(c->id, "ada") && !strcmp(c->name, "Ada") && c->moves == 2 && c->commands == 2 && c->sounds == 2);
    for (const StateSlot *s = state_slots; s->name; ++s) CHECK(character_animation(c, s->name) >= 0 || !strncmp(s->name, "combo-", 6)); /* more combos are extra */
    /* Forward, forward and low punch, the newest first, on either side. */
    const CharacterCommand *k = &c->command[0];
    CHECK(k->table == TABLE_LOW_PUNCH && k->mask == 0x80 && k->count == 2 && k->right[0] == 9 && k->left[1] == 8);
    /* His feet are on the ground. */
    const CharacterPicture *p = &c->sprite[0];
    CHECK(!strcmp(p->name, "stance-1") && p->height - p->y == 120 && p->pixels && p->x > 0 && p->x < p->width);
    character_close(c);
    return 0;
}

static int refusals(void)
{
    static const struct {
        const char *file, *was, *now, *said;
    } cases[] = {
        {"moves/spark.json", "\"wait\"", "\"weight\"", "weight"},                     /* a step that there isn't */
        {"moves/spark.json", "\"rate\": 3", "\"rat\": 3", "rat"},                   /* a misspelled value */
        {"moves/spark.json", "\"steps\": 10", "\"steps\": 100000", "steps"},         /* out of its range */
        {"moves/spark.json", "\"projectile\": \"spark\"", "\"projectile\": \"no\"", "no"},
        {"moves/spark.json", "\"ice-blast\"", "\"slide\"", "slide"},
        {"moves/spark.json", "{\"do\": \"end\"}", "{\"do\": \"end\"", "moves/spark.json"}, /* not JSON */
        {"animations.json", "\"stance\"", "\"stand\"", "stance"},
        {"animations.json", "{\"loop\": 0}", "{\"loop\": 9}", "jump"},
        {"animations.json", "\"stance-2\"", "\"../../secret\"", "secret"},            /* no way out of the package */
        {"character.json", "\"rush\"]", "\"rush\", \"nothing\"]", "nothing"},
        {"sounds.json", "sounds/spark.wav", "sounds/none.wav", "none"},
        {"palettes.json", "\"#f7d6b5\"", "\"red\"", "palettes.json"},
        {"soul.json", "\"mkmsz\"", "\"other\"", "another game"},
        {"soul.json", "\"soul\": 1", "\"soul\": 99", "99"},
    };
    CHECK(!*spoiled("moves/spark.json", "\"steps\": 10", "\"steps\": 11"));
    for (unsigned i = 0; i < sizeof cases / sizeof *cases; ++i) {
        const char *said = spoiled(cases[i].file, cases[i].was, cases[i].now);
        if (!strstr(said, cases[i].said)) return fprintf(stderr, "%s with %s: \"%s\"\n", cases[i].file, cases[i].now, said), 1;
    }
    return 0;
}

/* Steps, flights and reactions that the example doesn't use. */
static int vocabulary(void)
{
    static const char *const steps[] = {
        "{\"do\": \"above\", \"height\": 140}",
        "{\"do\": \"repeat\", \"count\": 8, \"steps\": [{\"do\": \"hover\"}, {\"do\": \"steer\", \"x\": 8, \"y\": 6, \"climb\": true}, {\"do\": \"wait\", \"steps\": 1}]}",
        "{\"do\": \"shield\", \"steps\": 60, \"blink\": {\"color\": \"#40ff80\", \"count\": 12, \"steps\": 2}}",
        "{\"do\": \"hurt\", \"damage\": 6}",
        "{\"do\": \"leap\", \"forward\": 9, \"y\": -8, \"gravity\": 1.2, \"strike_when\": \"falling\", \"back_x\": -4, \"back_y\": -6, \"strike\": {\"box\": [60, 10, 60, 60], \"damage\": 9, \"blocked_damage\": 2, \"reaction\": \"knockdown\"}}",
    };
    static const char *const flights[] = {
        "\"y\": -6, \"gravity\": 1.2, \"floor\": \"bounce\", \"bounce\": 40, \"life\": 30, \"blast\": {\"box\": [60, -20, 120, 100], \"damage\": 18, \"blocked_damage\": 4, \"reaction\": \"launch\"}, \"art\"",
        "\"from\": \"floor\", \"life\": 20, \"art\"", "\"returns\": 24, \"steer\": 6, \"art\"",
    };
    for (unsigned i = 0; i < sizeof steps / sizeof *steps; ++i) {
        const char *said = spoiled("moves/spark.json", "{\"do\": \"wait\", \"steps\": 10}", steps[i]);
        if (*said) return fprintf(stderr, "%s: \"%s\"\n", steps[i], said), 1;
    }
    for (unsigned i = 0; i < sizeof flights / sizeof *flights; ++i) {
        const char *said = spoiled("projectiles.json", "\"art\"", flights[i]);
        if (*said) return fprintf(stderr, "%s: \"%s\"\n", flights[i], said), 1;
    }
    CHECK(!*spoiled("moves/spark.json", "\"cost\": ", "\"only_in_air\": true, \"cost\": "));
    return 0;
}

static int installed(void)
{
    char id[SOUL_ID];
    Roster r;
    roster_open(&r, in("nowhere"));
    CHECK(!r.count && roster_find(&r, "ada") == -1);
    roster_close(&r);
    /* From outside into the folder as one file, twice, and never over a folder. */
    CHECK(roster_install(in("ada"), in("cast"), id, error) && !strcmp(id, "ada"));
    CHECK(roster_install(in("cast/ada.soul"), in("cast"), id, error));
    CHECK(starter_write(in("cast"), "zoe", "Zoe", error) && starter_write(in("cast"), "bad", "Bad", error));
    CHECK(!roster_install(in("cast/zoe"), in("cast"), id, error) && strstr(error, "folder"));
    CHECK(soul_save(in("cast/bad/animations.json"), "{}", 2) && soul_save(in("junk.soul"), "junk", 4));
    CHECK(!roster_install(in("junk.soul"), in("cast"), id, error) && *error);
    roster_open(&r, in("cast"));
    CHECK(r.count == 3 && r.ready == 2 && roster_find(&r, "ada") == 0 && roster_find(&r, "zoe") == 1 && roster_find(&r, "bad") == -1);
    CHECK(!strcmp(r.member[2].file.name, "Bad") && *r.member[2].file.error);
    const RosterMember *m = &r.member[0];
    CHECK(m->guides == 2 && !strcmp(m->guide[0].title, "Spark") && !strcmp(m->guide[0].command, "Forward, forward, low punch"));
    CHECK(m->width > 20 && m->height > 90 && m->key == r.member[1].key);
    roster_close(&r);
    return 0;
}

/* What an earlier run left. */
static void clear(void)
{
    static const char *const folders[] = {"ada", "cast/zoe", "cast/bad"};
    for (int i = 0; i < 3; ++i) soul_remove(in(folders[i]));
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    snprintf(root, sizeof root, "%s", argv[1]);
    clear();
    if (!soul_folder(root) || starter() || refusals() || vocabulary() || installed()) return 1;
    clear();
    puts("Characters: the starter, 14 refusals, more of the vocabulary and the installed ones");
    return 0;
}
