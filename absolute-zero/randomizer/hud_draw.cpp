// What a run shows beside its stage: a column on either side of the original
// picture. Where the picture is wider than that, they lie over it.
#include "draw.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr Color ICE = 0x00dff6ff, TEXT = 0xe8f3faff, MUTED = 0x8aa5baff;
constexpr Color GOLD = 0xffd73cff, GREEN = 0x78ff8cff, RED = 0xeb463cff;
constexpr float LEFT = 12, RIGHT = 1132, WIDTH = 136;

// The game's picture on the canvas.
struct Area {
    float left, top, right, bottom;
};

Area picture_area(const Canvas &c, const Shape &p)
{
    const Point w = c.window();
    const float unit = std::max(1280 / w.x, 720 / w.y);
    const float x = p.width * unit / 2, y = p.height * unit / 2;
    return {640 - x, 360 - y, 640 + x, 360 + y};
}

Color fade(Color c, float alpha)
{
    return (c & 0xffffff00u) | Color(float(c & 255) * std::clamp(alpha, 0.f, 1.f) + .5f);
}

void heading(Canvas &c, float x, float y, const char *text)
{
    c.text({x, y}, 16, ICE, text, 0, 1.5f, true);
    c.box({x, y + 23}, {x + WIDTH, y + 24}, 0, 0x8aa5ba50);
}

// Names are longer than the column. Break them at a space.
float words(Canvas &c, float x, float y, Color tint, std::string s)
{
    while (!s.empty()) {
        size_t cut = s.size();
        while (c.measure(s.substr(0, cut).c_str(), 16) > WIDTH) {
            const size_t space = cut ? s.rfind(' ', cut - 1) : std::string::npos;
            if (space == std::string::npos || !space) break;
            cut = space;
        }
        c.text({x, y}, 16, tint, s.substr(0, cut).c_str());
        y += 19;
        s = cut < s.size() ? s.substr(cut + 1) : "";
    }
    return y;
}

void items(Canvas &c, const RunPicture &p, float top)
{
    char title[16];
    std::snprintf(title, sizeof title, p.page ? "BOX %u" : "KEYS", p.page);
    float y = top;
    heading(c, LEFT, y, title);
    // A dot for each page: the keys first, then the boxes.
    for (unsigned i = 0; i <= BOXES; ++i) {
        const Point at{LEFT + WIDTH - 6 - 13 * float(BOXES - i), y + 11};
        if (i == p.page) c.disc(at, 4.5f, ICE);
        else if (p.filled[i]) c.disc(at, 3.5f, 0x8aa5baff);
        else c.disc(at, 2, 0x8aa5ba60);
    }
    y += 32;
    bool any = false;
    // The same thing several times is one line.
    for (unsigned i = 0; p.page && i < SLOTS; ++i) {
        const std::string name = p.items[i];
        unsigned count = 0;
        bool before = false;
        for (unsigned j = 0; j < SLOTS; ++j) {
            count += name == p.items[j];
            before |= j < i && name == p.items[j];
        }
        if (name.empty() || before) continue;
        y = words(c, LEFT, y, TEXT, count > 1 ? name + " x" + std::to_string(count) : name) + 4;
        any = true;
    }
    for (unsigned i = 0; !p.page && i < p.key_count; ++i) {
        y = words(c, LEFT, y, GREEN, p.keys[i]) + 4;
        any = true;
    }
    if (!any) c.text({LEFT, y}, 16, MUTED, "Empty");

    if (p.finds_powers) heading(c, LEFT, 520, "POWERS");
    for (unsigned i = 0; p.finds_powers && i < POWERS; ++i) {
        const float x = LEFT + 15.2f * float(i);
        c.box({x, 554}, {x + 12, 566}, 2, i < p.powers ? ICE : 0x8aa5ba40);
    }
    heading(c, LEFT, 590, "FASTER ICE");
    for (unsigned i = 0; i < SPARKS; ++i) {
        const float x = LEFT + 46 * float(i);
        c.box({x, 624}, {x + 42, 632}, 2, i < p.sparks ? ICE : 0x8aa5ba40);
    }
}

void minimap(Canvas &c, const RunPicture &p, float top)
{
    // 48 cells each way around the player, as far as the map goes.
    constexpr int SIDE = 48;
    constexpr float CELL = WIDTH / float(SIDE);
    static const Color colors[] = {0, 0x1e1a5ad8, 0x14462cd8, 0x96c3f0ff};
    const StageMap &m = *p.map;
    const Mark &me = p.marks[p.mark_count - 1];
    auto start = [](float at, int size) {
        return size <= SIDE ? -float(SIDE - size) / 2 : std::clamp(at - SIDE / 2.f, 0.f, float(size - SIDE));
    };
    const float left = start(me.column, m.width), up = start(me.row, m.height);
    c.box({RIGHT - 3, top - 3}, {RIGHT + WIDTH + 3, top + WIDTH + 3}, 4, 0x02060ec0);
    c.outline({RIGHT - 3, top - 3}, {RIGHT + WIDTH + 3, top + WIDTH + 3}, 4, 0xc4963ccc, 1.5f);
    c.clip({RIGHT, top}, {RIGHT + WIDTH, top + WIDTH});
    for (int y = std::max(0, int(up)); y < m.height && float(y) < up + SIDE; ++y) {
        const uint8_t *row = m.cells + y * m.width;
        const int end = std::min(m.width, int(std::ceil(left)) + SIDE + 1);
        // Runs of one kind are a single box.
        for (int x = std::max(0, int(left)); x < end;) {
            int to = x + 1;
            while (to < end && row[to] == row[x]) ++to;
            const Color color = row[x] == MAP_DOOR ? 0xff8c28ff : row[x] < 4 ? colors[row[x]] : 0;
            const float a = RIGHT + (float(x) - left) * CELL, b = top + (float(y) - up) * CELL;
            if (color) c.box({a, b}, {a + float(to - x) * CELL, b + CELL}, 0, color);
            x = to;
        }
    }
    for (unsigned i = 0; i < p.mark_count; ++i) {
        static const Color tints[] = {GOLD, GREEN, RED, 0xffffffff};
        const Mark &k = p.marks[i];
        const Point at{RIGHT + (k.column + .5f - left) * CELL, top + (k.row + .5f - up) * CELL};
        c.disc(at, k.kind == MARK_PLAYER ? 4.f : 3.4f, 0x000000b0);
        c.disc(at, k.kind == MARK_PLAYER ? 3.f : 2.4f, tints[k.kind]);
    }
    c.unclip();
}

// In the lower right corner of the game's picture, as large as its own pixels.
void toasty(Canvas &c, const RunPicture &p, const Area &game)
{
    const float unit = (game.bottom - game.top) / 240;
    const float x = game.right - unit * float(TOASTY_WIDTH - p.toasty_away), y = game.bottom - unit * TOASTY_HEIGHT;
    c.load(TOASTY, 1, p.toasty, 128, 128, TOASTY_WIDTH, TOASTY_HEIGHT);
    c.clip({game.left, game.top}, {game.right, game.bottom});
    c.sprite(TOASTY, {x, y}, {x + unit * TOASTY_WIDTH, game.bottom}, {0, 0}, {TOASTY_WIDTH / 128.f, TOASTY_HEIGHT / 128.f});
    c.unclip();
}

void messages(Canvas &c, const RunPicture &p)
{
    for (unsigned i = 0; i < p.message_count; ++i) {
        const float a = std::min({1.f, p.age[i] / .15f, (MESSAGE_TIME - p.age[i]) / .6f});
        const float y = 636 - 40 * float(i), w = c.measure(p.message[i], 21, 0, true) / 2 + 20;
        c.box({640 - w, y}, {640 + w, y + 34}, 8, fade(0x02060ed0, a));
        c.text({640, y + 4}, 21, fade(i ? TEXT : 0xffffffff, a), p.message[i], .5f, 0, true);
    }
}
}

void draw_run(Canvas &c, const RunPicture &p, const Shape &shape, bool edges)
{
    constexpr float MARGIN = 8, INNER = LEFT + WIDTH + MARGIN;
    const Area game = picture_area(c, shape);
    // The bars reach down to a seventh of the picture. In its corners they
    // would be under the columns, which then begin below.
    const bool over = game.left < INNER;
    const float bars = game.top + (game.bottom - game.top) / 7;
    const float top = over && edges ? std::max(40.f, bars + 12) : 40;
    if (p.toasty) toasty(c, p, game);
    if (over && p.run)
        for (const float x : {LEFT, RIGHT}) c.box({x - MARGIN, top - MARGIN}, {x + WIDTH + MARGIN, 644}, 6, 0x02060ea8);
    if (p.map) minimap(c, p, top);
    if (!p.run) return;
    items(c, p, top);
    float y = p.map ? top + 156 : top;
    heading(c, RIGHT, y, p.stage);
    char text[32];
    std::snprintf(text, sizeof text, "%u of %u found", p.found, p.places);
    c.text({RIGHT, y + 32}, 16, TEXT, text);
    y += 60;
    for (unsigned i = 0; i < p.key_count; ++i) y = words(c, RIGHT, y, GREEN, p.keys[i]) + 4;
    messages(c, p);
}
