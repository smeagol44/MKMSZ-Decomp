// The menus of Story, Randomizer and S.O.U.L., drawn from a const Hub.
#include "draw.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr Color ICE = 0x00dff6ff, TEXT = 0xe8f3faff, MUTED = 0x8aa5baff, AMBER = 0xffbf69ff, GREEN = 0x74e8a0ff;
constexpr float MIDDLE = 640;

Color fade(Color c, float alpha)
{
    return (c & 0xffffff00u) | Color(float(c & 255) * std::clamp(alpha, 0.f, 1.f) + .5f);
}

std::string clip(Canvas &c, std::string s, float size, float width)
{
    if (c.measure(s.c_str(), size) <= width) return s;
    while (!s.empty() && c.measure((s + "...").c_str(), size) > width) s.pop_back();
    return s + "...";
}

void chevron(Canvas &c, float x, float y, float side, Color tint)
{
    c.line({x + 4 * side, y}, {x - 3 * side, y - 7}, tint, 2);
    c.line({x + 4 * side, y}, {x - 3 * side, y + 7}, tint, 2);
}

void footer(Canvas &c, const Front &f, const Hub &h, float a)
{
    const bool pad = f.input == INPUT_PAD;
    const std::string keys[2] = {pad ? f.accept : "Enter", pad ? f.back : "Esc"};
    const bool map = h.screen == HUB_MAP && h.selected < 0;
    const char *words[2] = {h.typing ? "Done" : map ? "Enter the stage" : "Select", h.typing ? "Done" : "Back"};
    float width = 36;
    for (int i = 0; i < 2; ++i) width += c.measure(keys[i].c_str(), 17, 0, true) + c.measure(words[i], 18) + 26;
    float x = MIDDLE - width / 2, y = 676;
    for (int i = 0; i < 2; ++i) {
        const float key = c.measure(keys[i].c_str(), 17, 0, true);
        c.outline({x, y - 3}, {x + key + 16, y + 24}, 5, fade(0x8aa5ba80, a), 1);
        c.text({x + 8, y}, 17, fade(TEXT, a), keys[i].c_str(), 0, 0, true);
        c.text({x + key + 26, y - .5f}, 18, fade(MUTED, a), words[i]);
        x += key + 26 + c.measure(words[i], 18) + 36;
    }
}

// With a value in any row all labels stand on the left, as in the options.
bool any_value(const Hub &h)
{
    char label[40], value[40];
    for (int i = 0; i < h.count && h.screen != HUB_MAP; ++i) {
        hub_row_text(&h, i, label, sizeof label, value, sizeof value);
        if (*value) return true;
    }
    return false;
}

void row(Canvas &c, const Hub &h, int i, bool left, float a)
{
    char label[40], value[40];
    hub_row_text(&h, i, label, sizeof label, value, sizeof value);
    const HubBox b = hub_box(&h, i);
    const bool on = i == h.selected, open = hub_row_open(&h, i);
    if (!open) a *= .45f;
    if (on) {
        c.box({b.x, b.y}, {b.x + b.w, b.y + b.h}, 6, fade(0x00dff61c, a));
        c.box({b.x, b.y + 9}, {b.x + 3, b.y + b.h - 9}, 1.5f, fade(ICE, a));
    }
    const Color tint = fade(on ? 0xffffffff : 0xb9cddcff, a);
    const float y = b.y + b.h / 2;
    if (!left) {
        c.text({b.x + b.w / 2, y - 15}, 23, tint, label, .5f, .3f, true);
        return;
    }
    c.text({b.x + 22, y - 14}, 22, tint, label, 0, .3f, true);
    if (!*value) return;
    const float center = b.x + b.w * .75f, half = b.w * .25f - 22;
    c.text({center, y - 13}, 20, fade(on ? ICE : MUTED, a), clip(c, value, 20, 2 * half - 24).c_str(), .5f);
    if (on && open && hub_row_steps(&h, i) && !h.typing) {
        chevron(c, center - half, y, -1, fade(ICE, a));
        chevron(c, center + half, y, 1, fade(ICE, a));
    }
}

void card(Canvas &c, const Hub &h, int stage, float a)
{
    const HubBox b = hub_card(stage);
    const StageCount n = hub_count(&h, stage);
    const bool on = h.selected == stage - WORLD_STAGES, here = h.run.stage == world_stages[stage].number;
    c.box({b.x, b.y}, {b.x + b.w, b.y + b.h}, 10, fade(on ? 0x14466ae0 : 0x0f294a90, a));
    if (on) c.outline({b.x, b.y}, {b.x + b.w, b.y + b.h}, 10, fade(ICE, a), 2);
    c.text({b.x + 18, b.y + 12}, 25, fade(on ? 0xffffffff : TEXT, a), world_stages[stage].name, 0, .5f, true);
    if (n.cleared) c.text({b.x + b.w - 18, b.y + 17}, 17, fade(GREEN, a), "Cleared", 1);
    else if (here) c.text({b.x + b.w - 18, b.y + 17}, 17, fade(MUTED, a), "Last visited", 1);
    // What has been found, as a bar of one piece for each place.
    const float width = b.w - 36, step = width / float(std::max(n.places, 1u));
    for (unsigned i = 0; i < n.places; ++i) {
        const float x = b.x + 18 + step * float(i);
        c.box({x, b.y + 54}, {x + step - 2, b.y + 62}, 1.5f, fade(i < n.found ? ICE : 0x8aa5ba40, a));
    }
    char text[48];
    std::snprintf(text, sizeof text, "%u of %u found", n.found, n.places);
    c.text({b.x + 18, b.y + 74}, 18, fade(TEXT, a), text);
    if (n.found == n.places) std::snprintf(text, sizeof text, "Nothing left here");
    else if (n.open) std::snprintf(text, sizeof text, "%u in reach now", n.open);
    else std::snprintf(text, sizeof text, "Needs a key");
    c.text({b.x + 18, b.y + 98}, 18, fade(n.found == n.places ? MUTED : n.open ? ICE : AMBER, a), text);
    for (unsigned i = 0; i < n.all_keys; ++i) {
        const Point p{b.x + b.w - 24 - 18 * float(n.all_keys - 1 - i), b.y + 86};
        c.disc(p, 5, fade(i < n.keys ? GREEN : 0x8aa5ba40, a));
    }
    if (n.all_keys) c.text({b.x + b.w - 18, b.y + 98}, 15, fade(MUTED, a), "Keys", 1);
}

void status(Canvas &c, const Hub &h, float a)
{
    const unsigned minutes = h.run.steps / 1800;
    const int lives = h.run.over ? 0 : h.run.lives + 1;
    char text[200], powers[32] = "";
    if (h.rules.value[CHOICE_POWERS]) std::snprintf(powers, sizeof powers, "%d of %d powers     ", h.run.powers, POWERS);
    std::snprintf(text, sizeof text, "%u of %u places     %s%d %s     %d continues     %u:%02u", hub_found(&h),
                  h.plan.count, powers, lives, lives == 1 ? "life" : "lives", h.run.continues, minutes / 60, minutes % 60);
    c.text({MIDDLE, 484}, 20, fade(TEXT, a), text, .5f);
    const char *line = h.run.won ? "This run is finished" : h.run.over ? "This run is over" : nullptr;
    char need[80];
    if (!line && h.plan.required_powers > 0) {
        std::snprintf(need, sizeof need, "The end of Fortress opens with %d of the powers", h.plan.required_powers);
        line = need;
    }
    if (line) c.text({MIDDLE, 514}, 19, fade(h.run.won ? GREEN : h.run.over ? AMBER : MUTED, a), line, .5f);
}

// Text in lines of at most `width`. Returns the place below the last one.
float paragraph(Canvas &c, float x, float y, float size, float width, Color tint, const std::string &text)
{
    std::string line;
    for (std::size_t at = 0; at < text.size();) {
        const std::size_t space = text.find(' ', at), end = space == std::string::npos ? text.size() : space;
        const std::string word = text.substr(at, end - at), longer = line.empty() ? word : line + " " + word;
        if (!line.empty() && c.measure(longer.c_str(), size) > width) {
            c.text({x, y}, size, tint, line.c_str());
            y += size + 6;
            line = word;
        } else line = longer;
        at = end + 1;
    }
    c.text({x, y}, size, tint, clip(c, line, size, width).c_str());
    return y + size + 6;
}

const char *origin(const RosterMember &m)
{
    if (*m.file.error) return "This package is damaged.";
    if (m.origin.fighter < 0) return "A package that somebody made.";
    if (m.origin.changed) return m.origin.older ? "From an older version, and changed since." : "Changed by you since the import.";
    return m.origin.older ? "Imported by an older version." : "From your Trilogy image.";
}

// Beside the list: the one in the selected row.
void member(Canvas &c, const Hub &h, float a)
{
    const float left = 630, top = 126, right = 1190, bottom = 582;
    const HubItem item = h.rows[h.selected].item;
    c.box({left, top}, {right, bottom}, 10, fade(0x0f294a90, a));
    if (item != ROW_MEMBER) {
        const char *text = item == ROW_EXAMPLE ? "Writes a complete character that needs no image of a cartridge. Replace its pictures, sounds and moves one after the other. Give the folder and the id in soul.json another name to keep both."
                         : item == ROW_FOLDER ? "Each character is a folder with text files, pictures and sounds that can be changed, or one .soul file, which is the same folder as a ZIP file. The guide is docs/soul.md in the project of Absolute Zero."
                                              : "";
        paragraph(c, left + 28, top + 28, 20, right - left - 56, fade(TEXT, a), text);
        return;
    }
    const RosterMember *m = hub_member(&h, h.selected);
    c.text({left + 28, top + 20}, 27, fade(0xffffffff, a), m ? m->file.name : "Sub-Zero", 0, .5f, true);
    if (!m) {
        paragraph(c, left + 28, top + 66, 20, right - left - 56, fade(MUTED, a), "The game's own fighter, with all nine powers.");
        return;
    }
    if (*m->file.error) {
        const float y = paragraph(c, left + 28, top + 66, 20, right - left - 56, fade(AMBER, a), m->file.error);
        paragraph(c, left + 28, y + 12, 17, right - left - 56, fade(MUTED, a), m->file.path);
        return;
    }
    char text[160];
    std::snprintf(text, sizeof text, "%s  %u pictures, %u sounds.", origin(*m), m->pictures, m->sounds);
    c.text({left + 28, top + 58}, 17, fade(MUTED, a), text);
    if (m->width) {
        c.load(PORTRAIT, m->key, m->portrait, PORTRAIT_SIDE, PORTRAIT_SIDE, m->width, m->height);
        const float w = 2.f * float(m->width), t = 2.f * float(m->height), x = right - 90 - w / 2;
        c.crisp(true);
        c.sprite(PORTRAIT, {x, bottom - 18 - t}, {x + w, bottom - 18}, {0, 0},
                 {float(m->width) / PORTRAIT_SIDE, float(m->height) / PORTRAIT_SIDE}, fade(0xffffffff, a));
        c.crisp(false);
    }
    float y = top + 98;
    for (unsigned i = 0; i < m->guides && y < bottom - 40; ++i) {
        c.text({left + 28, y}, 19, fade(ICE, a), m->guide[i].title, 0, .3f, true);
        y = paragraph(c, left + 28, y + 25, 17, 360, fade(TEXT, a), m->guide[i].command) + 12;
    }
}

std::string title(const Hub &h)
{
    const RosterMember *who = hub_target(&h);
    if (who && (h.screen == HUB_MEMBER || h.screen == HUB_SURE)) {
        std::string name = who->file.name;
        for (char &c : name)
            if (c >= 'a' && c <= 'z') c = char(c - 32);
        return h.screen == HUB_MEMBER ? name : h.sure == HUB_DELETE ? "DELETE " + name + "?" : "IMPORT " + name + " AGAIN?";
    }
    switch (h.screen) {
    case HUB_HOME: return "RANDOMIZER";
    case HUB_TALE: return "STORY";
    case HUB_SOUL: return "S.O.U.L.";
    case HUB_NEW: return "NEW RUN";
    case HUB_RULES: return "RULES OF NEW RUNS";
    case HUB_REPLACE: return "REPLACE YOUR RUN?";
    case HUB_SETTINGS: return h.story ? "STORY SETTINGS" : "RANDOMIZER SETTINGS";
    case HUB_ROSTER: return hub_manages(&h) ? "MANAGE CHARACTERS" : h.story ? "CHARACTER FOR THE STORY" : "CHARACTER FOR THE RANDOMIZER";
    case HUB_IMPORT: return "IMPORT CHARACTER";
    default: return "";
    }
}

const char *subtitle(const Hub &h)
{
    const RosterMember *who = hub_target(&h);
    if (who && h.screen == HUB_MEMBER) return origin(*who);
    if (who && h.screen == HUB_SURE) {
        if (h.sure != HUB_DELETE) return "The new copy has none of your changes. The changed package moves to the folder characters-kept.";
        return roster_guarded(who) ? "The package moves to the folder characters-kept, so nothing of it is lost."
                                   : "The package is deleted. An import from ROM brings the fighter back.";
    }
    switch (h.screen) {
    case HUB_HOME: return "Eight open stages. Keys, powers and items lie somewhere else each time.";
    case HUB_TALE: return "The original campaign, from Temple to Fortress.";
    case HUB_SOUL: return "Characters are your own files. Play them in Story and in Randomizer.";
    case HUB_REPLACE: return "You have a run that isn't finished. A new one takes its place.";
    case HUB_IMPORT: return "Installed characters can be chosen in Story and in Randomizer.";
    default: return "";
    }
}
}

void draw_hub(Canvas &c, const Hub &h, const Front &f, float screen)
{
    const float a = screen * h.shown * h.shown * (3 - 2 * h.shown);
    const bool tall = hub_scrolls(&h);
    float note = 628;
    if (h.screen == HUB_MAP) {
        c.text({MIDDLE, 48}, 28, fade(TEXT, a), "CHOOSE A STAGE", .5f, 8, true);
        c.text({MIDDLE, 92}, 18, fade(MUTED, a), (std::string("Seed  ") + h.rules.seed).c_str(), .5f, 1);
        for (int i = 0; i < WORLD_STAGES; ++i) card(c, h, i, a);
        status(c, h, a);
        note = 548;
    } else {
        c.text({MIDDLE, tall ? 52.f : 160.f}, 28, fade(TEXT, a), title(h).c_str(), .5f, 8, true);
        if (!tall) c.text({MIDDLE, 206}, 20, fade(MUTED, a), subtitle(h), .5f);
    }
    const int first = tall ? h.top : 0, last = tall ? std::min(h.top + int(HUB_VISIBLE), h.count) : h.count;
    const bool left = any_value(h);
    for (int i = first; i < last; ++i) {
        row(c, h, i, left, a);
        const HubBox b = hub_box(&h, i);
        // The heading stays in sight while its rows scroll.
        const char *section = h.rows[i].section;
        for (int j = i; !section && i == first && j >= 0 && h.rows[j].item != ROW_BACK; --j) section = h.rows[j].section;
        if (tall && section) c.text({b.x - 24, b.y + 9}, 19, fade(ICE, a * .8f), section, 1, .5f, true);
    }
    if (tall && h.count > HUB_VISIBLE) {
        const float track = HUB_VISIBLE * 46.f - 4, size = track * HUB_VISIBLE / float(h.count);
        const float y = 126 + (track - size) * float(h.top) / float(h.count - HUB_VISIBLE);
        const float x = h.screen == HUB_ROSTER ? 602.f : 1002.f;
        c.box({x, y}, {x + 3, y + size}, 1.5f, fade(0x8aa5ba90, a));
    }
    if (h.screen == HUB_ROSTER) member(c, h, a);
    if (tall) note = 604;
    // A message takes the place of the note until something else is said.
    if (h.notice[0]) c.text({MIDDLE, note}, 19, fade(h.good ? ICE : AMBER, a), clip(c, h.notice, 19, 1200).c_str(), .5f);
    else c.text({MIDDLE, note}, 19, fade(MUTED, a), hub_note(&h), .5f);
    footer(c, f, h, a);
}
