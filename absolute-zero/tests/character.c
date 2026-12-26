/* Character packages without any media: the starter, what is wrong with a
 * package, the installed ones and a move's steps.
 *   character_test FOLDER    (made anew, in the build folder) */
#include "build.h"
#include "character.h"
#include "fill_sprites.h"
#include "extract.h"
#include "merge.h"
#include "poses.h"
#include "roster.h"
#include "starter.h"
#include <inttypes.h>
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
    for (const StateSlot *s = state_slots; s->name; ++s) CHECK(character_animation(c, s->name) >= 0 || !strncmp(s->name, "combo-", 6) || !strcmp(s->name, "impaled")); /* more combos are extra */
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
        {"character.json", "\"run_rate\"", "\"walk\": {\"forward\": 11}, \"run_rate\"", "from 1 to 10"},
        {"character.json", "\"run_rate\"", "\"walk\": {\"up\": 3}, \"run_rate\"", "up"},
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
        "{\"do\": \"steer\", \"x\": 10, \"y\": 8, \"ceiling\": 110, \"about\": 64, \"lift\": 0.155, \"sink\": 0.108}, {\"do\": \"wait\", \"steps\": 1}",
        "{\"do\": \"motion\", \"poses\": [{\"picture\": \"stance-1\", \"ticks\": 9, \"x\": 12, \"y\": -4}, {\"ticks\": 30, \"y\": 4}], \"aim\": 0, \"aim_ticks\": 18, \"lands\": true}",
    };
    static const char *const flights[] = {
        "\"y\": -6, \"gravity\": 1.2, \"floor\": \"bounce\", \"bounce\": 40, \"life\": 30, \"blast\": {\"box\": [60, -20, 120, 100], \"damage\": 18, \"blocked_damage\": 4, \"reaction\": \"launch\"}, \"art\"",
        "\"from\": \"floor\", \"life\": 20, \"art\"", "\"returns\": 24, \"steer\": 6, \"art\"",
        "\"wrap\": 2, \"wrap_at\": 56, \"strike_from\": 2, \"strike_until\": 9, \"blocked_at\": [4, -6], \"blocked_x\": -8, \"y_speeds\": [-2, 0, 2.5], \"hum\": \"spark\", \"hum_at\": 5, \"art\"",
    };
    for (unsigned i = 0; i < sizeof steps / sizeof *steps; ++i) {
        const char *said = spoiled("moves/spark.json", "{\"do\": \"wait\", \"steps\": 10}", steps[i]);
        if (*said) return fprintf(stderr, "%s: \"%s\"\n", steps[i], said), 1;
    }
    for (unsigned i = 0; i < sizeof flights / sizeof *flights; ++i) {
        const char *said = spoiled("projectiles.json", "\"art\"", flights[i]);
        if (*said) return fprintf(stderr, "%s: \"%s\"\n", flights[i], said), 1;
    }
    static const char *const slides[] = {"\"gravity\": 0.8, \"at\": 40, \"steps\": 6, \"push\"", "\"blink\": {\"color\": \"#40ff80\", \"count\": 2, \"steps\": 2}, \"push\""};
    for (unsigned i = 0; i < sizeof slides / sizeof *slides; ++i) CHECK(!*spoiled("reactions.json", "\"push\"", slides[i]));
    CHECK(!*spoiled("reactions.json", "\"stagger\", \"push\": 6", "\"dazed\", \"steps\": 40, \"push\": 9, \"pull\": 1.5, \"stop\": 30"));
    CHECK(!*spoiled("projectiles.json", "\"effect\": \"burst\"", "\"effect\": \"burst\", \"blocked_from\": 2, \"blocked_x\": -12"));
    /* His own way of walking, and nobody has to say it. */
    CHECK(!*spoiled("character.json", "\"run_rate\"", "\"walk\": {\"forward\": 5.2, \"back_rate\": 4}, \"run_rate\""));
    CHECK(!*spoiled("moves/spark.json", "\"cost\": ", "\"only_in_air\": true, \"cost\": "));
    return 0;
}

static bool ends(const char *text, const char *end)
{
    return strlen(text) >= strlen(end) && !strcmp(text + strlen(text) - strlen(end), end);
}

static bool character_there(const char *path)
{
    Character *c = character_open(path, error);
    character_close(c);
    return c != NULL;
}

/* Poses for the ropes and ledges, out of the starter's others. */
static int poses(void)
{
    static const char plan[] = "{\"rope-climb\": {\"make\": \"climb\", \"run\": \"run\", \"legs\": \"jump\"},"
                               " \"ledge-hang\": {\"make\": \"hang\", \"body\": \"jump\", \"arm\": \"low-punch\"}}";
    CHECK(soul_save(in("ada/poses.json"), plan, sizeof plan - 1) && poses_make(in("ada"), error));
    static const char shown[] = "\"rope-climb\": [[\"rope-climb-1\", \"rope-climb-2\", \"rope-climb-3\", \"rope-climb-4\", \"rope-climb-5\", \"rope-climb-6\"]],\n"
                                "  \"ledge-hang\": [[\"ledge-hang-1\", \"ledge-hang-2\", \"ledge-hang-3\"]],\n  ";
    size_t size;
    char *animations = (char *)soul_load(in("ada/animations.json"), 1 << 20, &size), *at = animations ? strstr(animations, "\"stance\"") : NULL;
    char *more = malloc(size + sizeof shown);
    CHECK(at && more);
    snprintf(more, size + sizeof shown, "%.*s%s%s", (int)(at - animations), animations, shown, at);
    CHECK(soul_save(in("ada/animations.json"), more, strlen(more)));
    free(animations);
    free(more);
    Character *c = character_open(in("ada"), error);
    CHECK(c);
    unsigned climbing = 0, hanging = 0;
    for (unsigned i = 0; i < c->sprites; ++i) {
        const CharacterPicture *p = &c->sprite[i];
        const bool rope = !strncmp(p->name, "rope-climb-", 11), ledge = !strncmp(p->name, "ledge-hang-", 11);
        if (!rope && !ledge) continue;
        /* A hand is at the place that he holds. */
        CHECK(p->x > 0 && p->x < p->width && p->height > 40 && p->height < 160);
        CHECK(!ledge || (p->y >= 0 && p->y < 20));
        climbing += rope;
        hanging += ledge;
    }
    CHECK(climbing == 6 && hanging == 3);
    character_close(c);
    /* The same each time. */
    uint64_t digest[2];
    for (int i = 0; i < 2; ++i) {
        SoulPackage package;
        CHECK((!i || poses_make(in("ada"), error)) && soul_open(&package, in("ada"), error));
        digest[i] = soul_digest(&package, NULL);
        soul_close(&package);
    }
    CHECK(digest[0] == digest[1]);
    static const char *const bad[][2] = {{"{\"rope-climb\": {\"make\": \"swim\"}}", "no way to be made"},
                                         {"{\"rope-climb\": {\"make\": \"climb\", \"run\": \"nobody\"}}", "\"nobody\", which shows nothing"}};
    for (int i = 0; i < 2; ++i) {
        CHECK(soul_save(in("ada/poses.json"), bad[i][0], strlen(bad[i][0])) && !poses_make(in("ada"), error));
        CHECK(strstr(error, bad[i][1]));
    }
    *error = 0;
    CHECK(soul_remove(in("ada")) && starter_write(root, "ada", "Ada", error));
    return 0;
}

static Word big(const uint8_t *p)
{
    return (Word)p[0] << 24 | (Word)p[1] << 16 | (Word)p[2] << 8 | p[3];
}
static void put_big(uint8_t *p, Word n)
{
    for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(n >> (24 - 8 * i));
}

/* A second fighter in an image that has only the places that he changes. */
static int rival(void)
{
    enum { KIND = 0xa0f6c, PACKAGE = 0xb2108, OPENING = 0xcb144, FROZEN = 0x45954, FALL = 0x1e };
    static const Word loads[][3] = {{0, 0x3c028029, 0x8c421c10}, {0x38, 0x3c118029, 0x8e311c10}, {0x64, 0x3c028029, 0x8c421c10},
                                    {0x1d4, 0x3c028029, 0x8c421c10}, {0x1f8, 0x3c028029, 0x8c421c10}};
    uint8_t *clean = calloc(1, 16 << 20), *file = clean ? clean + FIGHTER_FILE_ROM : NULL;
    Character *c = character_open(in("ada"), error);
    CHECK(clean && c);
    put_big(clean + KIND, 0x802e6e48);
    put_big(clean + PACKAGE, 0x802e6e48);
    for (int i = 0; i < 5; ++i) put_big(clean + OPENING + loads[i][0], loads[i][1]), put_big(clean + OPENING + loads[i][0] + 4, loads[i][2]);
    put_big(file + 4 * FALL, 0x1000);
    /* Two lights, and their ice. */
    file[FIGHTER_PALETTE + 2 * 32] = 0x7f, file[FIGHTER_PALETTE + 2 * 32 + 1] = 0xff;
    for (int i = 0; i < 256; ++i) file[FROZEN + 2 * i] = i == 32 ? 0x55 : 0x11;
    for (int own = 0; own < 2; ++own) {
        Image image = image_open(clean);
        Rival r;
        CHECK(image.data);
        Regions layout = {0};
        CHECK(rival_build(&r, &layout, own ? c : NULL, clean));
        rival_bind(&r, &image);
        snprintf(error, sizeof error, "%s", image.error);
        CHECK(!*error && !r.body.full && r.body.at - 0x80000000u >= RAM_SIZE && r.body.size == r.body.region->size);
        const uint8_t *his = r.body.region->bytes;
        CHECK(r.pointer >= r.body.at + FROZEN_PALETTE + PALETTE_BYTES);
        for (unsigned i = FIGHTER_FILE_SIZE; i < FROZEN_PALETTE + PALETTE_BYTES; ++i) CHECK(!his[i]);
        /* The game finds his file by his kind, in the opening too, and never the player's. */
        CHECK(big(image.data + KIND) == r.pointer && big(image.data + PACKAGE) == r.pointer && big(his + (r.pointer - r.body.at)) == r.body.at);
        for (int i = 0; i < 5; ++i) {
            const Word high = big(image.data + OPENING + loads[i][0]), low = big(image.data + OPENING + loads[i][0] + 4);
            CHECK((high << 16) + (Word)(int16_t)low == r.pointer && high >> 16 == loads[i][1] >> 16 && low >> 16 == loads[i][2] >> 16);
        }
        /* The picks lie in his own fall, at the same places as the player's in the game's. */
        CHECK(own ? r.fall > r.body.at + FIGHTER_FILE_SIZE && r.fall < r.pointer : r.fall == r.body.at + 0x1000);
        if (!own) CHECK(r.fall_at[0] == r.fall + 4 && r.fall_at[4] == r.fall + 28 && !r.body.words);
        /* Played backwards, a script stops, also if it begins before its own first picture. */
        if (own) CHECK(!big(his + (r.fall - r.body.at) - 4) && !big(his + (r.fall - r.body.at) - 8));
        for (int i = 0; i < RIVAL_HOOKS; ++i) CHECK(r.fall_at[i] >= r.fall && r.fall_at[i] < r.pointer);
        /* All that is filled in later lies in him and leads into him. */
        for (unsigned i = 0; i < r.body.words; ++i) {
            const BuildWord w = r.body.word[i];
            const Word at = w.at & 0x80000000u ? w.at - r.body.at : w.at;
            CHECK(at + 4 <= r.body.size && w.to - r.body.at < r.body.size);
        }
        if (own) {
            CHECK(!memcmp(his + FIGHTER_PALETTE, his + DOUBLE_PALETTE, 2 * BODY_COLORS));
            for (int i = 1; i < BODY_COLORS; ++i) CHECK(his[FROZEN + 2 * i] == 0x55 || his[FROZEN + 2 * i] == 0x11);
        } else CHECK(!memcmp(his, file, FIGHTER_FILE_SIZE));
        rival_free(&r);
        CHECK(!layout.first);
        free(image.data);
    }
    /* More than the entire old RAM budget, with repeated instances of
     * the same package. No game image is bound to any of these bodies. */
    enum { BODIES = 32 };
    Regions templates = {0};
    Rival *body = calloc(BODIES, sizeof *body);
    Machine *m = calloc(1, sizeof *m);
    CHECK(body && m && machine_open(m, NULL, NULL, 0));
    if (setjmp(m->trap)) return fprintf(stderr, "%s\n", m->error), 1;
    size_t bytes = 0;
    for (unsigned i = 0; i < BODIES; ++i) {
        CHECK(rival_build(&body[i], &templates, c, clean));
        bytes += body[i].body.size;
    }
    CHECK(bytes > RAM_SIZE && regions_copy(&m->regions, &templates));
    for (unsigned i = 0; i < BODIES; ++i) {
        rival_arrives(m, &body[i]);
        CHECK(word_at(m, body[i].pointer) == body[i].body.at);
        CHECK(body[i].fall > body[i].body.at && body[i].fall < body[i].pointer);
        put32(m, body[i].pointer, i + 1);
    }
    for (unsigned i = 0; i < BODIES; ++i) {
        CHECK(word_at(m, body[i].pointer) == i + 1);
        CHECK(big(body[i].body.region->bytes + (body[i].pointer - body[i].body.at)) == body[i].body.at);
    }
    Word hole = body[3].body.at;
    rival_free(&body[3]);
    CHECK(!region_find(&templates, hole) && region_find(&m->regions, hole));
    CHECK(rival_build(&body[3], &templates, NULL, clean) && body[3].body.at == hole);
    CHECK(regions_copy(&m->regions, &templates));
    CHECK(word_at(m, body[3].pointer) == hole && body[3].fall == hole + 0x1000);
    /* A larger replacement must skip the now too small hole, leaving
     * every other body at its prior address. */
    rival_free(&body[3]);
    CHECK(fill_sprites(c) && rival_build(&body[3], &templates, c, clean));
    CHECK(body[3].body.size > 0xf0000 && body[3].body.at > body[BODIES - 1].body.at);
    CHECK(!region_find(&templates, hole) && regions_copy(&m->regions, &templates));
    for (unsigned i = 0; i < BODIES; ++i) CHECK(word_at(m, body[i].pointer) == body[i].body.at);
    for (unsigned i = 0; i < BODIES; ++i) rival_free(&body[i]);
    CHECK(!templates.first);
    printf("%u independent bodies, %zu live bytes and two replacements\n", BODIES, bytes);
    machine_close(m);
    free(m);
    free(body);
    character_close(c);
    free(clean);
    return 0;
}

static int installed(void)
{
    char id[SOUL_ID], kept[ROSTER_PATH];
    Roster r;
    roster_open(&r, in("nowhere"));
    CHECK(!r.count && roster_find(&r, "ada") == -1);
    roster_close(&r);
    /* From outside into the folder as one file, and the same one again. */
    CHECK(roster_install(in("ada"), in("cast"), id, kept, error) && !strcmp(id, "ada") && !*kept);
    CHECK(roster_install(in("cast/ada.soul"), in("cast"), id, kept, error) && !*kept);
    CHECK(starter_write(in("cast"), "zoe", "Zoe", error) && starter_write(in("cast"), "bad", "Bad", error));
    /* Somebody's folder with the same id is kept, each time under a name of its own. */
    CHECK(starter_write(in("."), "zoe", "Zoe the second", error));
    CHECK(roster_install(in("zoe"), in("cast"), id, kept, error) && ends(kept, "cast-kept/zoe") && soul_list(kept, false, NULL, NULL));
    CHECK(soul_remove(in("cast/zoe.soul")) && starter_write(in("cast"), "zoe", "Zoe", error));
    CHECK(roster_install(in("zoe"), in("cast"), id, kept, error) && ends(kept, "cast-kept/zoe-2"));
    CHECK(soul_save(in("cast/bad/animations.json"), "{}", 2) && soul_save(in("junk.soul"), "junk", 4));
    CHECK(!roster_install(in("junk.soul"), in("cast"), id, kept, error) && *error);
    roster_open(&r, in("cast"));
    CHECK(r.count == 3 && r.ready == 2 && roster_find(&r, "ada") == 0 && roster_find(&r, "zoe") == 1 && roster_find(&r, "bad") == -1);
    CHECK(!strcmp(r.member[2].file.name, "Bad") && *r.member[2].file.error);
    CHECK(!strcmp(r.member[1].file.name, "Zoe the second"));
    const RosterMember *m = &r.member[0];
    CHECK(m->origin.fighter == -1 && roster_guarded(m) && !roster_older(&r));
    CHECK(m->guides == 2 && !strcmp(m->guide[0].title, "Spark") && !strcmp(m->guide[0].command, "Forward, forward, low punch"));
    CHECK(m->width > 20 && m->height > 90 && m->key == r.member[1].key);
    /* Deleted, but not lost. Also a damaged one. */
    CHECK(!roster_renew(m, NULL, in("cast"), kept, error) && *error);
    CHECK(roster_remove(m, in("cast"), kept, error) && ends(kept, "cast-kept/ada.soul") && character_there(kept));
    CHECK(roster_remove(&r.member[2], in("cast"), kept, error) && ends(kept, "cast-kept/bad"));
    roster_close(&r);
    roster_open(&r, in("cast"));
    CHECK(r.count == 1 && r.ready == 1);
    roster_close(&r);
    return 0;
}

/* A fighter of the Trilogy without its image: a package of that name with the
 * import's record in it. */
static int imported(void)
{
    char text[80], kept[ROSTER_PATH];
    SoulPackage p;
    Roster r;
    CHECK(extract_find("jax") >= 0 && extract_find("ada") == -1 && extract_revision(0) >= 2);
    CHECK(starter_write(in("mine"), "jax", "Jax", error) && soul_open(&p, in("mine/jax"), error));
    const uint64_t digest = soul_digest(&p, EXTRACT_RECORD);
    CHECK(digest && digest != soul_digest(&p, SOUL_MANIFEST));
    /* One file has the same number as the folder. */
    CHECK(soul_pack(&p, in("mine/jax.soul"), error));
    soul_close(&p);
    CHECK(soul_open(&p, in("mine/jax.soul"), error) && soul_digest(&p, EXTRACT_RECORD) == digest);
    soul_close(&p);
    CHECK(soul_remove(in("mine/jax.soul")));
    /* Without the record nobody knows whose work it is. */
    roster_open(&r, in("mine"));
    CHECK(r.ready == 1 && r.member[0].origin.fighter >= 0 && r.member[0].origin.changed && r.member[0].origin.older && !roster_older(&r));
    roster_close(&r);
    snprintf(text, sizeof text, "{\"digest\": \"%016" PRIx64 "\"}", digest);
    CHECK(soul_save(in("mine/jax/" EXTRACT_RECORD), text, strlen(text)));
    roster_open(&r, in("mine"));
    CHECK(!r.member[0].origin.changed && r.member[0].origin.older && roster_older(&r) == 1 && !roster_guarded(&r.member[0]));
    CHECK(soul_save(in("mine/jax/readme.txt"), "mine", 4));
    roster_close(&r);
    roster_open(&r, in("mine"));
    CHECK(r.member[0].origin.changed && !roster_older(&r));
    CHECK(soul_remove(in("mine/jax/readme.txt")) == false && !remove(in("mine/jax/readme.txt")));
    roster_close(&r);
    roster_open(&r, in("mine"));
    CHECK(!roster_guarded(&r.member[0]) && roster_remove(&r.member[0], in("mine"), kept, error) && !*kept);
    CHECK(!soul_list(in("mine-kept"), false, NULL, NULL));
    roster_close(&r);
    roster_open(&r, in("mine"));
    CHECK(!r.count);
    roster_close(&r);
    return 0;
}

static uint64_t digest_of(const char *path)
{
    SoulPackage p;
    if (!soul_open(&p, path, error)) return 0;
    const uint64_t digest = soul_digest(&p, NULL);
    soul_close(&p);
    return digest;
}

static bool holds(const char *path, const char *part)
{
    size_t size;
    char *text = (char *)soul_load(path, 1 << 20, &size);
    const bool there = text && strstr(text, part);
    free(text);
    return there;
}
static bool replace(const char *path, const char *part, const char *with)
{
    size_t size;
    char *text = (char *)soul_load(path, 1 << 20, &size), *at = text ? strstr(text, part) : NULL;
    char *out = at ? malloc(size + strlen(with) + 1) : NULL;
    const int n = out ? sprintf(out, "%.*s%s%s", (int)(at - text), text, with, at + strlen(part)) : 0;
    const bool good = n && soul_save(path, out, (size_t)n);
    free(text);
    free(out);
    return good;
}

/* A newer version of a package that somebody has changed: his files stay his,
 * all others are the new ones, and a definition of his gets new entries. */
static int merged(void)
{
    SoulPackage p;
    unsigned his = 0;
    CHECK(starter_write(in("merge"), "ada", "Ada", error) && starter_write(in("newer"), "ada", "Ada", error));
    CHECK(soul_open(&p, in("merge/ada"), error) && !merge_known(&p));
    CHECK(!merge_changes(&p, in("newer/ada"), &his, error) && *error);
    char *record = merge_record(&p, EXTRACT_RECORD, soul_digest(&p, EXTRACT_RECORD));
    soul_close(&p);
    CHECK(record && soul_save(in("merge/ada/" EXTRACT_RECORD), record, strlen(record)));
    free(record);
    /* The new version: another title of one move and another reach. */
    CHECK(replace(in("newer/ada/moves/spark.json"), "\"Spark\"", "\"Better Spark\""));
    CHECK(replace(in("newer/ada/character.json"), "{", "{\n  \"stance_rate\": 4, \"strikes\": {\"uppercut\": [60, -17, 50, 60]},"));
    CHECK(replace(in("newer/ada/soul.json"), "\"revision\": 1", "\"revision\": 7"));
    /* His: a name, how fast he runs, and a file. */
    CHECK(replace(in("merge/ada/soul.json"), "\"Ada\"", "\"Ada the 2nd\""));
    CHECK(replace(in("merge/ada/character.json"), "\"run_rate\": 3", "\"run_rate\": 9") && soul_save(in("merge/ada/readme.txt"), "mine", 4));
    CHECK(soul_open(&p, in("merge/ada"), error) && merge_known(&p) && merge_changes(&p, in("newer/ada"), &his, error) && his == 3);
    CHECK(holds(in("newer/ada/moves/spark.json"), "Better Spark") && holds(in("newer/ada/readme.txt"), "mine"));
    CHECK(holds(in("newer/ada/character.json"), "\"run_rate\": 9") && holds(in("newer/ada/character.json"), "\"uppercut\": [60, -17"));
    CHECK(holds(in("newer/ada/soul.json"), "Ada the 2nd") && holds(in("newer/ada/soul.json"), "\"revision\": 7"));
    /* The same again changes nothing, and what can't be read is no result. */
    CHECK(merge_changes(&p, in("newer/ada"), &his, error) && his == 1);
    soul_close(&p);
    CHECK(replace(in("merge/ada/character.json"), "\"run_rate\": 9", "\"run_rate\": 900") && soul_open(&p, in("merge/ada"), error));
    CHECK(!merge_changes(&p, in("newer/ada"), &his, error) && *error);
    soul_close(&p);
    CHECK(soul_remove(in("merge/ada")) && soul_remove(in("newer/ada")));
    return 0;
}

/* A text without a space gets a comma, a new line and two spaces for every entry, so it grows by more
 * than both had. Once the new version brings them, and once his old one, for something that he names. */
static int merged_compact(void)
{
    enum { EXTRA = 40 };
    SoulPackage p;
    unsigned his = 0;
    char text[EXTRA * 24 + 80];
    CHECK(starter_write(in("merge"), "ada", "Ada", error) && starter_write(in("newer"), "ada", "Ada", error));
    CHECK(soul_open(&p, in("merge/ada"), error));
    char *record = merge_record(&p, EXTRACT_RECORD, soul_digest(&p, EXTRACT_RECORD));
    soul_close(&p);
    CHECK(record && soul_save(in("merge/ada/" EXTRACT_RECORD), record, strlen(record)));
    free(record);
    size_t n = (size_t)sprintf(text, "{");
    for (int i = 0; i < EXTRA; ++i) n += (size_t)sprintf(text + n, "%s\"n%d\":{\"game\":%d}", i ? "," : "", i, 100 + i);
    sprintf(text + n, "}");
    CHECK(soul_save(in("newer/ada/sounds.json"), text, strlen(text)));
    static const char own[] = "{\"spark\":{\"wave\":\"sounds/spark.wav\"},\"burst\":{\"wave\":\"sounds/burst.wav\"}}";
    CHECK(soul_save(in("merge/ada/sounds.json"), own, sizeof own - 1));
    CHECK(soul_open(&p, in("merge/ada"), error));
    const uint64_t old = digest_of(in("merge/ada"));
    CHECK(merge_changes(&p, in("newer/ada"), &his, error) && his == 1);
    CHECK(holds(in("newer/ada/sounds.json"), "sounds/burst.wav"));
    CHECK(holds(in("newer/ada/sounds.json"), "},\n  \"n0\":{\"game\":100},\n  \"n1\"") && holds(in("newer/ada/sounds.json"), "\"n39\":{\"game\":139}\n}\n"));
    soul_close(&p);

    /* His move names forty sounds that the new version has no more. */
    CHECK(soul_remove(in("newer/ada")) && starter_write(in("newer"), "ada", "Ada", error));
    char whole[sizeof text + sizeof own], steps[EXTRA * 40 + 40];
    sprintf(whole, "%.*s,%s", (int)sizeof own - 2, own, text + 1);
    CHECK(soul_save(in("merge/ada/sounds.json"), whole, strlen(whole)));
    CHECK(soul_open(&p, in("merge/ada"), error)); /* the old version had them, so this file is no change of his */
    record = merge_record(&p, EXTRACT_RECORD, soul_digest(&p, EXTRACT_RECORD));
    soul_close(&p);
    CHECK(record && soul_save(in("merge/ada/" EXTRACT_RECORD), record, strlen(record)));
    free(record);
    n = (size_t)sprintf(steps, "\"program\": [");
    for (int i = 0; i < EXTRA; ++i) n += (size_t)sprintf(steps + n, "{\"do\":\"sound\",\"sound\":\"n%d\"},", i);
    CHECK(replace(in("merge/ada/moves/spark.json"), "\"program\": [", steps));
    CHECK(soul_save(in("newer/ada/sounds.json"), own, sizeof own - 1));
    CHECK(soul_open(&p, in("merge/ada"), error) && merge_changes(&p, in("newer/ada"), &his, error) && his == 1);
    CHECK(holds(in("newer/ada/sounds.json"), "\"n0\":{\"game\":100},\n  \"n1\"") && holds(in("newer/ada/sounds.json"), "\"n39\":{\"game\":139}\n}\n"));

    /* A file that can't be written is no update, and the old one is as it was. */
    CHECK(digest_of(in("merge/ada")) != old);
    const uint64_t before = digest_of(in("merge/ada"));
    CHECK(soul_remove(in("newer/ada")) && starter_write(in("newer"), "ada", "Ada", error));
    CHECK(!remove(in("newer/ada/moves/spark.json")) && soul_folder(in("newer/ada/moves/spark.json")));
    *error = 0;
    CHECK(!merge_changes(&p, in("newer/ada"), &his, error) && *error && digest_of(in("merge/ada")) == before);
    soul_close(&p);
    CHECK(soul_remove(in("merge/ada")) && soul_remove(in("newer/ada")));
    return 0;
}

/* An exchange that fails leaves everything as it was, wherever it fails: his
 * package under another name, and somebody else's where the new one goes. */
static int exchanged(void)
{
    char kept[ROSTER_PATH], id[SOUL_ID];
    Roster r;
    CHECK(starter_write(in("swap"), "ada", "Ada", error) && starter_write(in("."), "new", "New", error));
    CHECK(soul_rename(in("swap/ada"), in("swap/his")) && starter_write(in("swap"), "ada", "Another", error));
    CHECK(soul_save(in("swap/ada/animations.json"), "{}", 2)); /* the list takes his */
    const uint64_t his = digest_of(in("swap/his")), others = digest_of(in("swap/ada")), new = digest_of(in("new"));
    CHECK(his && others && new && his != others && new != his);
    for (int blocked = 1; blocked >= 0; --blocked)
        for (int guarded = 0; guarded < 2; ++guarded) {
            /* A file where the folder for kept ones has to be, or nothing to put there. */
            if (blocked) CHECK(soul_save(in("swap-kept"), "x", 1));
            CHECK(!roster_exchange(in(blocked ? "new" : "nothing"), in("swap/ada"), in("swap/his"), guarded, in("swap"), kept, error));
            CHECK(*error && !*kept);
            CHECK(digest_of(in("swap/his")) == his && digest_of(in("swap/ada")) == others && digest_of(in("new")) == new);
            CHECK(!digest_of(in("swap/.old-his")) && !digest_of(in("swap-kept/his")) && !digest_of(in("swap-kept/ada")));
            CHECK(!blocked || !remove(in("swap-kept")));
            roster_open(&r, in("swap"));
            CHECK(r.count == 2 && r.ready == 1 && !roster_find(&r, "ada") && !strcmp(r.member[0].file.name, "Ada"));
            roster_close(&r);
        }
    /* The same one again, from outside, while nothing can be kept. */
    CHECK(soul_folder(in("again")) && soul_rename(in("swap/his"), in("again/his")));
    CHECK(soul_save(in("again/ada.soul"), "junk", 4) && soul_save(in("again-kept"), "x", 1));
    CHECK(!roster_install(in("again/his"), in("again"), id, kept, error) && digest_of(in("again/his")) == his);
    CHECK(!digest_of(in("again/.ada-new.soul")) && !remove(in("again-kept")));
    CHECK(roster_install(in("again/his"), in("again"), id, kept, error) && ends(kept, "again-kept/ada.soul"));
    CHECK(digest_of(in("again/ada.soul")) == his && !digest_of(in("again/his")));
    /* And one that works, with both kept. */
    CHECK(roster_exchange(in("new"), in("swap/ada"), in("again/ada.soul"), true, in("swap"), kept, error) && ends(kept, "swap-kept/ada.soul"));
    CHECK(digest_of(kept) == his && digest_of(in("swap-kept/ada")) == others && digest_of(in("swap/ada")) == new && !digest_of(in("new")));
    return 0;
}

/* What an earlier run left. */
static void clear(void)
{
    static const char *const packages[] = {"ada", "zoe", "cast/zoe", "cast/zoe.soul", "cast/bad", "cast/ada.soul", "cast-kept/zoe", "cast-kept/zoe-2",
                                           "cast-kept/bad", "cast-kept/ada.soul", "mine/jax", "mine/jax.soul", "new", "swap/his", "swap/.old-his", "swap/ada", "swap-kept/ada", "swap-kept/his",
                                           "swap-kept/ada.soul", "again/his", "again/ada.soul", "again-kept/ada.soul"};
    for (size_t i = 0; i < sizeof packages / sizeof *packages; ++i) soul_remove(in(packages[i]));
    remove(in("swap-kept")); /* a file, if one is left */
    remove(in("again-kept"));
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    snprintf(root, sizeof root, "%s", argv[1]);
    clear();
    if (!soul_folder(root) || starter() || refusals() || poses() || rival() || vocabulary() || installed() || imported() || merged() || merged_compact() || exchanged()) return 1;
    clear();
    puts("Characters: the starter, 14 refusals, made poses, a rival, more of the vocabulary, the installed ones and exchanges that fail");
    return 0;
}
