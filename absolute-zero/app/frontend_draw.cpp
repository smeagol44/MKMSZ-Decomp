// The menus, drawn from a const Front. No SDL video, GPU or ImGui here.
#include "draw.h"
#include "az_version.h"
#include "style.h"
#include <algorithm>
#include <cmath>
#include <string>

using namespace style;
namespace {
// The column beside the emblem, for the short menus.
constexpr float COLUMN = 305;

void heading(const Style &s, float a, const char *title) { s.title({MIDDLE, 58}, 42, title, .5f, a); }

void rows(const Style &s, const Front &f, float a, bool centered, float size)
{
    for (int i = 0; i < f.count; ++i) {
        const Row &r = f.rows[i];
        const Box b = front_box(&f, i);
        const bool on = i == f.selected;
        s.row({b.x, b.y}, {b.x + b.w, b.y + b.h}, {r.label, r.value, on, r.steps, true, centered, size}, a, f.settled,
              on && f.picked);
    }
}

void footer(const Style &s, const Front &f, float a, const char *enter, const char *leave)
{
    const bool pad = f.input == INPUT_PAD;
    const Style::Key keys[2] = {{pad ? f.accept : "Enter", enter}, {pad ? f.back : "Esc", leave ? leave : ""}};
    s.keys(keys, leave ? 2 : 1, a);
}

bool notice(const Style &s, const Front &f, float a, float y)
{
    if (f.checking) s.note("Checking and installing resources", Style::NOTE, y, a);
    else if (f.notice[0]) s.note(f.notice, f.good ? Style::GOOD : Style::BAD, y, a);
    return f.checking || f.notice[0];
}

void rom(const Style &s, const Front &f, float a)
{
    s.c.mark(app_mark, {MIDDLE, 112}, 150, a);
    const Point p{290, 206}, q{990, 506};
    s.plate(p, q, a, .8f);
    if (f.hover) s.bar({p.x + 8, p.y + 8}, {q.x - 8, q.y - 8}, a * .8f);
    s.title({MIDDLE, 256}, 44, "Drop your ROM here", .5f, a);
    s.words({MIDDLE, 318}, 23, fade(WHITE, a), f.trilogy ? "Mortal Kombat Trilogy" : "Mortal Kombat Mythologies: Sub-Zero", FACE_STORY, .5f);
    s.words({MIDDLE, 350}, 19, fade(STEEL, a), f.trilogy ? "Nintendo 64, USA Rev. 2" : "Nintendo 64, USA release, .z64 file", FACE_STORY, .5f);
    s.words({MIDDLE, 386}, 19, fade(DIM, a), "Install once. Keep your original file wherever you like.", FACE_STORY, .5f);
    rows(s, f, a, true, 30);
    notice(s, f, a, 546);
    footer(s, f, a, "Select", f.first ? "Quit" : "Back");
}

void folder(const Style &s, float x, float y, Color tint)
{
    s.c.box({x, y - 8}, {x + 9, y - 4}, 0, tint);
    s.c.box({x, y - 5}, {x + 20, y + 8}, 0, tint);
}

void cartridge(const Style &s, float x, float y, Color tint, float a)
{
    s.c.box({x + 1, y - 8}, {x + 19, y + 8}, 0, tint);
    s.c.box({x + 5, y - 4}, {x + 15, y + 3}, 0, fade(0x12243cff, a));
    s.c.box({x + 4, y + 5}, {x + 16, y + 8}, 0, fade(0x12243cff, a));
}

void browse(const Style &s, const Front &f, float a)
{
    heading(s, a, f.picker == SCREEN_YAML ? "Choose a player YAML" : f.picker != SCREEN_HUB ? "Choose your ROM" : f.packages ? "Choose a package" : "Choose the Trilogy ROM");
    const std::string where = f.folder ? f.folder : "Places";
    s.words({MIDDLE, 112}, 19, fade(STEEL, a), s.clip(where, 19, 860, FACE_PLAIN, true), FACE_PLAIN, .5f);
    s.plate({222, 146}, {1058, 584}, a);
    const int end = std::min(f.top + int(LIST_VISIBLE), f.entry_count);
    for (int i = f.top; i < end; ++i) {
        const Entry &e = f.entries[i];
        const Box b = front_box(&f, i);
        const bool on = i == f.selected;
        const float x = b.x + 56, y = b.y + b.h / 2;
        if (on) {
            s.bar({b.x, b.y + 1}, {b.x + b.w, b.y + b.h - 1}, a);
            s.medal({b.x + 26, y}, 38, a);
        }
        const Color tint = fade(on ? YELLOW : e.path && !e.folder ? WHITE : STEEL, a), icon = fade(on ? YELLOW : DIM, a);
        if (!e.path) {
            // Up, or left on the first list, which leads back to the menu.
            if (f.folder) s.c.triangle({x + 10, y - 8}, {x + 20, y + 7}, {x, y + 7}, icon);
            else s.c.triangle({x + 2, y}, {x + 17, y - 9}, {x + 17, y + 9}, icon);
        } else if (e.folder) folder(s, x, y, icon);
        else cartridge(s, x, y, icon, a);
        s.words({x + 36, y}, 22, tint, s.clip(e.name ? e.name : "", 22, b.w - 130), FACE_PLAIN);
    }
    if (f.entry_count > LIST_VISIBLE) {
        const float track = LIST_VISIBLE * 44.f, size = track * LIST_VISIBLE / float(f.entry_count);
        const float y = 168 + (track - size) * float(f.top) / float(f.entry_count - LIST_VISIBLE);
        s.c.box({1041, 168}, {1047, 168 + track}, 0, fade(0x000000a0, a));
        s.c.box({1041, y}, {1047, y + size}, 0, fade(STEEL, a));
    }
    if (f.folder && f.entry_count == 1 && !f.notice[0])
        s.words({MIDDLE, 340}, 21, fade(STEEL, a),
                f.picker == SCREEN_YAML ? "No folders or player YAML files here" : f.picker == SCREEN_HUB && f.packages ? "No folders or .soul files here" : "No folders or .z64 files here", FACE_STORY, .5f);
    notice(s, f, a, 628);
    footer(s, f, a, "Open", "Back");
}

void page(const Style &s, const Front &f, float a)
{
    static const char *const names[PAGE_COUNT] = {"Video", "Audio", "Controls", "Gameplay"};
    heading(s, a, names[f.screen - SCREEN_PAGE]);
    const Box last = front_box(&f, f.count - 1);
    s.plate({150, 98}, {1130, std::max(last.y + last.h + 14, 240.f)}, a, f.behind == SCREEN_PAUSE ? .6f : .74f);
    rows(s, f, a, false, std::min(27.f, last.h * .72f));
    const auto &row = f.rows[f.selected];
    if (!notice(s, f, a, 634)) {
        const std::string text = front_note(&f);
        if (row.item == ITEM_SETTING) s.note(text, Style::NOTE, 634, a);
        else if (f.screen == SCREEN_PAGE + PAGE_GAME && f.behind != SCREEN_PAUSE)
            s.note("Difficulty, rules and fighting controls belong to Story and Randomizer: Play, then Settings.", Style::NOTE, 634, a);
    }
    footer(s, f, a, row.item == ITEM_SETTING ? "Change" : "Select", "Back");
}

void binds(const Style &s, const Front &f, float a)
{
    constexpr float KEY = 690, BUTTON = 940;
    const bool pad = f.input == INPUT_PAD;
    s.title({MIDDLE, 40}, 36, f.second_bindings ? "P2 keys and buttons" : "P1 keys and buttons", .5f, a);
    s.plate({170, 74}, {1110, 600}, a);
    s.words({KEY, 94}, 18, fade(pad ? DIM : ICE, a), s.name("Keyboard"), FACE_BLOCK, .5f, 1);
    s.words({BUTTON, 94}, 18, fade(pad ? ICE : DIM, a), s.name("Gamepad"), FACE_BLOCK, .5f, 1);
    for (int i = 0; i < f.count; ++i) {
        const auto &row = f.rows[i];
        const Box b = front_box(&f, i);
        const bool on = i == f.selected;
        const float y = b.y + b.h / 2;
        s.row({b.x, b.y}, {b.x + b.w, b.y + b.h}, {row.label, "", on, false, true, false, 22}, a, f.settled, on && f.picked);
        if (row.item != ITEM_BIND) continue;
        if (on && f.waiting > 0) {
            // It blinks while it waits.
            if (std::fmod(f.time, .6) < .4)
                s.words({(KEY + BUTTON) / 2, y}, 20, fade(YELLOW, a), s.name("Press a key or a button"), FACE_PLAIN, .5f);
            continue;
        }
        s.words({KEY, y}, 19, fade(on ? YELLOW : pad ? DIM : WHITE, a), s.name(row.value), FACE_PLAIN, .5f);
        s.words({BUTTON, y}, 19, fade(on ? YELLOW : pad ? WHITE : DIM, a), s.name(row.button), FACE_PLAIN, .5f);
    }
    if (!notice(s, f, a, 640)) s.note("The left stick also moves. Esc and Start open the menu", Style::NOTE, 640, a);
    footer(s, f, a, "Assign", "Back");
}

const char *chosen_name(const Front &f, int i)
{
    const unsigned pick = i ? f.practice.enemy : f.practice.hero;
    const Roster *r = f.hub->tale.roster;
    return pick < native_count ? natives[pick].name :
           r && pick - native_count < r->ready ? r->member[pick - native_count].file.name : "Unavailable";
}

void lobby(const Style &s, const Front &f, float a)
{
    const auto &r = f.prefs->versus.value;
    const Arena &arena = stages[r[V_ARENA]];
    s.title({70,51},43,"Versus",0,a);
    s.words({1206,51},21,fade(ICE,a),s.name("Local   /   Two players"),FACE_BLOCK,1,1.2f);
    s.plate({58,88},{744,618},a);
    rows(s, f, a, false, 21);
    s.plate({768,88},{1220,618},a);
    const float x = 994;
    s.words({x,134},29,fade(WHITE,a),s.name(arena.name),FACE_ITALIC,.5f);
    const Color hue[] = {ICE, GREEN, AMBER};
    const Color color = fade(hue[r[V_ARENA]],a);
    s.c.wash({794,173},{1194,339},fade(0x07111dff,a),fade(0x1c3147ff,a));
    for (int i = 0; i < arena.decks; i++) {
        const auto &p = arena.floor[i];
        float y = 295+p.y*.36f;
        s.c.box({x+p.left*.245f,y},{x+p.right*.245f,y+9},0,color);
        s.c.box({x+p.left*.245f+7,y+9},{x+p.right*.245f-7,y+14},0,fade(STEEL,a*.55f));
    }
    if (r[V_TRAPS]) for (int i=0; i<arena.traps; i++) {
        float h = x + .245f*arena.hammer[i], y = 222 + 16*std::sin(float(f.time*2.4+i*2));
        s.c.box({h-6,173},{h+6,y},0,fade(STEEL,a));
        s.c.box({h-17,y},{h+17,y+24},1,fade(RUST,a));
        s.c.box({h-17,y+20},{h+17,y+24},0,fade(AMBER,a));
    }
    for (int i = 0; i < 2; i++) {
        const float at = x + (i ? 1 : -1)*arena.spawn*.245f;
        s.c.triangle({at-7,277},{at+7,277},{at,287},fade(i ? AMBER : ICE,a));
        s.words({at,259},18,fade(i ? AMBER : ICE,a),i ? "P2" : "P1",FACE_BLOCK,.5f);
    }
    s.paragraph({800,371},22,388,fade(WHITE,a),!r[V_TRAPS] && arena.decks == 1 ?
                "An uninterrupted fighting floor. All overhead hazards are disabled." : arena.description);
    s.c.line({800,448},{1188,448},fade(STEEL,a*.45f),1);
    s.words({800,481},19,fade(ICE,a),s.name("Victory"),FACE_BLOCK,0,1.5f);
    const char *win[] = {"Win the required rounds. Tied rounds replay.",
                         "Last stock wins. At time, stocks count first, then health.",
                         "Most knockouts at time wins. Equal scores draw."};
    s.paragraph({800,522},21,384,fade(WHITE,a),win[r[V_MODE]]);
    if (!notice(s,f,a,642)) s.note(f.rows[f.selected].item == ITEM_DEVICE ?
        "Assign a pad or choose Keyboard for both players." :
        "Left or right to change. Choose fighters when ready.",Style::NOTE,642,a);
    footer(s,f,a,"Select","Play menu");
}

void selection(const Style &s, const Front &f, float a)
{
    heading(s,a,"Choose fighters");
    s.title({640,341},46,"VS",.5f,a);
    for (int i = 0; i < 2; i++) {
        const unsigned pick = i ? f.practice.enemy : f.practice.hero;
        const RosterMember *m = f.portrait[i];
        const float x = i ? 931 : 349;
        Color tone = fade(i ? AMBER : ICE,a), ink = fade(WHITE,a);
        s.plate({x-240,104},{x+240,605},a,.84f);
        s.c.box({x-228,111},{x+228,115},0,tone);
        s.words({x-210,146},22,tone,i ? "P2" : "P1",FACE_BLOCK);
        s.words({x+210,146},18,fade(STEEL,a),s.clip(f.device[i],18,330),FACE_PLAIN,1);
        s.words({x,199},34,ink,s.clip(s.name(chosen_name(f,i)),34,355,FACE_ITALIC),FACE_ITALIC,.5f,1);
        const float glow = .1f + .04f*std::sin(float(f.time*3));
        s.c.disc({x,333},101,fade(tone,glow));
        s.c.ellipse({x,434},100,11,fade(0x000000aa,a));
        if (m && m->width && m->height) {
            unsigned slot = i ? OPPONENT : PLAYER;
            s.c.load(slot,m->key,m->portrait,PORTRAIT_SIDE,PORTRAIT_SIDE,m->width,m->height);
            const float zoom = std::min(205.f/m->height,245.f/m->width), w=m->width*zoom/2;
            const float u = float(m->width)/PORTRAIT_SIDE;
            s.c.crisp(true);
            s.c.sprite(slot,{x-w,433-m->height*zoom},{x+w,433},{i ? u : 0,0},{i ? 0 : u,float(m->height)/PORTRAIT_SIDE},fade(0xffffffff,a));
            s.c.crisp(false);
        } else s.medal({x,333},106,a);
        if (!f.ready[i]) for (int side : {-1,1}) {
            float tx = x + side*188;
            s.c.triangle({tx,316},{tx,346},{tx + side*17,331},tone);
        }
        std::string move;
        if (pick >= native_count && m && m->guides) move = std::string(m->guide[0].title) + "   " + m->guide[0].command;
        else if (pick == 0) move = "Ice blast   /   Down, forward, LP";
        else if (pick < native_count && native_count_moves(natives[pick].kind,false))
            move = std::string(native_move(natives[pick].kind,0)->name) + "   /   Run + HP";
        else move = "Uppercut   /   Down + HP";
        s.words({x,472},20,ink,s.clip(move,20,416,FACE_STORY),FACE_STORY,.5f);
        if (f.ready[i]) s.bar({x-224,512},{x+224,570},a);
        s.words({x,541},24,f.ready[i] ? fade(YELLOW,a) : tone,
                s.name(f.ready[i] ? "Ready" : pick < native_count ? "Mythologies" : "S.O.U.L."),FACE_BLOCK,.5f,1);
    }
    s.note("Left or right to browse. Up or down to skip five. Low punch confirms. Low kick cancels.",Style::NOTE,642,a);
    footer(s,f,a,"Ready","Arena and rules");
}

void game_menu(const Style &s, const Front &f, float a)
{
    const bool leaving = f.screen == SCREEN_LEAVE;
    const Box last = front_box(&f, f.count - 1);
    if (f.practice.active && !leaving) {
        if (f.practice.moves) {
            heading(s, a, chosen_name(f, f.practice.second_moves));
            s.plate({188, 103}, {1092, last.y + last.h + 14}, a, .85f);
            rows(s, f, a, false, 23);
            s.note("Forward follows your facing. Use Turn after crossing sides.", Style::NOTE, 643, a);
            footer(s, f, a, "Back", "Back");
            return;
        }
        if (f.versus) {
            heading(s,a,!f.result ? "Versus" : f.result == 5 ? "Player 1 wins" : f.result == 6 ? "Player 2 wins" : "Draw");
            s.words({640,109},23,fade(WHITE,a),std::to_string(f.score[0])+"    /    "+std::to_string(f.score[1]),FACE_BLOCK,.5f);
            s.plate({292,132},{988,last.y+last.h+12},a,.86f);
            rows(s,f,a,false,24);
            if (!notice(s,f,a,642)) s.note(arenas[f.prefs->versus.value[V_ARENA]].name,Style::NOTE,642,a);
            footer(s,f,a,"Select", f.result ? nullptr : "Resume");
            return;
        }
        heading(s, a, "Training");
        s.plate({292, 84}, {988, last.y + last.h + 12}, a, .85f);
        rows(s, f, a, false, f.count > 15 ? 20 : 23);
        const Row &row = f.rows[f.selected];
        if (!notice(s, f, a, 643)) {
            std::string hint = "Left or right to change. Resume to apply.";
            if ((row.item == ITEM_LESSON && row.number == 0 && native_count_moves(f.practice.lesson.hero, false)) ||
                row.item == ITEM_NATIVE_MOVES)
                hint = "Choose Move list for standing specials and close combos.";
            else if (row.item == ITEM_DEVICE) hint = "Left or right to assign. Choose Keyboard twice to share.";
            else if (row.item == ITEM_DROP) hint = "Select to place the item. Use it within reach.";
            else if (row.item == ITEM_QUICK) hint = "Restart the fight with these fighters and settings.";
            else if (row.item == ITEM_DEFAULT_TRAINING) hint = "Restore Sub-Zero, Monk and all defaults.";
            else if (f.practice.hits && !row.steps)
                hint = "Last combo    " + std::to_string(f.practice.hits) + " hits    " + std::to_string(f.practice.xp) + " XP";
            s.note(hint, Style::NOTE, 643, a);
        }
        footer(s, f, a, row.item == ITEM_LESSON ? "Change" : "Select", "Resume");
        return;
    }
    s.plate({400, 166}, {880, last.y + last.h + 24}, a, .8f);
    s.title({MIDDLE, 220}, 46, leaving ? (f.leave_label ? "Leave" : "Main menu") : "Paused", .5f, a);
    if (leaving)
        s.words({MIDDLE, 270}, 19, fade(STEEL, a), f.leave_text ? f.leave_text : "Progress since your last save will be lost.", FACE_STORY, .5f);
    rows(s, f, a, true, 30);
    footer(s, f, a, "Select", leaving ? "Back" : "Resume");
}

void editor(const Style &s, const Front &f, float a)
{
    const char *title = f.screen == SCREEN_YAML_GAME ? "Game settings" : f.screen == SCREEN_YAML_COMMON ? "Shared options" :
                        f.screen == SCREEN_YAML_TRAPS ? "Traps and DeathLink" : "Archipelago";
    heading(s, a, title);
    for (int i = 0; i < f.count; ++i) {
        const Row &r = f.rows[i];
        const Box b = front_box(&f, i);
        const bool exact = r.item == ITEM_FIELD && (!r.steps || f.editing);
        std::string value;
        if (r.item == ITEM_PRESET) value = sheet_preset_name(f.preset);
        if (r.item == ITEM_FIELD) {
            value = sheet_value(f.player, r.number);
            if (value.empty() || value == "[]" || value == "{}") value = "None";
            if (r.steps && (value.front() == '{' || value.front() == '[')) value = "Weighted";
            if (r.steps) std::replace(value.begin(), value.end(), '_', ' ');
        }
        const bool on = i == f.selected;
        s.row({b.x, b.y}, {b.x + b.w, b.y + b.h}, {s.name(r.label), value, on, r.steps, true, false, 23, exact}, a, f.settled, on && f.picked);
    }
    const Row &row = f.rows[f.selected];
    const bool field = row.item == ITEM_FIELD;
    const auto *o = field ? sheet_option(row.number) : nullptr;
    s.plate({786, 110}, {1208, 572}, a, .85f);
    s.words({823, 151}, 17, fade(ICE, a), "PLAYER YAML", FACE_PLAIN);
    s.title({823, 202}, 28, row.label, 0, a);
    s.paragraph({823, 253}, 21, 348, fade(WHITE, a), front_note(&f), FACE_STORY);
    if (o && row.steps) {
        std::string choices;
        if (o->choices[0]) {
            for (int i = 0; i <= o->high; ++i) {
                if (i) choices += "  /  ";
                choices += o->choices[i];
            }
        } else choices = std::to_string(o->low) + "  -  " + std::to_string(o->high);
        s.paragraph({823, 371}, 18, 348, fade(ICE, a), choices, FACE_PLAIN);
    }
    if (f.editing) {
        std::string input(f.draft);
        const auto left = s.clip(input.substr(0, f.caret), 19, 305, FACE_PLAIN, true);
        const auto right = s.clip(input.substr(f.caret), 19, 330 - s.measure(left, 19));
        s.words({823, 460}, 19, fade(YELLOW, a), left + "|" + right);
        s.words({823, 515}, 16, fade(STEEL, a), f.replace ? "Type to replace or move to edit" : "Enter to apply, Esc to discard");
    } else if (field) {
        const std::string value = sheet_value(f.player, row.number);
        s.words({823, 455}, 19, fade(YELLOW, a), s.clip(value, 19, 345));
        s.paragraph({823, 497}, 17, 350, fade(STEEL, a), row.steps ? "Left and right change the value. Select to enter YAML." :
                    "Select to type or paste a value.", FACE_PLAIN);
    } else {
        s.words({823, 467}, 18, fade(STEEL, a), "Connect under Play, Archipelago");
        s.words({823, 514}, 23, fade(YELLOW, a), sheet_value(f.player, Y_NAME));
    }
    if (!notice(s, f, a, 635) && f.screen == SCREEN_YAML)
        s.note("Choose a preset or change individual options, then export a file for your host", Style::NOTE, 635, a);
    footer(s, f, a, f.editing ? "Apply" : field ? "Edit" : "Select", f.editing ? "Cancel" : "Back");
}

void front_door(const Style &s, const Front &f, float a)
{
    if (f.brand > 0) {
        const float b = steps(f.brand);
        s.c.mark(app_mark, {COLUMN, 150}, 196, b);
        s.title({COLUMN, 294}, 53, "Absolute Zero", .5f, b);
        s.c.wash({COLUMN - 220, 331}, {COLUMN + 220, 333}, fade(STEEL, b * .8f), fade(0x2c506eff, b * .8f));
        if (f.screen == SCREEN_MAIN) s.words({COLUMN, 356}, 16, fade(DIM, b), AZ_VERSION, FACE_PLAIN, .5f);
    }
    rows(s, f, a, true, 32);
    if (!notice(s, f, a, 636)) s.note(front_note(&f), Style::NOTE, 636, a);
    footer(s, f, a, "Select", f.screen == SCREEN_MAIN ? nullptr : "Back");
}
}

void draw_front_end(Canvas &c, const Front &f)
{
    if (f.screen == SCREEN_GAME) {
        if (f.curtain > 0) c.cover(fade(0x000000ff, f.curtain), fade(0x000000ff, f.curtain));
        return;
    }
    const Style s{c, f.decor, f.prefs->text == TEXT_CLEAR, f.time};
    const float a = f.picked ? 1 : steps(f.shown);
    const bool page_ = f.screen >= SCREEN_PAGE && f.screen < SCREEN_BINDS;
    // The picture settings can be judged on the game behind them.
    if (f.behind == SCREEN_PAUSE) c.cover(f.screen == SCREEN_PAGE + PAGE_VIDEO ? 0x02060e60 : 0x02060eb0, 0x02060ec8);
    else {
        c.cover(0x000000ff, 0x000000ff);
        const bool busy = f.screen == SCREEN_VERSUS || f.screen == SCREEN_SELECT || f.screen == SCREEN_REPLAYS || page_ || front_editor(&f) || f.screen == SCREEN_BINDS || f.screen == SCREEN_BROWSE || f.screen == SCREEN_ROM ||
                          (f.screen == SCREEN_HUB && (hub_scrolls(f.hub) || f.hub->screen == HUB_MAP));
        s.wall(steps(f.backdrop), busy ? .55f : 1);
    }
    switch (f.screen) {
    case SCREEN_ROM: rom(s, f, a); break;
    case SCREEN_BROWSE: browse(s, f, a); break;
    case SCREEN_MAIN:
    case SCREEN_PLAY:
    case SCREEN_EXTRAS: front_door(s, f, a); break;
    case SCREEN_VERSUS: lobby(s, f, a); break;
    case SCREEN_SELECT: selection(s, f, a); break;
    case SCREEN_REPLAYS: draw_gallery(c, f, a); break;
    case SCREEN_YAML:
    case SCREEN_YAML_GAME:
    case SCREEN_YAML_TRAPS:
    case SCREEN_YAML_COMMON: editor(s, f, a); break;
    case SCREEN_HUB: draw_hub(c, *f.hub, f, a); break;
    case SCREEN_OPTIONS:
        s.title({96, 130}, 50, "Options", 0, a);
        rows(s, f, a, false, 30);
        notice(s, f, a, 636);
        footer(s, f, a, "Select", "Back");
        break;
    case SCREEN_BINDS: binds(s, f, a); break;
    case SCREEN_PAUSE:
    case SCREEN_LEAVE: game_menu(s, f, a); break;
    case SCREEN_SPLASH: c.mark(byward_mark, {MIDDLE, 360}, 232, f.splash); break;
    default:
        if (page_) page(s, f, a);
        break;
    }
}
