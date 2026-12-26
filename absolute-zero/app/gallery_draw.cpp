#include "draw.h"
#include "style.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace style;

namespace {
static_assert(AFTER_DECOR + 3 <= Canvas::TEXTURES);

void card(const Style &s, const Card &item, int offset, float slide, bool chosen, float alpha)
{
    const bool middle = offset == 0;
    const float a = alpha * (middle ? 1.f : .69f);
    const float x = MIDDLE + 428 * float(offset) + 64 * slide * std::fabs(slide);
    const float w = middle ? 446.f : 300.f;
    const float y = middle ? 124.f : 176.f;
    const float left = x - w / 2, right = x + w / 2, bottom = y + w * .6f;
    const float base = bottom + (middle ? 111.f : 88.f);
    const Color edge = middle && chosen ? YELLOW : STEEL;
    auto &c = s.c;
    s.plate({left - 10, y - 10}, {right + 10, base + 10}, a, .95f);
    c.outline({left - 10, y - 10}, {right + 10, base + 10}, 2, fade(edge, a), middle && chosen ? 3 : 1);
    c.wash({left, y}, {right, bottom}, fade(0x0b2338ff, a), fade(0x050911ff, a));
    if (item.still) {
        const unsigned slot = unsigned(AFTER_DECOR + offset + 1);
        c.load(slot, item.key, &item.still->pixels[0][0], STILL_W, STILL_H, STILL_W, STILL_H);
        c.sprite(slot, {left, y}, {right, bottom}, {0, 0}, {1, 1}, fade(0xffffffff, a));
    } else s.medal({x, (y + bottom) / 2}, w * .35f, a * .65f);

    const auto &info = item.info;
    if (item.valid) {
        const auto *stage = world_stage(int(info.stage));
        const char *modes[] = {"Story", "Story", "Randomizer", "Archipelago", "Practice", "Training"};
        char time[32];
        const bool training = info.start.mode == decltype(info.start.mode)::PLAY_TRAINING;
        if (training) std::snprintf(time, sizeof time, "%u ticks", std::min(info.ticks, unsigned(CLIP_WINDOW)));
        else std::snprintf(time, sizeof time, "%.1f s", double(std::min(info.ticks, unsigned(CLIP_WINDOW))) / 30);
        c.box({right - 88, bottom - 37}, {right - 7, bottom - 7}, 3, fade(0x000000df, a));
        s.words({right - 47, bottom - 22}, 17, fade(WHITE, a), time, FACE_CLEAR, .5f);
        const float size = middle ? 30.f : 23.f;
        std::string label = training ? "Training" : *info.hero.name ? info.hero.name : "Sub-Zero";
        if (info.local) {
            label = *info.hero.name ? info.hero.name : native_fighter(info.first_kind)->name;
            label += " vs ";
            label += *info.rival.name ? info.rival.name : native_fighter(info.second_kind)->name;
        }
        const auto hero = s.name(label);
        s.words({x, bottom + size}, size, fade(edge, a), s.clip(hero, size, w - 12), FACE_PLAIN, .5f);
        std::string caption = stage ? stage->name : "Ending";
        if (info.simulation == VERSUS_REVISION) caption = std::string("Versus   /   ") + arenas[info.arena].name;
        else if (info.local) caption = "Training   /   Two players";
        if (!training) {
            caption += "   /   ";
            caption += modes[info.start.mode];
        }
        s.words({x, bottom + size * 2.1f}, middle ? 21.f : 17.f, fade(WHITE, a), s.name(caption), FACE_PLAIN, .5f);
    } else s.words({x, bottom + 35}, 22, fade(AMBER, a), s.name("Unreadable replay"), FACE_PLAIN, .5f);
    s.words({x, base - 18}, middle ? 18.f : 16.f, fade(STEEL, a), item.date, FACE_CLEAR, .5f);
}

void actions(const Style &s, const Front &f, float a)
{
    const Gallery &g = f.gallery;
    const bool danger = g.dialog == CONFIRM;
    const auto &item = g.cards[g.at];
    s.c.cover(fade(0x010408b8, a), fade(0x010408db, a));
    s.plate({342, 251}, {938, 462}, a, .98f);
    s.title({MIDDLE, 302}, 32, danger ? "Delete replay?" : "Replay", .5f, a);
    std::string line = danger ? "This recording will be permanently removed." : item.date;
    if (!danger && item.valid) line += std::string("    /    ") + item.info.version;
    s.words({MIDDLE, 344}, 19, fade(danger ? AMBER : WHITE, a), s.clip(line, 19, 530, FACE_STORY), FACE_STORY, .5f);
    s.row({376, 374}, {636, 432}, {danger ? "Cancel" : "Play", "", !g.option, false, true, true, 25}, a, f.settled, false);
    s.row({644, 374}, {904, 432}, {"Delete", "", !!g.option, false, true, true, 25}, a, f.settled, false);
}
}

void draw_gallery(Canvas &c, const Front &f, float a)
{
    const Style s{c, f.decor, f.prefs->text == TEXT_CLEAR, f.time};
    const Gallery &g = f.gallery;
    const bool pad = f.input == INPUT_PAD;
    s.title({MIDDLE, 58}, 42, "Replays", .5f, a);
    if (!g.count) {
        s.plate({236, 145}, {1044, 492}, a, .8f);
        s.medal({MIDDLE, 245}, 126, a);
        s.title({MIDDLE, 348}, 31, g.scan ? "Finding replays" : "No replays yet", .5f, a);
        const std::string key = pad ? g.pad : g.key;
        const std::string save = key == "None" || key.empty() ? "Pause during play and choose Save Replay." :
            "Press " + key + " during play or choose Save Replay from pause.";
        s.words({MIDDLE, 405}, 21, fade(WHITE, a), save, FACE_STORY, .5f);
        s.words({MIDDLE, 441}, 21, fade(STEEL, a), "Keep the last 15 seconds of gameplay here.", FACE_STORY, .5f);
    } else {
        for (int i : {-1, 1, 0}) {
            if (g.at + i >= 0 && g.at + i < g.count)
                card(s, g.cards[g.at + i], i, g.slide, g.focus == SHELF, a);
        }
        if (!*f.notice) {
            s.arrows(517, 763, 549, fade(g.focus == SHELF ? YELLOW : STEEL, a));
            s.words({MIDDLE, 549}, 22, fade(WHITE, a), std::to_string(g.at + 1) + "   /   " +
                    std::to_string(g.count), FACE_CLEAR, .5f);
        }
    }
    if (*f.notice) s.note(f.notice, f.good ? Style::GOOD : Style::BAD, 549, a);
    s.row({279, 584}, {738, 638}, {"Open Replays Folder", "", g.focus == FOLDER, false, true, true, 24}, a, f.settled, false);
    s.row({750, 584}, {1001, 638}, {"Back", "", g.focus == RETURN, false, true, true, 24}, a, f.settled, false);
    if (g.dialog != BROWSE_CLIPS && g.count) actions(s, f, a);
    if (g.dialog == ACTIONS)
        s.words({MIDDLE, 495}, 20, fade(WHITE, a), pad ? "Start to pause     /     B to quit" :
                "Space to pause     /     Esc to quit", FACE_STORY, .5f);
    const Style::Key keys[] = {{pad ? f.accept : "Enter", "Select"}, {pad ? f.back : "Esc", "Back"}};
    s.keys(keys, 2, a);
}
