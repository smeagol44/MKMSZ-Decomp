// The menus of Story, Randomizer, Archipelago and S.O.U.L., drawn from a const
// Hub.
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
    const bool line = h.typing && h.field == FIELD_SAY && *h.say;
    const Style::Key keys[2] = {{pad ? f.accept : "Enter", line ? "Send" : h.typing ? "Done" : map ? "Enter the stage" : "Select"},
                                {pad ? f.back : "Esc", h.typing ? "Done" : "Back"}};
    s.keys(keys, 2, a);
}

// One long line, of which the end is in sight.
void say(const Style &s, const Hub &h, const std::string &text, const HubBox &b, float a)
{
    const bool on = h.selected == 0;
    s.c.box({b.x, b.y}, {b.x + b.w, b.y + b.h}, 0, fade(0x02060ed0, a));
    s.c.outline({b.x, b.y}, {b.x + b.w, b.y + b.h}, 0, fade(on ? 0xc9963aff : 0x6d87a4a0, a), 1.6f);
    s.words({b.x + 16, b.y + b.h / 2}, 20, fade(on ? YELLOW : ICE, a), s.name("Say"), FACE_BLOCK);
    const float left = b.x + 78;
    if (text.empty() && !h.typing) s.words({left, b.y + b.h / 2}, 20, fade(DIM, a), "...", FACE_CLEAR);
    else s.words({left, b.y + b.h / 2}, 20, fade(WHITE, a), s.clip(text, 20, b.x + b.w - left - 16, FACE_CLEAR, true), FACE_CLEAR);
}

void row(const Style &s, const Hub &h, int i, float a)
{
    char label[AP_TEXT], value[AP_TEXT];
    hub_row_text(&h, i, label, sizeof label, value, sizeof value);
    const HubBox b = hub_box(&h, i);
    const bool map = h.screen == HUB_MAP, tall = hub_scrolls(&h);
    if (h.rows[i].item == ROW_TEXT && h.rows[i].choice == FIELD_SAY) {
        say(s, h, value, b, a);
        return;
    }
    // Servers tell large letters from small ones in names and passwords.
    const HubItem item = h.rows[i].item;
    const bool exact = item == ROW_TEXT || item == ROW_SEAT || (item == ROW_SIT && h.screen == HUB_NET);
    // They can be long as well.
    const std::string word = item == ROW_SEAT ? label : s.name(label), name = tall ? s.clip(word, 25, b.w * .5f - 64, FACE_ITALIC) : word;
    s.row({b.x, b.y}, {b.x + b.w, b.y + b.h},
          {name, map ? "" : value, i == h.selected, hub_row_steps(&h, i) && !h.typing, hub_row_open(&h, i), false,
           map ? 22.f : tall ? 25.f : 30.f, exact}, a, h.settled, false);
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
    else if (n.cleared || here || n.locked)
        s.words({right, b.y + 25}, 16, fade(n.cleared ? GREEN : n.locked ? AMBER : STEEL, a),
                s.name(n.cleared ? "Cleared" : n.locked ? "Locked" : "Last visited"), FACE_PLAIN, 1);
    // What has been found, as a bar of one piece for each place.
    s.gauge({x + 2, b.y + 56}, {right - 2, b.y + 66}, n.found, std::max(n.places, 1u), a);
    char text[48];
    std::snprintf(text, sizeof text, "%u of %u found", n.found, n.places);
    s.words({x, b.y + 92}, 19, fade(WHITE, a), s.name(text));
    if (n.found == n.places) std::snprintf(text, sizeof text, "Nothing left here");
    else if (n.locked) std::snprintf(text, sizeof text, "Not open yet");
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
    // In a multiworld new lives come with the next stage.
    const bool over = h.run.over && !h.linked;
    const int lives = h.run.over ? 0 : h.run.lives + 1;
    char text[200], powers[32] = "";
    if (h.rules.value[CHOICE_POWERS]) std::snprintf(powers, sizeof powers, "%d of %d powers     ", h.run.powers, POWERS);
    std::snprintf(text, sizeof text, "%u of %u places     %s%d %s     %d continues     %u:%02u", hub_found(&h),
                  h.plan.count, powers, lives, lives == 1 ? "life" : "lives", h.run.continues, minutes / 60, minutes % 60);
    s.words({MIDDLE, 452}, 21, fade(WHITE, a), s.name(text), FACE_PLAIN, .5f);
    const char *line = h.run.won ? "This run is finished" : over ? "This run is over" : nullptr;
    char need[120];
    if (h.linked && h.lobby) {
        const bool all = h.lobby->seat.rules.goal == AP_GOAL_ALL_STAGES;
        line = seat_won(&h.lobby->seat) ? "You have reached your goal" : h.run.over ? "Out of continues. The next stage begins with new lives" : nullptr;
        char stages[48] = "";
        if (all) std::snprintf(stages, sizeof stages, " and clear every stage (%u of %d)", seat_cleared(&h.lobby->seat), CLEAR_COUNT);
        if (!line && h.plan.required_powers > 0)
            std::snprintf(need, sizeof need, "Goal: defeat Shinnok%s. The end of Fortress opens with %d powers", stages, h.plan.required_powers);
        else if (!line) std::snprintf(need, sizeof need, "Goal: defeat Shinnok%s", stages);
        if (!line) line = need;
        s.words({MIDDLE, 484}, 19, fade(seat_won(&h.lobby->seat) ? GREEN : h.run.over ? AMBER : STEEL, a), line, FACE_STORY, .5f);
        return;
    }
    if (!line && h.plan.required_powers > 0) {
        std::snprintf(need, sizeof need, "The end of Fortress opens with %d of the powers", h.plan.required_powers);
        line = need;
    }
    if (line) s.words({MIDDLE, 484}, 19, fade(h.run.won ? GREEN : over ? AMBER : STEEL, a), line, FACE_STORY, .5f);
}

// Who is there, beside the room's rows.
void players(const Style &s, const Hub &h, float a)
{
    const Client &k = h.lobby->link.client;
    const float left = 672, top = 196, right = 1206, bottom = 594, x = left + 40, width = right - left - 80;
    s.parchment(DECOR_SHEET, {left, top}, {right, bottom}, a);
    const Color ink = fade(INK, a), pale = fade(0x4d4434ff, a);
    float y = top + 46;
    s.words({x, y}, 26, ink, s.name("Players"), FACE_ITALIC, 0, .6f);
    y += 38;
    unsigned shown = 0, all = 0;
    for (unsigned i = 0; i < k.player_count; ++i) all += !k.players[i].group && k.players[i].slot > 0;
    for (unsigned i = 0; i < k.player_count; ++i) {
        const ApPlayer &p = k.players[i];
        if (p.group || p.slot <= 0) continue;
        if (y > bottom - 72 && all - shown > 1) {
            s.words({x, y}, 18, pale, "and " + std::to_string(all - shown) + " more", FACE_STORY);
            break;
        }
        const bool me = p.slot == k.slot;
        s.words({x, y}, 19, me ? fade(RUST, a) : ink, s.clip(client_player(&k, p.slot), 19, width * .42f, FACE_CLEAR), FACE_CLEAR);
        s.words({x + width, y}, 17, pale, s.clip(p.game, 17, width * .55f, FACE_CLEAR), FACE_CLEAR, 1);
        y += 27;
        ++shown;
    }
    if (!all) s.paragraph({x, y}, 20, width, pale, "The other players are listed here once you were online.");
}

void messages(const Style &s, const Hub &h, float a)
{
    static const Color tints[] = {WHITE, ICE, YELLOW, STEEL, STEEL, GREEN, AMBER};
    const Client &k = h.lobby->link.client;
    const unsigned all = std::min(k.line_count, unsigned(AP_LINES)), back = std::min(h.back, all > HUB_LINES ? all - HUB_LINES : 0);
    s.plate({88, 100}, {1192, 516}, a);
    if (!all) s.words({MIDDLE, 300}, 21, fade(DIM, a), "Nothing was said yet.", FACE_STORY, .5f);
    const unsigned rows = std::min(all, unsigned(HUB_LINES));
    for (unsigned i = 0; i < rows; ++i) {
        const ApLine &line = k.line[(k.line_count - back - rows + i) % AP_LINES];
        s.words({108, 122 + 23.3f * float(i)}, 17, fade(tints[line.kind], a), s.clip(line.text, 17, 1052, FACE_CLEAR), FACE_CLEAR);
    }
    if (back) s.words({1180, 86}, 16, fade(STEEL, a), std::to_string(back) + " newer", FACE_CLEAR, 1);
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

// The character that the screen is about. One that was looked at earlier isn't.
const RosterMember *subject(const Hub &h)
{
    return h.screen == HUB_MEMBER || (h.screen == HUB_SURE && h.up[HUB_SURE] == HUB_MEMBER) ? hub_target(&h) : nullptr;
}

std::string title(const Hub &h)
{
    const RosterMember *who = subject(h);
    if (who) {
        const std::string name = who->file.name;
        return h.screen == HUB_MEMBER ? name : h.sure == HUB_DELETE ? "Delete " + name + "?" : "Import " + name + " again?";
    }
    const SeatEntry *seat = h.lobby && h.seat < int(h.lobby->count) ? &h.lobby->entry[h.seat] : nullptr;
    switch (h.screen) {
    case HUB_HOME: return "Randomizer";
    case HUB_TALE: return "Story";
    case HUB_SOUL: return "S.O.U.L.";
    case HUB_MAP: return "Choose a stage";
    case HUB_NEW: return "New run";
    case HUB_RULES: return "Rules of new runs";
    case HUB_REPLACE: return "Replace your run?";
    case HUB_NET: return "Archipelago";
    case HUB_JOIN: return h.up[HUB_JOIN] == HUB_ROOM ? "Server address" : "New connection";
    case HUB_WAIT: return "Connecting";
    case HUB_SEATS: return "Sessions";
    case HUB_SEAT: return seat && !seat->damaged ? seat->name : "Damaged session";
    case HUB_ROOM: return "Multiworld";
    case HUB_HINTS: return "Hints";
    case HUB_TALK: return "Messages";
    case HUB_SURE: return h.sure == HUB_RELEASE ? "Release your items?" : h.sure == HUB_COLLECT ? "Collect your items?" : h.sure == HUB_PLAIN ? "Connect without encryption?" : "Delete this session?";
    case HUB_SETTINGS: return h.linked ? "Archipelago settings" : h.story ? "Story settings" : "Randomizer settings";
    case HUB_ROSTER: return hub_manages(&h) ? "Manage characters" : h.linked ? "Character for Archipelago" : h.story ? "Character for the story" : "Character for the Randomizer";
    case HUB_IMPORT: return "Import character";
    default: return "";
    }
}

const char *subtitle(const Hub &h)
{
    const RosterMember *who = subject(h);
    if (who && h.screen == HUB_MEMBER) return origin(*who);
    if (who) {
        if (h.sure != HUB_DELETE) return "The new copy has none of your changes. The changed package moves to the folder characters-kept.";
        return roster_guarded(who) ? "The package moves to the folder characters-kept, so nothing of it is lost."
                                   : "The package is deleted. An import from ROM brings the fighter back.";
    }
    static char text[SEAT_SERVER + 96];
    const SeatEntry *seat = h.lobby && h.seat < int(h.lobby->count) ? &h.lobby->entry[h.seat] : nullptr;
    switch (h.screen) {
    case HUB_HOME: return "Eight open stages. Keys, powers and items lie somewhere else each time.";
    case HUB_TALE: return "The original campaign, from Temple to Fortress.";
    case HUB_NET: return "One world of many. What you find belongs to other players, and what you need lies in their games.";
    case HUB_JOIN: return h.up[HUB_JOIN] == HUB_ROOM ? "The session stays the same." : "The multiworld must be running on a server.";
    case HUB_WAIT:
    case HUB_ROOM: return h.state;
    case HUB_SEAT:
        if (!seat) return "";
        if (seat->damaged) return "Its file can't be read. It stays as it is until you delete it.";
        std::snprintf(text, sizeof text, "%s.  %u of %u places found.%s", seat->server, seat->found, unsigned(PLACES_WITH_CLEARS), seat->won ? " Goal reached." : "");
        return text;
    case HUB_SURE:
        return h.sure == HUB_RELEASE ? "Every item that still lies in your world goes to its owner now. You can't take that back."
             : h.sure == HUB_COLLECT ? "Every item of yours comes in now, wherever it lies. You can't take that back."
             : h.sure == HUB_PLAIN   ? "The server offers no encrypted connection. Others on the way could read all that is sent, the password too."
                                     : "What you have found and your inventory are lost. The server still knows which places you emptied.";
    case HUB_SOUL: return "Characters are your own files. Every mode under Play can use them.";
    case HUB_REPLACE: return "You have a run that isn't finished. A new one takes its place.";
    case HUB_IMPORT: return "Every mode under Play can use the installed characters.";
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
        if (h.linked && h.lobby) {
            const bool on = hub_online(&h);
            const std::string text = s.clip(h.lobby->seat.name + std::string("   ") + (on ? h.lobby->seat.server : h.state), 18, 1000, FACE_CLEAR);
            const float w = s.measure(text, 18, FACE_CLEAR) / 2;
            s.words({MIDDLE + 10, 82}, 18, fade(on ? STEEL : AMBER, a), text, FACE_CLEAR, .5f);
            c.disc({MIDDLE - w - 6, 82}, 5, fade(on ? GREEN : AMBER, a));
        } else s.words({MIDDLE, 82}, 18, fade(STEEL, a), s.name("Seed  ") + h.rules.seed, FACE_BLOCK, .5f, 1);
        for (int i = 0; i < WORLD_STAGES; ++i) card(s, h, i, a);
        status(s, h, a);
    } else if (tall) {
        heading(s, title(h), {MIDDLE, 58}, 42, 1080, .5f, a);
        const bool roster = h.screen == HUB_ROSTER;
        s.plate({roster ? 72.f : 128.f, 112}, {roster ? 612.f : 1152.f, 594}, a);
    } else if (h.screen == HUB_TALK) {
        heading(s, title(h), {MIDDLE, 58}, 42, 1080, .5f, a);
        if (h.lobby) messages(s, h, a);
    } else if (h.screen == HUB_ROOM) {
        heading(s, title(h), {96, 100}, 50, 610, 0, a);
        s.words({98, 158}, 20, fade(hub_online(&h) ? GREEN : AMBER, a), s.clip(subtitle(h), 20, 1080, FACE_STORY), FACE_STORY);
        if (h.lobby) players(s, h, a);
    } else {
        if (h.screen == HUB_SEAT) s.letters({96, 130}, 44, {fade(WHITE, a), fade(STEEL, a), 0, 0, fade(0x000000ff, a), {2, 2.5f}}, s.clip(title(h), 44, 1000, FACE_STORY), FACE_STORY);
        else heading(s, title(h), {96, 130}, 50, 610, 0, a);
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
    else {
        char text[AP_TEXT * 2];
        hub_detail(&h, text, sizeof text);
        s.note(text, Style::NOTE, 636, a);
    }
    footer(s, f, h, a);
}
