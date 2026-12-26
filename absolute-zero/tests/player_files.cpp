/* Use the exact editor import/export path, also from the generator check. */
#include "player_yaml.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <initializer_list>

static char yaml[PLAYER_FILE], again[PLAYER_FILE], message[PLAYER_ERROR];
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "%d %s - %s\n", __LINE__, #x, message); return 1; } } while (0)
int main(int argc, char **argv)
{
    std::unique_ptr<PlayerSheet, decltype(&sheet_delete)> sheet(sheet_new(), sheet_delete);
    auto s = sheet.get();
    CHECK(s);
    for (int p = 0; p < PLAYER_PRESETS; ++p) {
        sheet_preset(s, p);
        CHECK(sheet_export(s, yaml, message));
        CHECK(sheet_import(s, yaml, std::strlen(yaml), message));
        CHECK(sheet_export(s, again, message) && !std::strcmp(yaml, again));
        if (argc == 2 && argv[1][0] == '0' + p && !argv[1][1]) {
            std::fputs(yaml, stdout);
            return 0;
        }
    }
    if (argc == 2) {
        FILE *f = std::fopen(argv[1], "rb");
        CHECK(f);
        const size_t n = std::fread(yaml, 1, sizeof yaml, f);
        CHECK(!std::ferror(f) && std::fgetc(f) == EOF && !std::fclose(f));
        CHECK(sheet_import(s, yaml, n, message) && sheet_export(s, again, message));
        std::fputs(again, stdout);
        return 0;
    }
    CHECK(!sheet_set(s, Y_NAME, "Archipelago", message));
    CHECK(!sheet_set(s, Y_NAME, "a field much too long", message));
    CHECK(sheet_set(s, Y_NAME, "Player{number}", message));
    CHECK(!sheet_set(s, Y_NAME, "Player{bad}", message));
    CHECK(sheet_set(s, Y_NAME, "Ice: #1", message));
    CHECK(sheet_set(s, Y_REQUIRED, "random-range-low-2-7", message));
    CHECK(!sheet_set(s, Y_REQUIRED, "random-range-2-10", message));
    CHECK(!sheet_set(s, Y_POOL, "{Potion: '2'}", message));
    CHECK(!sheet_set(s, Y_DIFFICULTY, "{hard: 0}", message));
    CHECK(!sheet_set(s, Y_REQUIRED, "10", message));
    CHECK(!sheet_set(s, Y_LOCAL, "[Mistake]", message));
    CHECK(!sheet_set(s, Y_LINKS, "[{}]", message));
    CHECK(!sheet_set(s, Y_LINKS, "[{name: Team, item_pool: [Keys], replacement_item: []}]", message));
    CHECK(!sheet_set(s, Y_LINKS, "[{name: Team, item_pool: [Keys], replacement_item: Keys}]", message));
    CHECK(!sheet_set(s, Y_PLANDO, "[{item: NotARealItem, location: Temple elevator}]", message));
    CHECK(!sheet_set(s, Y_PLANDO, "[{item: Potion, location: Somewhere}]", message));
    CHECK(!sheet_set(s, Y_PLANDO, "[{item: Potion, location: Temple elevator, from_pool: 1}]", message));
    CHECK(sheet_set(s, Y_POOL, "{Potion: 1}", message));
    CHECK(sheet_set(s, Y_LOC_HINTS, "[Temple elevator]", message));
    CHECK(sheet_set(s, Y_DIFFICULTY, "{easy: 1, hard: 2}", message));
    CHECK(sheet_export(s, again, message));
    for (const char *bad : {"x: &a [*a]", "x: !tag foo", "x: 1\nx: 2", "x: 1\n---\ny: 2", "name: Missing"}) {
        CHECK(!sheet_import(s, bad, std::strlen(bad), message));
        CHECK(sheet_export(s, yaml, message) && !std::strcmp(yaml, again));
    }
    CHECK(sheet_import(s, yaml, std::strlen(yaml), message));
    CHECK(!std::strcmp(sheet_value(s, Y_NAME), "Ice: #1"));
    for (int i = Y_GOAL; i < Y_LOCAL; ++i) {
        sheet_step(s, i, 1);
        CHECK(sheet_export(s, yaml, message));
    }
    return 0;
}
