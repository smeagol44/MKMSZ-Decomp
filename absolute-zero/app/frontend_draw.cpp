// The menus, drawn from a const Front. No SDL video, GPU or ImGui here.
#include "draw.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr Color ICE = 0x00dff6ff, TEXT = 0xe8f3faff, MUTED = 0x8aa5baff, AMBER = 0xffbf69ff;
constexpr float MIDDLE = 640;

Color fade(Color c, float alpha)
{
    alpha = std::clamp(alpha, 0.f, 1.f);
    return (c & 0xffffff00u) | Color(float(c & 255) * alpha + .5f);
}

float part(unsigned k) // A fixed value from 0 to 1 for each number.
{
    k = k * 747796405u + 2891336453u;
    k = ((k >> ((k >> 28) + 4)) ^ k) * 277803737u;
    return float(((k >> 22) ^ k) % 65536) / 65536.f;
}

void backdrop(Canvas &c, const Front &f)
{
    float a = f.backdrop;
    if (a <= 0) return;
    c.cover(fade(0x0a1c35ff, a), fade(0x02050cff, a));
    // Fine snow, slow enough to notice only when nothing else moves.
    for (unsigned i = 0; i < 64; ++i) {
        float speed = 7 + 13 * part(i), size = .7f + 1.1f * part(i + 100);
        float y = std::fmod(part(i + 200) * 780 + float(f.time) * speed, 780.f) - 30;
        float x = part(i + 300) * 1720 - 220 + 14 * std::sin(float(f.time) * .3f + float(i));
        c.disc({x, y}, size, fade(0xbfeaff60, a * (.35f + .65f * part(i + 400))));
    }
}

// Shorten from the left so that the end of a path stays readable.
std::string clip(Canvas &c, std::string s, float size, float width, bool keep_end)
{
    if (c.measure(s.c_str(), size) <= width) return s;
    auto cut = [&](size_t n) {
        while (n && n < s.size() && (s[n] & 0xc0) == 0x80) --n;
        return n;
    };
    size_t low = 0, high = s.size();
    while (low + 1 < high) {
        size_t n = (low + high) / 2;
        std::string t = keep_end ? "..." + s.substr(cut(s.size() - n)) : s.substr(0, cut(n)) + "...";
        (c.measure(t.c_str(), size) <= width ? low : high) = n;
    }
    return keep_end ? "..." + s.substr(cut(s.size() - low)) : s.substr(0, cut(low)) + "...";
}

void chevron(Canvas &c, float x, float y, float side, Color tint)
{
    c.line({x + 4 * side, y}, {x - 3 * side, y - 7}, tint, 2);
    c.line({x + 4 * side, y}, {x - 3 * side, y + 7}, tint, 2);
}

void marker(Canvas &c, const Front &f, float a, bool wide)
{
    Box b = front_box(&f, 0);
    float whole = std::floor(f.marker), rest = f.marker - whole;
    Box from = front_box(&f, int(whole)), to = front_box(&f, int(whole) + 1);
    float y = from.y + (to.y - from.y) * rest;
    c.box({b.x, y}, {b.x + b.w, y + b.h}, 6, fade(0x00dff61c, a));
    if (wide) c.box({b.x, y + 10}, {b.x + 3, y + b.h - 10}, 1.5f, fade(ICE, a));
    else for (float side : {0.f, 1.f}) {
        float x = b.x + side * (b.w - 3);
        c.box({x, y + 12}, {x + 3, y + b.h - 12}, 1.5f, fade(ICE, a));
    }
}

void rows(Canvas &c, const Front &f, float a)
{
    if (!f.count) return;
    bool wide = false;
    for (int i = 0; i < f.count; ++i) wide |= f.rows[i].value[0] != 0;
    marker(c, f, a, wide);
    for (int i = 0; i < f.count; ++i) {
        const Row &row = f.rows[i];
        Box b = front_box(&f, i);
        bool on = i == f.selected;
        Color tint = fade(on ? 0xffffffff : 0xb9cddcff, a);
        float middle = b.y + b.h / 2;
        if (!wide) {
            c.text({MIDDLE, middle - 15}, 25, tint, row.label, .5f, .5f, true);
            continue;
        }
        c.text({b.x + 22, middle - 13}, 23, tint, row.label, 0, .3f, true);
        if (!row.value[0]) continue;
        float center = b.x + b.w * .75f, half = b.w * .25f - 22;
        c.text({center, middle - 12}, 21, fade(on ? ICE : MUTED, a), row.value, .5f);
        if (on && row.steps) {
            chevron(c, center - half, middle, -1, fade(ICE, a));
            chevron(c, center + half, middle, 1, fade(ICE, a));
        }
    }
}

void footer(Canvas &c, const Front &f, float a, const char *enter, const char *leave)
{
    std::string keys[2] = {f.input == INPUT_PAD ? f.accept : "Enter", f.input == INPUT_PAD ? f.back : "Esc"};
    const char *words[2] = {enter, leave};
    float width = 0;
    for (int i = 0; i < 2; ++i)
        if (words[i]) width += c.measure(keys[i].c_str(), 17, 0, true) + c.measure(words[i], 18) + 26 + (width > 0 ? 36 : 0);
    float x = MIDDLE - width / 2, y = 668;
    for (int i = 0; i < 2; ++i) {
        if (!words[i]) continue;
        float key = c.measure(keys[i].c_str(), 17, 0, true);
        c.outline({x, y - 3}, {x + key + 16, y + 24}, 5, fade(0x8aa5ba80, a), 1);
        c.text({x + 8, y}, 17, fade(TEXT, a), keys[i].c_str(), 0, 0, true);
        c.text({x + key + 26, y - .5f}, 18, fade(MUTED, a), words[i]);
        x += key + 26 + c.measure(words[i], 18) + 36;
    }
}

void notice(Canvas &c, const Front &f, float a, float y)
{
    if (f.checking) {
        c.text({MIDDLE, y}, 20, fade(MUTED, a), "Checking the image", .5f);
    } else if (f.notice[0])
        c.text({MIDDLE, y}, 20, fade(f.good ? ICE : AMBER, a), clip(c, f.notice, 20, 1200, false).c_str(), .5f);
}

void heading(Canvas &c, float a, float y, const char *title)
{
    c.text({MIDDLE, y}, 28, fade(TEXT, a), title, .5f, 8, true);
}

void rom(Canvas &c, const Front &f, float a)
{
    c.mark(app_mark, {MIDDLE, 116}, 128, a);
    Point p{300, 212}, q{980, 500};
    float glow = f.hover ? 1.f : 0.f;
    c.box(p, q, 14, fade(f.hover ? 0x00dff62e : 0x0f294a70, a));
    // A dashed border, the usual sign for a place to drop things.
    Color line = fade(glow > 0 ? ICE : 0x5d86a6c0, a);
    constexpr float dash = 14, gap = 10, inset = 16;
    for (float x = p.x + inset; x < q.x - inset; x += dash + gap) {
        float end = std::min(x + dash, q.x - inset);
        c.line({x, p.y}, {end, p.y}, line, 2);
        c.line({x, q.y}, {end, q.y}, line, 2);
    }
    for (float y = p.y + inset; y < q.y - inset; y += dash + gap) {
        float end = std::min(y + dash, q.y - inset);
        c.line({p.x, y}, {p.x, end}, line, 2);
        c.line({q.x, y}, {q.x, end}, line, 2);
    }
    c.text({MIDDLE, 254}, 42, fade(0xffffffff, a), "Drop your ROM here", .5f, .5f, true);
    c.text({MIDDLE, 314}, 22, fade(TEXT, a), "Mortal Kombat Mythologies: Sub-Zero", .5f);
    c.text({MIDDLE, 345}, 19, fade(MUTED, a), "Nintendo 64, USA release, .z64 file", .5f);
    c.text({MIDDLE, 384}, 18, fade(MUTED, a), "or", .5f);
    Box b = front_box(&f, 0);
    c.outline({b.x, b.y}, {b.x + b.w, b.y + b.h}, 6, fade(0x00dff690, a), 1.5f);
    rows(c, f, a);
    notice(c, f, a, 526);
    footer(c, f, a, "Select", f.first ? "Quit" : "Back");
}

void browse(Canvas &c, const Front &f, float a)
{
    heading(c, a, 62, f.picker != SCREEN_HUB ? "CHOOSE YOUR ROM" : f.packages ? "CHOOSE A PACKAGE" : "CHOOSE THE TRILOGY ROM");
    std::string where = f.folder ? f.folder : "Places";
    c.text({MIDDLE, 114}, 19, fade(MUTED, a), clip(c, where, 19, 800, true).c_str(), .5f);
    c.box({228, 158}, {1052, 578}, 10, fade(0x0f294a70, a));
    int end = std::min(f.top + int(LIST_VISIBLE), f.entry_count);
    for (int i = f.top; i < end; ++i) {
        const Entry &e = f.entries[i];
        Box b = front_box(&f, i);
        bool on = i == f.selected;
        if (on) {
            c.box({b.x, b.y}, {b.x + b.w, b.y + b.h}, 6, fade(0x00dff61c, a));
            c.box({b.x, b.y + 9}, {b.x + 3, b.y + b.h - 9}, 1.5f, fade(ICE, a));
        }
        Color icon = fade(e.folder ? 0x6f94b0ff : ICE, a);
        float x = b.x + 20, y = b.y + 21;
        if (!e.path) {
            // Up, or left on the first list, which leads back to the menu.
            auto at = [&](float along, float across) {
                return f.folder ? Point{x + 9 + across, y - along} : Point{x + 9 - along, y + across};
            };
            c.line(at(-7, 0), at(6, 0), icon, 2);
            c.line(at(7, 0), at(1, -6), icon, 2);
            c.line(at(7, 0), at(1, 6), icon, 2);
        } else if (e.folder) {
            c.box({x, y - 8}, {x + 8, y - 2}, 1.5f, icon);
            c.box({x, y - 5}, {x + 19, y + 8}, 2, icon);
        } else {
            c.box({x + 1, y - 7}, {x + 18, y + 8}, 2, icon);
            c.box({x + 5, y - 3}, {x + 14, y + 4}, 1, fade(0x0a1c35ff, a));
        }
        c.text({b.x + 54, b.y + 8}, 21, fade(on ? 0xffffffff : 0xc3d5e2ff, a),
               clip(c, e.name ? e.name : "", 21, b.w - 84, false).c_str());
    }
    if (f.entry_count > LIST_VISIBLE) {
        float track = LIST_VISIBLE * 44.f, size = track * LIST_VISIBLE / float(f.entry_count);
        float y = 170 + (track - size) * float(f.top) / float(f.entry_count - LIST_VISIBLE);
        c.box({1043, y}, {1046, y + size}, 1.5f, fade(0x8aa5ba90, a));
    }
    if (f.folder && f.entry_count == 1 && !f.notice[0])
        c.text({MIDDLE, 330}, 20, fade(MUTED, a), f.picker == SCREEN_HUB && f.packages ? "No folders or .soul files here" : "No folders or .z64 files here", .5f);
    notice(c, f, a, 604);
    footer(c, f, a, "Open", "Back");
}

void options(Canvas &c, const Front &f, float a)
{
    heading(c, a, 72, "OPTIONS");
    rows(c, f, a);
    footer(c, f, a, "Select", "Back");
}

void page(Canvas &c, const Front &f, float a)
{
    static const char *const names[PAGE_COUNT] = {"VIDEO", "AUDIO", "CONTROLS", "GAMEPLAY"};
    heading(c, a, 62, names[f.screen - SCREEN_PAGE]);
    rows(c, f, a);
    const Row &row = f.rows[f.selected];
    if (f.notice[0]) notice(c, f, a, 622);
    else if (row.item == ITEM_SETTING)
        c.text({MIDDLE, 622}, 20, fade(MUTED, a), front_note(&f), .5f);
    if (f.screen == SCREEN_PAGE + PAGE_GAME && f.behind != SCREEN_PAUSE)
        c.text({MIDDLE, 276}, 20, fade(MUTED, a), "Difficulty, rules and fighting controls belong to Story and Randomizer: Play, then Settings.", .5f);
    footer(c, f, a, row.item == ITEM_SETTING ? "Change" : "Select", "Back");
}

void binds(Canvas &c, const Front &f, float a)
{
    constexpr float KEY = 690, BUTTON = 880;
    bool pad = f.input == INPUT_PAD;
    heading(c, a, 40, "KEYS AND BUTTONS");
    c.text({KEY, 98}, 19, fade(pad ? MUTED : ICE, a), "Keyboard", .5f, 0, true);
    c.text({BUTTON, 98}, 19, fade(pad ? ICE : MUTED, a), "Gamepad", .5f, 0, true);
    marker(c, f, a, true);
    for (int i = 0; i < f.count; ++i) {
        const Row &row = f.rows[i];
        Box b = front_box(&f, i);
        bool on = i == f.selected;
        Color tint = fade(on ? 0xffffffff : 0xb9cddcff, a);
        if (row.item != ITEM_BIND) {
            c.text({MIDDLE, b.y + 5}, 21, tint, row.label, .5f, .3f, true);
            continue;
        }
        c.text({b.x + 22, b.y + 5}, 21, tint, row.label);
        if (on && f.waiting > 0) {
            // It brightens and dims while it waits.
            float beat = .8f + .2f * std::sin(float(f.time) * 6);
            c.text({(KEY + BUTTON) / 2, b.y + 6}, 20, fade(ICE, a * beat), "Press a key or a button", .5f);
            continue;
        }
        c.text({KEY, b.y + 6}, 20, fade(pad ? MUTED : 0xe8f3faff, a), row.value, .5f);
        c.text({BUTTON, b.y + 6}, 20, fade(pad ? 0xe8f3faff : MUTED, a), row.button, .5f);
    }
    notice(c, f, a, 634);
    if (!f.notice[0]) c.text({MIDDLE, 634}, 18, fade(MUTED, a), "The left stick also moves. Esc and Start open the menu", .5f);
    footer(c, f, a, "Assign", "Back");
}

void game_menu(Canvas &c, const Front &f, float a)
{
    bool leaving = f.screen == SCREEN_LEAVE;
    heading(c, a, 200, leaving ? (f.leave_label ? "LEAVE" : "MAIN MENU") : "PAUSED");
    if (leaving)
        c.text({MIDDLE, 250}, 20, fade(MUTED, a), f.leave_text ? f.leave_text : "Progress since your last save will be lost.", .5f);
    rows(c, f, a);
    footer(c, f, a, "Select", leaving ? "Back" : "Resume");
}
}

void draw_front_end(Canvas &c, const Front &f)
{
    if (f.screen == SCREEN_GAME) {
        if (f.curtain > 0) c.cover(fade(0x000000ff, f.curtain), fade(0x000000ff, f.curtain));
        return;
    }
    // Ease the content in. It settles upwards by a few points.
    float a = f.shown * f.shown * (3 - 2 * f.shown);
    bool paused = f.behind == SCREEN_PAUSE;
    // The picture settings can be judged on the game behind them.
    if (paused) c.cover(f.screen == SCREEN_PAGE + PAGE_VIDEO ? 0x02060e90 : 0x02060ec4, 0x02060edc);
    else {
        c.cover(0x000000ff, 0x000000ff);
        backdrop(c, f);
    }
    if (f.brand > 0) {
        c.mark(app_mark, {MIDDLE, 196}, 236, f.brand);
        c.text({MIDDLE, 344}, 38, fade(0xffffffff, f.brand), "ABSOLUTE ZERO", .5f, 16, true);
    }
    switch (f.screen) {
    case SCREEN_ROM: rom(c, f, a); break;
    case SCREEN_BROWSE: browse(c, f, a); break;
    case SCREEN_MAIN:
    case SCREEN_PLAY:
    case SCREEN_EXTRAS:
        rows(c, f, a);
        notice(c, f, a, 632);
        if (!f.notice[0]) c.text({MIDDLE, 632}, 19, fade(MUTED, a), front_note(&f), .5f);
        footer(c, f, a, "Select", f.screen == SCREEN_MAIN ? nullptr : "Back");
        break;
    case SCREEN_HUB: draw_hub(c, *f.hub, f, a); break;
    case SCREEN_OPTIONS: options(c, f, a); break;
    case SCREEN_BINDS: binds(c, f, a); break;
    case SCREEN_PAUSE:
    case SCREEN_LEAVE: game_menu(c, f, a); break;
    case SCREEN_SPLASH: c.mark(byward_mark, {MIDDLE, 360}, 232, f.splash); break;
    default:
        if (f.screen > SCREEN_OPTIONS && f.screen < SCREEN_BINDS) page(c, f, a);
        break;
    }
}
