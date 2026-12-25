/* The SOUL package library on made-up files. The argument is a folder that
 * the test may use. */
#include <byward/deflate.h>
#include <byward/soul.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(what) \
    do { \
        if (!(what)) { \
            fprintf(stderr, "soul.c:%d: %s\n", __LINE__, #what); \
            ++failures; \
        } \
    } while (0)

static uint32_t dice = 12345;
static uint32_t roll(void)
{
    dice ^= dice << 13;
    dice ^= dice >> 17;
    return dice ^= dice << 5;
}

static JsonFile parse(const char *text)
{
    return json_read(text, strlen(text));
}

static void test_json(void)
{
    JsonFile f = parse("{\"a\": [1, -2.5e2, true, null],\n \"b\": {\"c\": \"x\\n\\u00e9\\ud83d\\ude00\"}}");
    CHECK(f.root && f.root->count == 2);
    const Json *a = json_get(f.root, "a");
    CHECK(a && a->count == 4 && json_at(a, 1)->number == -250 && json_at(a, 2)->kind == JSON_BOOL && json_at(a, 3)->kind == JSON_NULL && !json_at(a, 4));
    CHECK(!strcmp(json_text(json_get(f.root, "b"), "c", ""), "x\n\xc3\xa9\xf0\x9f\x98\x80") && json_get(f.root, "b")->line == 2);
    json_free(&f);
    static const char *const wrong[] = {"", "{", "{\"a\":1,}", "[1 2]", "{\"a\":1,\"a\":2}", "01", "1.", "\"\\q\"", "\"\x01\"", "[1]x", "nul", "\"\\ud800\"", "-", "{a:1}", "1e999"};
    for (size_t i = 0; i < sizeof wrong / sizeof *wrong; ++i) {
        f = parse(wrong[i]);
        CHECK(!f.root && *f.error);
        json_free(&f);
    }
    char deep[2000];
    memset(deep, '[', sizeof deep);
    f = json_read(deep, sizeof deep);
    CHECK(!f.root);
    json_free(&f);
    f = parse("[1,\n2,\n?]");
    CHECK(strstr(f.error, "line 3"));
    json_free(&f);

    /* A name that appears twice is found in a large object too. */
    enum { MANY = 20000 };
    char *large = malloc(MANY * 16 + 32);
    for (int twice = 0; twice < 2; ++twice) {
        size_t n = 0;
        large[n++] = '{';
        for (int i = 0; i < MANY; ++i) n += (size_t)snprintf(large + n, 16, "\"%d\":%d,", i, i);
        n += (size_t)snprintf(large + n, 32, "\"%s\":0}", twice ? "777" : "last");
        f = json_read(large, n);
        CHECK(twice ? strstr(f.error, "twice") != NULL : f.root && f.root->count == MANY + 1 && json_get(f.root, "19999")->number == 19999);
        json_free(&f);
    }
    free(large);

    char quoted[64];
    static const char odd[] = "a\"\\\n\x7f\xc3\xa9\xf0\x9f\x98\x80";
    CHECK(json_quote(quoted, sizeof quoted, odd) == strlen(quoted));
    f = json_read(quoted, strlen(quoted));
    CHECK(f.root && !strcmp(f.root->text, odd));
    json_free(&f);
    CHECK(json_quote(quoted, sizeof quoted, "\xff\xc3(\xed\xa0\x80") == 8 && !strcmp(quoted, "\"?" "?(" "???\""));
    CHECK(json_quote(quoted, 3, "abc") == 5 && !*quoted && json_quote(NULL, 0, "abc") == 5);
}

static void test_deflate(void)
{
    enum { MOST = 70000 };
    uint8_t *in = malloc(MOST), *back = malloc(MOST);
    static const size_t sizes[] = {0, 1, 2, 3, 100, 259, MOST};
    CHECK(crc32_bytes(0, (const uint8_t *)"123456789", 9) == 0xcbf43926u);
    for (size_t k = 0; k < sizeof sizes / sizeof *sizes; ++k)
        for (unsigned variety = 1; variety <= 256; variety *= 16) {
            size_t packed;
            for (size_t i = 0; i < sizes[k]; ++i) in[i] = (uint8_t)(roll() % variety + (i / 700 & 3));
            uint8_t *small = deflate_bytes(in, sizes[k], &packed);
            CHECK(small && inflate_bytes(small, packed, back, MOST) == sizes[k] && !memcmp(in, back, sizes[k]));
            if (sizes[k] == MOST) CHECK(!inflate_bytes(small, packed, back, MOST - 1));
            free(small);
        }
    free(in);
    free(back);
}

static void test_media(void)
{
    char error[SOUL_REASON];
    uint8_t dots[12] = {0, 1, 2, 2, 1, 0, 0, 0, 1, 1, 2, 2}, wide[2 * 2 * 4] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    SoulPicture p = {.width = 4, .height = 3, .colors = 3, .pixels = dots, .palette = {{0, 0, 0, 0}, {255, 8, 16, 255}, {1, 2, 3, 128}}}, q;
    size_t size;
    uint8_t *file = soul_png_write(&p, &size);
    CHECK(soul_png_read(file, size, &q, error) && q.width == 4 && q.height == 3 && q.colors == 3 && !memcmp(q.pixels, dots, 12) && !memcmp(q.palette, p.palette, 12));
    free(q.pixels);
    for (size_t i = 0; i < size; ++i) { /* one wrong byte is always noticed, or harmless */
        file[i] ^= 0x55;
        soul_png_read(file, size, &q, error);
        free(q.pixels);
        file[i] ^= 0x55;
        soul_png_read(file, i, &q, error);
        free(q.pixels);
    }
    free(file);
    p = (SoulPicture){.width = 2, .height = 2, .pixels = wide};
    file = soul_png_write(&p, &size);
    CHECK(soul_png_read(file, size, &q, error) && !q.colors && !memcmp(q.pixels, wide, sizeof wide));
    free(q.pixels);
    free(file);
    /* Two colors at one bit, with every line predicted from the one above. */
    static const uint8_t bits[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    uint8_t made[200], body[64], *at = made + 8;
    static const uint8_t head[13] = {0, 0, 0, 10, 0, 0, 0, 2, 1, 3, 0, 0, 0}, colors[6] = {9, 9, 9, 7, 7, 7};
    static const uint8_t lines[6] = {0, 0xa0, 0x40, 2, 0x01, 0x01};
    size_t packed;
    uint8_t *small = deflate_bytes(lines, sizeof lines, &packed);
    memcpy(made, bits, 8);
    body[0] = 0x78;
    body[1] = 1;
    memcpy(body + 2, small, packed);
    memset(body + 2 + packed, 0, 4);
    const struct {
        const char *name;
        const uint8_t *data;
        size_t size;
    } chunk[] = {{"IHDR", head, 13}, {"PLTE", colors, 6}, {"IDAT", body, packed + 6}, {"IEND", head, 0}};
    for (int i = 0; i < 4; ++i) {
        const uint32_t n = (uint32_t)chunk[i].size;
        memcpy(at, (uint8_t[4]){0, 0, 0, (uint8_t)n}, 4);
        memcpy(at + 4, chunk[i].name, 4);
        memcpy(at + 8, chunk[i].data, n);
        const uint32_t crc = crc32_bytes(0, at + 4, n + 4);
        memcpy(at + 8 + n, (uint8_t[4]){(uint8_t)(crc >> 24), (uint8_t)(crc >> 16), (uint8_t)(crc >> 8), (uint8_t)crc}, 4);
        at += 12 + n;
    }
    CHECK(soul_png_read(made, (size_t)(at - made), &q, error) && q.colors == 2 && q.width == 10);
    CHECK(q.pixels && q.pixels[0] == 1 && q.pixels[1] == 0 && q.pixels[2] == 1 && q.pixels[9] == 1 && q.pixels[10] == 1 && q.pixels[17] == 1 && q.pixels[19] == 1);
    free(q.pixels);
    free(small);

    int16_t samples[5] = {0, 32767, -32768, 5, -5};
    SoulSound s = {.rate = 11025, .count = 5, .samples = samples, .loop = 1, .loop_end = 4}, t;
    file = soul_wav_write(&s, &size);
    CHECK(soul_wav_read(file, size, &t, error) && t.rate == 11025 && t.count == 5 && !memcmp(t.samples, samples, sizeof samples) && t.loop == 1 && t.loop_end == 4);
    free(t.samples);
    for (size_t i = 0; i < size; ++i) {
        file[i] ^= 0xff;
        soul_wav_read(file, size, &t, error);
        free(t.samples);
        file[i] ^= 0xff;
        soul_wav_read(file, i, &t, error);
        free(t.samples);
    }
    free(file);
}

static char root[600];
static const char *in(const char *name)
{
    static char path[4][800];
    static int turn;
    turn = (turn + 1) % 4;
    snprintf(path[turn], sizeof path[turn], "%s/%s", root, name);
    return path[turn];
}
static void put(const char *name, const char *text)
{
    CHECK(soul_save(in(name), text, strlen(text)));
}
#define MANIFEST(id, name) "{\"soul\": 1, \"id\": \"" id "\", \"name\": \"" name "\", \"game\": \"example\"}"

static void test_packages(void)
{
    char error[SOUL_REASON];
    SoulPackage p, q;
    size_t size, whole;
    soul_remove(in("one"));
    soul_remove(in("two"));
    soul_remove(in("bad"));
    CHECK(soul_folder(in("one/sprites/walk")) && soul_folder(in("two")) && soul_folder(in("bad")));
    put("one/soul.json", MANIFEST("one", "The One"));
    put("one/sprites/walk/0.png", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    put("one/empty.json", "");
    put("one/.hidden", "left behind");
    put("two/soul.json", MANIFEST("two", "Another"));
    put("bad/soul.json", "{\"soul\": 9, \"id\": \"bad\"}");
    CHECK(soul_open(&p, in("one"), error));
    CHECK(!strcmp(p.id, "one") && !strcmp(p.name, "The One") && !strcmp(p.game, "example") && p.revision == 1 && soul_count(&p) == 3);
    CHECK(!strcmp(soul_name(&p, 0), "empty.json") && !soul_name(&p, 3));
    CHECK(!soul_read(&p, "../one/soul.json", &size, error) && *error);
    CHECK(soul_pack(&p, in("one.soul"), error) && soul_pack(&p, in("again.soul"), error));
    soul_close(&p);
    CHECK(soul_open(&q, in("one.soul"), error));
    uint8_t *data = soul_read(&q, "sprites/walk/0.png", &size, error);
    CHECK(data && size == 44 && data[43] == 'a' && !data[44]);
    free(data);
    data = soul_read(&q, "empty.json", &size, error);
    CHECK(data && !size);
    free(data);
    soul_close(&q);
    unsigned count;
    SoulEntry *list = soul_scan(root, &count);
    CHECK(count == 5); /* again.soul, bad, one, one.soul, two */
    unsigned good = 0;
    for (unsigned i = 0; i < count; ++i) {
        good += !*list[i].error;
        if (!*list[i].error && !strcmp(list[i].id, "one")) CHECK(strstr(list[i].path, "/one") || strstr(list[i].path, "/again.soul"));
    }
    CHECK(good == 2);
    free(list);
    /* Damaged and hostile files: refused or read, never a crash. */
    uint8_t *zip = soul_load(in("one.soul"), 1 << 20, &whole), *copy = malloc(whole);
    CHECK(zip != NULL);
    for (int i = 0; zip && i < 3000; ++i) {
        memcpy(copy, zip, whole);
        for (unsigned k = roll() % 3 + 1; k; --k) copy[roll() % whole] = (uint8_t)roll();
        const size_t cut = i % 5 ? whole : roll() % whole;
        soul_save(in("again.soul"), copy, cut);
        if (soul_open(&q, in("again.soul"), error)) {
            for (unsigned k = 0; k < soul_count(&q); ++k) free(soul_read(&q, soul_name(&q, k), &size, error));
            soul_close(&q);
        } else
            CHECK(*error);
    }
    for (size_t i = 0; zip && i + 8 < whole; ++i) /* a name that leads out, everywhere it stands */
        if (!memcmp(zip + i, "sprites/", 8)) memcpy(zip + i, "../../x/", 8);
    CHECK(soul_save(in("again.soul"), zip, whole) && !soul_open(&q, in("again.soul"), error) && strstr(error, "names use"));
    free(zip);
    free(copy);
    CHECK(!soul_remove(root)); /* not a package */
    CHECK(soul_remove(in("one")) && !soul_open(&q, in("one"), error));
}

static int find(void *context, int sort, const char *name)
{
    (void)context;
    return sort == 3 && !strcmp(name, "punch") ? 7 : SOUL_NONE;
}

static void test_bind(void)
{
    static const SoulField place[] = {{.name = "x", .place = 0, .needed = 1, .least = -10, .most = 10, .scale = 100}, {.name = "y", .place = 1, .most = 5, .other = 3}};
    static const SoulForm point = {"at", place, 2};
    static const SoulField wait[] = {{.name = "steps", .needed = 1, .least = 1, .most = 60}};
    static const SoulField play[] = {{.name = "animation", .kind = SOUL_NAMED, .sort = 3, .needed = 1}, {.name = "at", .kind = SOUL_PART, .place = 1, .part = &point},
        {.name = "then", .kind = SOUL_STEPS, .place = 2}, {.name = "how", .kind = SOUL_CHOICE, .place = 3, .words = "once twice"},
        {.name = "loud", .kind = SOUL_FLAG, .place = 4, .other = 1}, {.name = "list", .kind = SOUL_MANY, .place = 5, .count = 3, .least = 0, .most = 9},
        {.name = "points", .kind = SOUL_PARTS, .place = 8, .part = &point}, {.name = "speeds", .kind = SOUL_LIST, .place = 9, .most = 99, .scale = 2},
        {.name = "color", .kind = SOUL_COLOR, .place = 10}};
    static const SoulForm steps[] = {{"wait", wait, 1}, {"play", play, 9}};
    static const char text[] = "[{\"do\": \"play\", \"animation\": \"punch\", \"at\": {\"x\": 1.25}, \"then\": [{\"do\": \"wait\", \"steps\": 4}], \"how\": \"twice\", \"list\": [1, 2, 3], \"points\": [{\"x\": 1}, {\"x\": 2, \"y\": 1}], \"color\": \"#010203\", \"note\": \"mine\"},\n"
                               " {\"do\": \"wait\", \"steps\": 9},\n {\"do\": \"play\", \"animation\": \"punch\", \"speeds\": [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33.5]}]";
    SoulBook book = {.steps = steps, .steps_count = 2, .find = find, .file = "move.json"};
    JsonFile f = parse(text);
    const int at = soul_steps(&book, f.root);
    CHECK(at >= 0 && !*book.error);
    if (at >= 0) {
        const SoulStep *s = book.step + at;
        CHECK(s[0].form == 1 && s[0].v[0] == 7 && s[0].v[3] == 1 && s[0].v[4] == 1 && s[0].v[5] == 1 && s[0].v[7] == 3);
        CHECK(s[1].form == 0 && s[1].v[0] == 9 && s[3].form == SOUL_NONE);
        CHECK(s[0].v[10] == 0x010203 && s[0].v[9] == SOUL_NONE && book.step[s[0].v[8] + 1].v[0] == 200 && book.step[s[0].v[8] + 2].form == SOUL_NONE);
        CHECK(soul_list_count(book.step, s[2].v[9]) == 34 && soul_list_at(book.step, s[2].v[9], 30) == 60 && soul_list_at(book.step, s[2].v[9], 33) == 67);
        CHECK(book.step[s[0].v[1]].v[0] == 125 && book.step[s[0].v[1]].v[1] == 3 && book.step[s[0].v[2]].v[0] == 4);
    }
    json_free(&f);
    static const char *const wrong[] = {"{}", "[{}]", "[{\"do\": \"jump\"}]", "[{\"do\": \"wait\"}]", "[{\"do\": \"wait\", \"steps\": 1.5}]", "[{\"do\": \"wait\", \"steps\": 61}]",
        "[{\"do\": \"wait\", \"steps\": \"4\"}]", "[{\"do\": \"wait\", \"steps\": 4, \"step\": 1}]", "[{\"do\": \"play\", \"animation\": \"kick\"}]",
        "[{\"do\": \"play\", \"animation\": \"punch\", \"how\": \"thrice\"}]", "[{\"do\": \"play\", \"animation\": \"punch\", \"at\": {\"y\": 1}}]",
        "[{\"do\": \"play\", \"animation\": \"punch\", \"list\": [1, 2]}]", "[{\"do\": \"play\", \"animation\": \"punch\", \"then\": [{\"do\": \"wait\"}]}]"};
    for (size_t i = 0; i < sizeof wrong / sizeof *wrong; ++i) {
        *book.error = 0;
        f = parse(wrong[i]);
        CHECK(f.root && soul_steps(&book, f.root) == SOUL_NONE && strstr(book.error, "move.json, line 1: "));
        json_free(&f);
    }
    free(book.step);
    CHECK(soul_color("#10fFa0") == 0x10ffa0 && soul_color("10ffa0") < 0 && soul_color("#10ffg0") < 0);
}

int main(int argc, char **argv)
{
    if (argc != 2) return 2;
    snprintf(root, sizeof root, "%s", argv[1]);
    CHECK(soul_folder(root));
    test_json();
    test_deflate();
    test_media();
    test_packages();
    test_bind();
    if (!failures) puts("SOUL packages: all good");
    return failures != 0;
}
