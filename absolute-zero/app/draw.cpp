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

// Project the contact extents with the same transform as the rendered floor.
// Red marks a live stroke, the white edge is the one damaging frame.
static void contest(style::Style &s, const Duel &d, const QueueView &q, float sx, float sy)
{
    using namespace style;
    auto &c = s.c;
    const auto *v = d.rules.value;
    const Arena &arena = *duel_layout(&d);
    const bool iron = v[V_ARENA] == VS_FOUNDRY;
    auto wx = [&](int x) { return 640 + (q.center + q.unit * x) * sx; };
    const float floor = 360 + q.floor * sy, u = q.unit * sy, w = 56 * q.unit * sx;
    c.clip({640-q.half_width*sx,360-120*sy},{640+q.half_width*sx,360+120*sy});
    for (int j = 0; !d.env.active && v[V_TRAPS] && j < arena.traps; ++j) {
        const float x = wx(arena.hammer[j]);
        if (x + w < 0 || x - w > 1280) continue;
        unsigned phase = d.trap[j];
        const float stroke = phase <= 30 ? 0 : phase < 40 ? (phase-30)*.1f : phase <= 48 ? 1 : (68-phase)*.05f;
        float end = floor - (iron ? 322 : 340)*u*(1-stroke*stroke);
        float top = end - 66*u;
        Color glow = phase == 40 ? WHITE : phase && phase <= 48 ? (phase%8 < 4 ? 0xff502aff : 0xffb632ff) :
                     iron ? 0xdf6327ff : 0xc29658ff;
        c.ellipse({x,floor+2*u}, w, 8*u, 0x08080894);
        if (phase && phase < 41) {
            c.wash({x-w,floor-113*u},{x+w,floor},0xff220000,0xff39107d);
            c.box({x-w,floor-2*u},{x+w,floor+3*u},0,glow);
            for (int sign : {-1,1}) {
                float edge = x+sign*w;
                c.line({edge,floor-14*u},{edge,floor},glow,2*u);
                c.line({edge,floor-14*u},{edge-sign*9*u,floor-5*u},glow,2*u);
            }
            if (phase == 40) c.ellipse({x,floor}, w*1.18f,13*u,0xffe5abcf);
        }
        if (end < 0) continue;
        const float shaft = (iron ? .36f : .87f)*w;
        c.box({x-shaft,0},{x+shaft,end-50*u},0,iron ? 0x282935ff : 0x594029ff);
        for (int sign : {-1,1}) {
            float e = x+sign*shaft;
            c.line({e,0},{e,end-50*u},0x170f10ff,5*u);
            c.line({e-sign*5*u,0},{e-sign*5*u,end-50*u},iron ? 0x868384ff : 0x987452ff,4*u);
        }
        for (float y = top-15*u; y > 0; y -= (iron ? 23 : 58)*u)
            c.box({x-shaft,y},{x+shaft,y+4*u},0,0x100c0cff);
        c.wash({x-w,top},{x+w,end},iron ? 0x786852ff : 0x96764dff,0x201715ff);
        c.outline({x-w,top},{x+w,end},1,0x100c0cff,3*u);
        for (float y : {top+5*u,end-16*u}) {
            c.wash({x-w,y},{x+w,y+9*u},iron ? 0xaa9686ff : 0xb79466ff,0x292124ff);
            c.line({x-w,y+9*u},{x+w,y+9*u},0x0e0b0eff,2*u);
        }
        c.box({x-w,top+17*u},{x+w,end-19*u},0,0x1e1816ff);
        for (int k = -2; k <= 2; ++k) {
            float a = x+k*w*.37f;
            if (iron) c.line({a-6*u,top+20*u},{a+6*u,end-22*u},glow,8*u);
            else c.outline({a-7*u,top+21*u},{a+7*u,end-23*u},2*u,glow,2*u);
        }
        c.line({x-w,end-2*u},{x+w,end-2*u},glow,3*u);
    }
    if (d.pickup) {
        const float x = wx(d.drop_x), y = floor+(d.drop_y-26)*u;
        Color tint[] = {WHITE, GREEN, ICE, AMBER, 0xff6846ff};
        c.ellipse({x,y+26*u},25*u,5*u,0x081018ce);
        c.disc({x,y},17*u,0x101421fa);
        c.triangle({x-11*u,y},{x+11*u,y},{x,y-15*u},tint[d.pickup]);
        c.triangle({x-11*u,y},{x+11*u,y},{x,y+15*u},fade(tint[d.pickup],.6f));
        c.line({x-5*u,y-2*u},{x,y-10*u},WHITE,2*u);
        const float cy = y-22*u-12;
        c.box({x-58,cy-12},{x+58,cy+12},3,0x070c19e8);
        s.words({x,cy},16,tint[d.pickup],s.name(pickup_name[d.pickup]),FACE_PLAIN,.5f);
    }
    c.unclip();
    for (unsigned i = 0; i < 2; i++) {
        const Color tint = i ? AMBER : ICE;
        if (d.round) s.words({i ? 707.f : 573.f,63},23,tint,std::to_string(d.score[i]),FACE_BLOCK,.5f);
        const auto &bag = d.bag[i];
        if (d.sequence || v[V_KIT] || v[V_DROPS] || bag.grace) {
            std::string item;
            if (d.near[i]) item = bag.count == VS_BELT ? "Belt full" : std::string("Take  ") + pickup_name[d.pickup];
            else if (bag.count) item = std::to_string(bag.slot + 1) + "/" + std::to_string(bag.count) +
                                       "    " + pickup_name[bag.item[bag.slot]];
            else item = "Empty";
            if (bag.armor) item += "   Armor " + std::to_string((bag.armor+29)/30);
            if (bag.fury) item += "   Fury " + std::to_string((bag.fury+29)/30);
            if (bag.grace) item += "   Safe";
            item = s.name(item);
            float w = s.measure(item,18)+28, x = i ? 1214-w : 66;
            c.box({x,648},{x+w,683},3,0x040a16d8);
            c.line({x,682},{x+w,682},tint,2);
            s.words({x+14,665},18,bag.flash || d.near[i] ? YELLOW : tint,item);
        }
    }
    if (!d.round) return;
    const auto mode = v[V_MODE];
    c.box({546,21},{734,86},3,0x050e1cea);
    const std::string label = mode == VS_SETS ? "Round " + std::to_string(d.round) :
                              mode == VS_STOCKS ? "Stocks" : "Knockouts";
    s.words({640,37},17,STEEL,s.name(label),FACE_PLAIN,.5f);
    const std::string timer = v[V_TIMER] ? std::to_string((d.remaining+29)/30) : "VS";
    s.words({640,65},28,d.remaining && d.remaining <= 300 ? AMBER : WHITE,timer,FACE_BLOCK,.5f);
    if (d.phase == VS_FIGHT && d.elapsed > 13) return;
    if (d.env.active && (d.moving & d.ko) && d.phase == VS_BREAK_TIME &&
        d.wait > (d.result ? 39u : 21u)) return;
    const bool last = d.result & 4;
    unsigned win = last ? d.result & 3 : d.winner;
    std::string title, caption;
    if (d.phase == VS_READY) {
        caption = arena.name;
        title = d.wait > 30 ? "Ready" : "Get set";
    } else if (d.phase == VS_FIGHT) title = "Fight";
    else {
        caption = d.fall ? "Ring out" : !d.ko ? "Time" : d.ko == 3 ? "Double knockout" : "Knockout";
        title = win ? std::string(win == 1 ? "P1" : "P2") + (last ? " wins the match" : " wins") :
                last ? "Draw" : mode == VS_SETS ? "Round tied" : "Tie";
    }
    float base = d.phase == VS_FIGHT ? 181 : 329;
    float half = std::max(215.f,s.measure(s.name(title),39,FACE_BLOCK)*.5f+32);
    c.box({640-half,base-37},{640+half,base+37},2,0x040915e2);
    c.line({640-half,base+37},{640+half,base+37},AMBER,2);
    s.words({640,base},39,WHITE,s.name(title),FACE_BLOCK,.5f);
    if (caption.empty()) return;
    c.box({640-half,base-74},{640+half,base-37},1,0x040915d0);
    s.words({640,base-54},21,AMBER,s.name(caption),FACE_PLAIN,.5f);
}

static void local_hud(Canvas &c, const Frame &f, const Settings &look)
{
    using namespace style;
    Style s{c, nullptr, look.text == TEXT_CLEAR, 0};
    const auto &q = *f.stage->queue;
    const Point window = c.window();
    const Shape shape = picture_shape(&look, window.x, window.y);
    const float scale = std::max(1280/window.x, 720/window.y);
    if ((f.duel.round || f.duel.sequence) && q.unit > 0)
        contest(s, f.duel, q, shape.width*scale/(2*q.half_width), shape.height*scale/240);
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
        if (r.hits) {
            std::string feedback = std::to_string(r.hits) + " hits";
            if (!f.duel.round) feedback += "    +" + std::to_string(r.xp) + " XP";
            bar(90, 32, 218, 0x050e1cd8);
            s.words({x+sign*12,106},18,tint,s.name(feedback),FACE_PLAIN,float(i));
        }
        if (!q.mark[i].shown || (f.duel.env.active && (f.duel.ko & (1u << i)))) continue;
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
