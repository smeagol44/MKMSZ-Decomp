#include "draw.h"
#include "style.h"
#include <algorithm>

void load_scenery(Canvas &c, const TempleView &temple)
{
    c.load(SCENERY, 0, temple.atlas, ATLAS_SIDE, ATLAS_SIDE, ATLAS_SIDE, ATLAS_SIDE);
}

void add_quad(std::vector<Corner> &corners, const TempleView &temple, unsigned quad, float unit)
{
    for (auto &p : temple.quads[quad].p)
        corners.push_back({{640+unit*p.x,360+unit*p.y},(p.u+.5f)/ATLAS_SIDE,(p.v+.5f)/ATLAS_SIDE,p.tint});
}

static void local_hud(Canvas &c, const Frame &f, const Settings &look)
{
    using namespace style;
    Style s{c, nullptr, look.text == TEXT_CLEAR, 0};
    const auto &q = *f.stage->queue;
    const Point window = c.window();
    const Shape shape = picture_shape(&look, window.x, window.y);
    const float scale = std::max(1280/window.x, 720/window.y);
    for (unsigned i = 0; i < 2; i++) {
        const auto &r = f.players[i];
        const Color tint = i ? AMBER : ICE;
        const float x = i ? 1214 : 66, sign = i ? -1.f : 1.f;
        auto bar = [&](float y, float height, float length, Color color) {
            const float end = x + sign * length;
            c.box({std::min(x,end),y}, {std::max(x,end),y + height}, 1, color);
        };
        bar(21, 65, 468, 0x050e1ce8);
        bar(21, 2, 468, tint);
        bar(57, 16, 468, 0x44212aff);
        if (r.full) bar(57, 16, 468.f * std::min(r.hp,r.full) / r.full, r.impact ? WHITE : tint);
        bar(77, 6, 468.f * std::min(166u,r.energy) / 166, 0x6795ffff);
        std::string label = s.name(std::string(i ? "P2   " : "P1   ") + r.name);
        s.words({x + sign*12, 40}, 21, tint, s.clip(label,21,340,FACE_BLOCK), FACE_BLOCK, float(i));
        s.words({x + sign*456, 40}, 19, WHITE, std::to_string(r.hp), FACE_PLAIN, 1.f-i);
        if (!q.mark[i].shown) continue;
        float px = 640 + q.mark[i].x * shape.width*scale/(2*q.half_width);
        float py = 360 + q.mark[i].y * shape.height*scale/240 - 16;
        px = std::clamp(px, 24.f, 1256.f);
        py = std::clamp(py, 123.f, 697.f);
        c.triangle({px-8,py-2},{px+8,py-2},{px,py+7},tint);
        c.box({px-20,py-25},{px+20,py-4},3,0x060d18dd);
        s.words({px,py-14},16,tint,i ? "P2" : "P1",FACE_PLAIN,.5f);
    }
}

void draw_frame(Canvas *canvas, const void *data)
{
    auto &c = *canvas;
    auto &f = *static_cast<const Frame *>(data);
    const Settings look = f.look ? *f.look : defaults();
    if (f.stage) draw_stage(c, *f.stage, look);
    else if (f.player) draw_practice(c, f);
    else if (!f.front) draw_night_signal(c, f.view);
    if (f.stage && f.run) {
        const Point window = c.window();
        draw_run(c, *f.run, picture_shape(&look, window.x, window.y), look);
    }
    if (f.local && f.stage && f.stage->queue && !f.stage->state->inventory) local_hud(c, f, look);
    if (f.front) draw_front_end(c, *f.front);
    if (f.toast) {
        const style::Style s{c, nullptr, look.text == TEXT_CLEAR, 0};
        const auto text = s.name(f.toast);
        const float w = s.measure(text, 18) + 36;
        c.box({1244 - w, 38}, {1244, 80}, 2, 0x061121e8);
        c.box({1244 - w, 38}, {1247 - w, 80}, 0, style::ICE);
        s.words({1226, 59}, 18, style::WHITE, text, FACE_PLAIN, 1);
    }
    if (f.overlay && !(f.stage && f.stage->state->inventory)) draw_diagnostics(c, f);
}
