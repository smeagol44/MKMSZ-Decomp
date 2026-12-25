// What a run shows beside its stage: a column on either side of the original
// picture. Where the picture is wider than that, they lie over it.
#include "draw.h"
#include "style.h"
#include <algorithm>
#include <cmath>
#include <string>

using namespace style;
namespace {
constexpr Color GOLD = 0xffd73cff, LIME = 0x78ff8cff, RED = 0xeb463cff;
constexpr float LEFT = 12, RIGHT = 1132, WIDTH = 136, SIZE = 16;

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

void heading(const Style &s, float x, float y, const char *text)
{
    s.words({x, y}, 17, ICE, s.name(text), FACE_BLOCK, 0, 1);
    s.c.box({x, y + 13}, {x + WIDTH, y + 14.5f}, 0, 0x6d87a4a0);
}

// Names are longer than the column. Break them at a space.
float words(const Style &s, float x, float y, Color tint, const std::string &name)
{
    return s.paragraph({x, y}, SIZE, WIDTH, tint, s.name(name), FACE_PLAIN) + 3;
}

// One piece for each of a few things to have.
void pieces(const Style &s, float y, unsigned have, unsigned all)
{
    s.gauge({LEFT + 2, y}, {LEFT + WIDTH - 2, y + 9}, have, all, 1);
}

void items(const Style &s, const RunPicture &p, float top)
{
    char title[16];
    std::snprintf(title, sizeof title, p.page ? "Box %u" : "Keys", p.page);
    float y = top + 12;
    heading(s, LEFT, y, title);
    // A dot for each page: the keys first, then the boxes.
    for (unsigned i = 0; i <= BOXES; ++i) {
        const Point at{LEFT + WIDTH - 6 - 13 * float(BOXES - i), y};
        if (i == p.page) s.c.disc(at, 4.5f, YELLOW);
        else if (p.filled[i]) s.c.disc(at, 3.5f, STEEL);
        else s.c.disc(at, 2, 0x8aa5ba80);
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
        y = words(s, LEFT, y, WHITE, count > 1 ? name + " x" + std::to_string(count) : name);
        any = true;
    }
    for (unsigned i = 0; !p.page && i < p.key_count; ++i) {
        y = words(s, LEFT, y, LIME, p.keys[i]);
        any = true;
    }
    if (!any) s.words({LEFT, y}, SIZE, DIM, s.name("Empty"));

    if (p.finds_powers) {
        heading(s, LEFT, 532, "Powers");
        pieces(s, 555, p.powers, POWERS);
    }
    heading(s, LEFT, 596, "Faster ice");
    pieces(s, 619, p.sparks, SPARKS);
}

void minimap(const Style &s, const RunPicture &p, float top)
{
    Canvas &c = s.c;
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
    c.box({RIGHT - 3, top - 3}, {RIGHT + WIDTH + 3, top + WIDTH + 3}, 0, 0x02060ec0);
    c.outline({RIGHT - 3, top - 3}, {RIGHT + WIDTH + 3, top + WIDTH + 3}, 0, 0xc9963aff, 1.6f);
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
        static const Color tints[] = {GOLD, LIME, RED, 0xffffffff};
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

void messages(const Style &s, const RunPicture &p)
{
    for (unsigned i = 0; i < p.message_count; ++i) {
        const float a = std::min({1.f, p.age[i] / .1f, (MESSAGE_TIME - p.age[i]) / .3f});
        const std::string text = s.clip(s.name(p.message[i]), 21, 900);
        const float y = 652 - 44 * float(i), w = s.measure(text, 21) / 2 + 26;
        s.plate({640 - w, y - 19}, {640 + w, y + 19}, steps(a), .84f);
        s.words({640, y}, 21, fade(i ? WHITE : YELLOW, steps(a)), text, FACE_PLAIN, .5f);
    }
}
}

void draw_run(Canvas &c, const RunPicture &p, const Shape &shape, const Settings &look)
{
    constexpr float MARGIN = 10, INNER = LEFT + WIDTH + MARGIN;
    const Style s{c, nullptr, look.text == TEXT_CLEAR, 0};
    const Area game = picture_area(c, shape);
    // The bars reach down to a seventh of the picture. In its corners they
    // would be under the columns, which then begin below.
    const bool over = game.left < INNER;
    const float bars = game.top + (game.bottom - game.top) / 7;
    const float top = over && look.hud == HUD_EDGES ? std::max(40.f, bars + 12) : 40;
    if (p.toasty) toasty(c, p, game);
    const float depth = over ? .66f : 1, below = (p.map ? top + 156 : top) + 12;
    if (p.run) {
        // Clear ink only measures. The right column ends with its last line.
        float end = below + 60;
        for (unsigned i = 0; i < p.key_count; ++i) end = words(s, RIGHT, end, 0, p.keys[i]);
        if (p.link) end += 30;
        s.plate({LEFT - MARGIN, top - MARGIN}, {LEFT + WIDTH + MARGIN, 644}, 1, depth);
        s.plate({RIGHT - MARGIN, top - MARGIN}, {RIGHT + WIDTH + MARGIN, end - 6}, 1, depth);
    }
    if (p.map) minimap(s, p, top);
    if (!p.run) return;
    items(s, p, top);
    float y = below;
    heading(s, RIGHT, y, p.stage);
    char text[32];
    std::snprintf(text, sizeof text, "%u of %u found", p.found, p.places);
    s.words({RIGHT, y + 32}, SIZE, WHITE, s.name(text));
    y += 60;
    for (unsigned i = 0; i < p.key_count; ++i) y = words(s, RIGHT, y, LIME, p.keys[i]);
    if (p.link) {
        const bool there = p.link == LINK_THERE;
        s.c.disc({RIGHT + 5, y + 6}, 4.5f, there ? LIME : AMBER);
        s.words({RIGHT + 18, y + 6}, SIZE, there ? WHITE : AMBER, s.name(there ? "Online" : "Offline"));
    }
    messages(s, p);
}
