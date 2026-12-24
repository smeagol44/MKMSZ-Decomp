#include "draw.h"
#include <algorithm>

void draw_practice(Canvas &c, const Frame &f)
{
    auto &p = *f.player;
    const auto &o = p.opponent;
    load_scenery(c,*f.temple);
    if (p.round) c.load(OPPONENT,o.image,f.opponent_pixels,MAX_SIDE,MAX_SIDE,o.width,o.height);
    c.load(PLAYER,p.image,f.pixels,MAX_SIDE,MAX_SIDE,p.width,p.height);
    const float unit = 2.5f;
    const float foot = 590;
    float x = 640 + float(f.view.x - f.temple->camera_x) * unit / 2;
    float y = foot + float(f.view.y) * unit / 2;
    c.crisp(true);
    c.wash({0,0},{1280,720},0x171c24ff,0x35261dff);
    static std::vector<Corner> corners;
    corners.clear();
    for (unsigned i = 0; i < f.temple->count; ++i) add_quad(corners,*f.temple,i,unit);
    c.quads(SCENERY,corners);
    auto fighter = [&](const auto &pose, unsigned slot, float cx, float cy) {
        c.ellipse({cx,foot},76,8,0x0000007c);
        float left = cx - unit*pose.dx, top = cy - unit*(116+pose.dy);
        float u = float(pose.width)/MAX_SIDE, v = float(pose.height)/MAX_SIDE;
        c.sprite(slot,{left,top},{left+unit*pose.width,top+unit*pose.height},
                 {pose.flipped ? u : 0, pose.vertical ? v : 0},{pose.flipped ? 0 : u, pose.vertical ? 0 : v});
    };
    float foe = 640 + float(f.foe_x - f.temple->camera_x) * unit / 2;
    if (p.round) fighter(o,OPPONENT,foe,foot + float(f.foe_y) * unit / 2);
    fighter(p,PLAYER,x,y);
    c.crisp(false);
    if (!p.round) return;

    // Keep the fight readable with the development overlay hidden.
    constexpr Color white = 0xeff3f7ff, panel = 0x070d15df;
    c.box({292,21},{988,100},8,panel);
    for (int i = 0; i < 2; ++i) {
        float start = i ? 700.f : 580.f, span = i ? 268.f : -268.f;
        Color tint = i ? 0xffae5cff : 0x63d9ffff;
        auto bar = [&](float end, Color color) { c.box({std::min(start,end),64},{std::max(start,end),79},0,color); };
        bar(start+span,0x3a404cff);
        if (p.hp[i]) bar(start+span*float(p.hp[i])/ROUND_HP,p.impact[i]>5 ? white : tint);
        for (int j = 1; j < 10; ++j) {
            float at = start+span*float(j)/10;
            c.line({at,75},{at,79},panel);
        }
        c.label({start+span*.5f,33},20,tint,((i ? "OPPONENT   " : "SUB-ZERO   ") + std::to_string(p.hp[i])).c_str());
        c.label({start+span*.5f,82},14,white,("WINS  " + std::to_string(p.wins[i])).c_str());
        if (p.impact[i])
            c.label({i ? foe : x,float(248+2*p.impact[i])},21,p.guarded[i] ? 0x8df0ffff : 0xffe293ff,
                    p.guarded[i] ? "BLOCK" : "HIT");
    }
    c.label({640,34},15,white,"ROUND");
    c.label({640,52},32,white,std::to_string(p.round).c_str());
    if (p.round_delay) {
        c.box({510,152},{770,201},6,panel);
        c.label({640,163},24,white,p.hp[0] ? "ROUND WON" : "ROUND LOST");
    }
}
