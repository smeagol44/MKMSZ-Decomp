// The menus of Story, Randomizer and S.O.U.L., drawn from a const Hub.
#include "draw.h"
#include "style.h"
#include <algorithm>
#include <cmath>
#include <string>

using namespace style;
namespace {
void footer(const Style &s, const Front &f, const Hub &h, float a)
{
    const bool pad = f.input == INPUT_PAD, map = h.screen == HUB_MAP && h.selected < 0;
    const Style::Key keys[2] = {{pad ? f.accept : "Enter", h.typing ? "Done" : map ? "Enter the stage" : "Select"},
                                {pad ? f.back : "Esc", h.typing ? "Done" : "Back"}};
    s.keys(keys, 2, a);
}

void row(const Style &s, const Hub &h, int i, float a)
{
    char label[40], value[40];
    hub_row_text(&h, i, label, sizeof label, value, sizeof value);
    const HubBox b = hub_box(&h, i);
    const bool map = h.screen == HUB_MAP, tall = hub_scrolls(&h);
    s.row({b.x, b.y}, {b.x + b.w, b.y + b.h},
          {label, map ? "" : value, i == h.selected, hub_row_steps(&h, i) && !h.typing, hub_row_open(&h, i), false,
           map ? 22.f : tall ? 25.f : 30.f}, a, h.settled, false);
}

void card(const Style &s, const Hub &h, int stage, float a)
{
    const HubBox b = hub_card(stage);
    const StageCount n = hub_count(&h, stage);
    const bool on = h.selected == stage - WORLD_STAGES, here = h.run.stage == world_stages[stage].number;
    const float x = b.x + 16, right = b.x + b.w - 16;
    s.plate({b.x, b.y}, {b.x + b.w, b.y + b.h}, a, .8f);
    if (on) s.bar({b.x + 6, b.y + 6}, {b.x + b.w - 6, b.y + 42}, a);
    const bool hot = h.settled < .05f;
    s.letters({x, b.y + 25}, 26, {fade(on && !hot ? 0xffff3cff : 0xffffffff, a), fade(on && !hot ? 0xc8a800ff : 0xaebfd0ff, a), 0, 0,
                                  fade(0x000000ff, a), {2, 2.5f}}, s.name(world_stages[stage].name), FACE_ITALIC, 0, .6f);
    if (on) s.medal({right - 12, b.y + 24}, 38, a);
    else if (n.cleared || here)
        s.words({right, b.y + 25}, 16, fade(n.cleared ? GREEN : STEEL, a), s.name(n.cleared ? "Cleared" : "Last visited"), FACE_PLAIN, 1);
    // What has been found, as a bar of one piece for each place.
    s.gauge({x + 2, b.y + 56}, {right - 2, b.y + 66}, n.found, std::max(n.places, 1u), a);
    char text[48];
    std::snprintf(text, sizeof text, "%u of %u found", n.found, n.places);
    s.words({x, b.y + 92}, 19, fade(WHITE, a), s.name(text));
    if (n.found == n.places) std::snprintf(text, sizeof text, "Nothing left here");
    else if (n.open) std::snprintf(text, sizeof text, "%u in reach now", n.open);
    else std::snprintf(text, sizeof text, "Needs a key");
    s.words({x, b.y + 120}, 18, fade(n.found == n.places ? DIM : n.open ? ICE : AMBER, a), s.name(text));
    for (unsigned i = 0; i < n.all_keys; ++i) {
        const Point p{right - 8 - 20 * float(n.all_keys - 1 - i), b.y + 92};
        s.c.disc({p.x, p.y}, 7, fade(0x6d87a4ff, a));
        s.c.disc({p.x, p.y}, 5.4f, fade(i < n.keys ? GREEN : 0x050c18ff, a));
    }
    if (n.all_keys) s.words({right, b.y + 120}, 16, fade(DIM, a), s.name("Keys"), FACE_PLAIN, 1);
}

void status(const Style &s, const Hub &h, float a)
{
    const unsigned minutes = h.run.steps / 1800;
    const int lives = h.run.over ? 0 : h.run.lives + 1;
    char text[200], powers[32] = "";
    if (h.rules.value[CHOICE_POWERS]) std::snprintf(powers, sizeof powers, "%d of %d powers     ", h.run.powers, POWERS);
    std::snprintf(text, sizeof text, "%u of %u places     %s%d %s     %d continues     %u:%02u", hub_found(&h),
                  h.plan.count, powers, lives, lives == 1 ? "life" : "lives", h.run.continues, minutes / 60, minutes % 60);
    s.words({MIDDLE, 452}, 21, fade(WHITE, a), s.name(text), FACE_PLAIN, .5f);
    const char *line = h.run.won ? "This run is finished" : h.run.over ? "This run is over" : nullptr;
    char need[80];
    if (!line && h.plan.required_powers > 0) {
        std::snprintf(need, sizeof need, "The end of Fortress opens with %d of the powers", h.plan.required_powers);
        line = need;
    }
    if (line) s.words({MIDDLE, 484}, 19, fade(h.run.won ? GREEN : h.run.over ? AMBER : STEEL, a), line, FACE_STORY, .5f);
}

const char *origin(const RosterMember &m)
{
    if (*m.file.error) return "This package is damaged.";
    if (m.origin.fighter < 0) return "A package that somebody made.";
    if (m.origin.changed) return m.origin.older ? "From an older version, and changed since." : "Changed by you since the import.";
    return m.origin.older ? "Imported by an older version." : "From your Trilogy image.";
}

// Beside the list, on parchment as in the inventory: the one in the selected
// row.
void member(const Style &s, const Hub &h, float a)
{
    const float left = 632, top = 112, right = 1206, bottom = 594, x = left + 42, width = right - left - 84;
    const HubItem item = h.rows[h.selected].item;
    if (item == ROW_BACK) return;
    s.parchment(DECOR_SHEET, {left, top}, {right, bottom}, a);
    const Color ink = fade(INK, a), pale = fade(0x4d4434ff, a);
    if (item != ROW_MEMBER) {
        const char *text = item == ROW_EXAMPLE ? "Writes a complete character that needs no image of a cartridge. Replace its pictures, sounds and moves one after the other. Give the folder and the id in soul.json another name to keep both."
                         : item == ROW_FOLDER ? "Each character is a folder with text files, pictures and sounds that can be changed, or one .soul file, which is the same folder as a ZIP file. The guide is docs/soul.md in the project of Absolute Zero."
                                              : "";
        s.paragraph({x, top + 54}, 22, width, ink, text);
        return;
    }
    const RosterMember *m = hub_member(&h, h.selected);
    s.words({x, top + 50}, 32, ink, s.clip(s.name(m ? m->file.name : "Sub-Zero"), 32, width, FACE_ITALIC), FACE_ITALIC, 0, .6f);
    if (!m) {
        s.paragraph({x, top + 94}, 21, width, ink, "The game's own fighter, with all nine powers.");
        return;
    }
    if (*m->file.error) {
        const float y = s.paragraph({x, top + 94}, 21, width, fade(RUST, a), m->file.error);
        s.paragraph({x, y + 12}, 17, width, pale, m->file.path);
        return;
    }
    char text[160];
    std::snprintf(text, sizeof text, "%s %u pictures, %u sounds.", origin(*m), m->pictures, m->sounds);
    s.words({x, top + 84}, 18, pale, s.clip(text, 18, width, FACE_STORY), FACE_STORY);
    if (m->width) {
        s.c.load(PORTRAIT, m->key, m->portrait, PORTRAIT_SIDE, PORTRAIT_SIDE, m->width, m->height);
        const float w = 2.f * float(m->width), t = 2.f * float(m->height), middle = right - 112;
        s.c.ellipse({middle, bottom - 48}, 58, 9, fade(0x1c170f70, a));
        s.c.crisp(true);
        s.c.sprite(PORTRAIT, {middle - w / 2, bottom - 46 - t}, {middle + w / 2, bottom - 46}, {0, 0},
                   {float(m->width) / PORTRAIT_SIDE, float(m->height) / PORTRAIT_SIDE}, fade(0xffffffff, a));
        s.c.crisp(false);
    }
    float y = top + 122;
    for (unsigned i = 0; i < m->guides && y < bottom - 62; ++i) {
        s.words({x, y}, 19, ink, s.clip(s.name(m->guide[i].title), 19, 350, FACE_BLOCK), FACE_BLOCK);
        y = s.paragraph({x, y + 23}, 18, 350, pale, m->guide[i].command) + 9;
    }
}

std::string title(const Hub &h)
{
    const RosterMember *who = hub_target(&h);
    if (who && (h.screen == HUB_MEMBER || h.screen == HUB_SURE)) {
        const std::string name = who->file.name;
        return h.screen == HUB_MEMBER ? name : h.sure == HUB_DELETE ? "Delete " + name + "?" : "Import " + name + " again?";
    }
    switch (h.screen) {
    case HUB_HOME: return "Randomizer";
    case HUB_TALE: return "Story";
    case HUB_SOUL: return "S.O.U.L.";
    case HUB_MAP: return "Choose a stage";
    case HUB_NEW: return "New run";
    case HUB_RULES: return "Rules of new runs";
    case HUB_REPLACE: return "Replace your run?";
    case HUB_SETTINGS: return h.story ? "Story settings" : "Randomizer settings";
    case HUB_ROSTER: return hub_manages(&h) ? "Manage characters" : h.story ? "Character for the story" : "Character for the Randomizer";
    case HUB_IMPORT: return "Import character";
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

// As large as fits.
void heading(const Style &s, const std::string &text, Point at, float size, float width, float align, float a)
{
    const float needed = s.measure(s.name(text), size, FACE_ROMAN, size * .04f);
    s.title(at, needed > width ? size * width / needed : size, text, align, a);
}
}

void draw_hub(Canvas &c, const Hub &h, const Front &f, float screen)
{
    const Style s{c, f.decor, f.prefs->text == TEXT_CLEAR, f.time};
    const float a = std::min(screen, steps(h.shown));
    const bool tall = hub_scrolls(&h), map = h.screen == HUB_MAP;
    if (map) {
        heading(s, title(h), {MIDDLE, 42}, 38, 1000, .5f, a);
        s.words({MIDDLE, 82}, 18, fade(STEEL, a), s.name("Seed  ") + h.rules.seed, FACE_BLOCK, .5f, 1);
        for (int i = 0; i < WORLD_STAGES; ++i) card(s, h, i, a);
        status(s, h, a);
    } else if (tall) {
        heading(s, title(h), {MIDDLE, 58}, 42, 1080, .5f, a);
        const bool roster = h.screen == HUB_ROSTER;
        s.plate({roster ? 72.f : 128.f, 112}, {roster ? 612.f : 1152.f, 594}, a);
    } else {
        heading(s, title(h), {96, 130}, 50, 610, 0, a);
        s.paragraph({98, 186}, 21, 600, fade(STEEL, a), subtitle(h));
    }
    const int first = tall ? h.top : 0, last = tall ? std::min(h.top + int(HUB_VISIBLE), h.count) : h.count;
    for (int i = first; i < last; ++i) {
        row(s, h, i, a);
        const HubBox b = hub_box(&h, i);
        // The heading stays in sight while its rows scroll.
        const char *section = h.rows[i].section;
        for (int j = i; !section && i == first && j >= 0 && h.rows[j].item != ROW_BACK; --j) section = h.rows[j].section;
        if (tall && section) s.words({b.x - 14, b.y + b.h / 2}, 18, fade(ICE, a), s.name(section), FACE_BLOCK, 1, .5f);
    }
    if (tall && h.count > HUB_VISIBLE) {
        const float track = HUB_VISIBLE * 46.f - 4, size = track * HUB_VISIBLE / float(h.count);
        const float y = 126 + (track - size) * float(h.top) / float(h.count - HUB_VISIBLE), x = h.screen == HUB_ROSTER ? 598.f : 1134.f;
        c.box({x, 126}, {x + 6, 126 + track}, 0, fade(0x000000a0, a));
        c.box({x, y}, {x + 6, y + size}, 0, fade(STEEL, a));
    }
    if (h.screen == HUB_ROSTER) member(s, h, a);
    // A message takes the place of the note until something else is said.
    if (h.notice[0]) s.note(h.notice, h.good ? Style::GOOD : Style::BAD, 636, a);
    else s.note(hub_note(&h), Style::NOTE, 636, a);
    footer(s, f, h, a);
}
