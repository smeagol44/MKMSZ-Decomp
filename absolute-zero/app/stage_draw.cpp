#include "draw.h"
#include "style.h"
#include <algorithm>
#include <cstdlib>

namespace {
constexpr Color WHITE = 0xf1f3edff, ICE = 0x7edef7ff, AMBER = 0xffbc56ff, PANEL = 0x080a0eda;

// The simulation already chose the order, including any foreground walls.
void campaign(Canvas &c, const StageView &view, const Settings &look)
{
    const auto &queue = *view.queue;
    if (!queue.count) return;
    c.load(ATLAS, view.state->step, queue.pixels, QUEUE_SIDE, QUEUE_SIDE, QUEUE_SIDE, int(queue.rows));
    // From the window to the canvas, which is centered in it.
    const Point window = c.window();
    const Shape p = picture_shape(&look, window.x, window.y);
    const float unit = std::max(1280/window.x, 720/window.y);
    const Point half{p.width*unit/2, p.height*unit/2};
    const SceneLook scene{queue.half_width, 120, queue.focal, look.resolution*240, look.samples, SceneFilter(look.filter), SceneScaling(look.scaling)};
    c.scene(ATLAS, {640-half.x,360-half.y}, {640+half.x,360+half.y}, scene, queue.quads, queue.count);
}

void inventory(Canvas &c, const StageState &s)
{
    c.box({0,0},{1280,720},0,0x0000007d);
    c.box({248,116},{1032,598},8,0x09101af1);
    c.box({248,116},{1032,120},0,ICE);
    c.label({640,148},25,WHITE,"TEMPLE    /    INVENTORY");
    c.label({411,211},19,s.power_page ? WHITE : ICE,"ITEMS");
    c.label({798,211},19,s.power_page ? ICE : WHITE,
            s.power_page ? ("POWER "+std::to_string(s.power_index+1)).c_str() : "DETAILS");
    int row=0;
    for (int i=0; i<10; i++) {
        if (!s.items[i][0]) continue;
        float y=251+26.f*float(row++);
        bool selected=!s.power_page && i==s.item_slot;
        if (selected) c.box({298,y-3},{524,y+21},0,0x1b4660ff);
        c.label({411,y},19,selected ? ICE : WHITE,s.items[i]);
    }
    if (!row) c.label({411,251},18,WHITE,"EMPTY");
    for (int i=0; i<12; i++)
        if (s.description[i][0]) c.label({798,251.f+22*float(i)},18,i ? WHITE : AMBER,s.description[i]);
    c.label({640,524},16,ICE,"UP / DOWN   Select       D / RT   Use       I / BACK   Close");
    c.label({640,553},16,WHITE,"SHIFT / LB   Items and powers        LEFT / RIGHT   Browse powers");
}

// The first Temple renderer. It draws the bank's own meshes and sprites
// instead of the game's display list and serves the Aurora IV regression.
void temple(Canvas &c, const StageView &v)
{
    const auto &s = *v.state;
    const float unit = 3.0f;
    auto project = [&](float x,float y) { return Point{640+unit*x,360+unit*y}; };
    load_scenery(c,*v.scene);
    for (unsigned i=0; i<v.count; ++i) {
        const auto &p = v.actors[i];
        if (p.rgba) c.load(i,uint64_t(p.image)<<32 | p.palette,p.rgba,MAX_SIDE,MAX_SIDE,p.w,p.h);
    }
    c.clip({0,0},{1280,720});
    c.crisp(true);
    // The stage meshes and moving objects use the same atlas as practice.
    // Paint foreground geometry after the sprite plane.
    auto geometry = [&](bool front) {
        static std::vector<Corner> corners;
        corners.clear();
        for (unsigned i=0; i<v.scene->count; ++i)
            if ((v.scene->quads[i].depth < 4*490) == front) add_quad(corners,*v.scene,i,unit);
        c.quads(SCENERY,corners);
    };
    for (int i=LAYER_PIECES-1; i>=0; --i) {
        const auto &l=v.layers[i];
        const float d=ATLAS_SIDE;
        c.sprite(SCENERY,project(l.x,l.y),project(l.x+l.w,l.y+l.h),{l.u/d,l.v/d},{(l.u+l.w)/d,(l.v+l.h)/d},l.tint);
    }
    geometry(false);
    for (unsigned i=0; i<v.count; ++i) {
        const auto &p=v.actors[i];
        if (p.rope) {
            c.box(project(p.x-2,p.y),project(p.x+2,p.y+p.height),0,0x795b36ff);
            c.line(project(p.x-1,p.y),project(p.x-1,p.y+p.height),0xe2be77ff,2);
        }
        if (p.shadow && p.ground>=p.y+p.height-6 && p.ground<132)
            c.ellipse(project(p.x+p.width*.5f,p.ground),74,9,0x0000006c);
    }
    for (unsigned i=0; i<v.count; ++i) {
        const auto &p=v.actors[i];
        if (p.rope) continue;
        float u=float(p.w)/MAX_SIDE, t=float(p.h)/MAX_SIDE;
        c.sprite(i,project(p.x,p.y),project(p.x+p.width,p.y+p.height),
                 {p.flip_x?u:0,p.flip_y?t:0},{p.flip_x?0:u,p.flip_y?0:t});
    }
    geometry(true);
    c.crisp(false);
    c.unclip();
    auto bar = [&](float x,float y,int hp,int full,Color tint,const std::string &name) {
        c.box({x-8,y-6},{x+274,y+43},4,PANEL);
        c.label({x+133,y},17,WHITE,(name+"    "+std::to_string(std::max(0,hp))).c_str());
        c.box({x,y+24},{x+266,y+35},0,0x462524ff);
        if (hp>0) c.box({x,y+24},{x+266*std::min(1.f,float(hp)/float(full)),y+35},0,tint);
    };
    bar(30,26,s.player.health,166,ICE,"SUB-ZERO");
    c.box({30,64},{296,68},0,0x2d3448ff);
    c.box({30,64},{30+266*std::clamp(float(s.mana)/166.f,0.f,1.f),68},0,0x5c80ffff);
    int nearest = 1000;
    const FighterState *target = nullptr;
    for (int i=0; i<s.enemy_count; ++i) {
        const auto &foe = s.enemies[i];
        int distance = std::abs(foe.x-s.player.x);
        if (distance<nearest && foe.health>0) { target=&foe; nearest=distance; }
    }
    if (target) {
        bool boss = target->kind==0x12;
        bar(984,26,target->health,boss ? 332 : 83,AMBER,boss ? "SCORPION" : "GUARD");
    }
    c.box({437,20},{843,54},4,PANEL);
    c.label({640,28},17,WHITE,("LIVES "+std::to_string(s.lives)+"    XP "+std::to_string(s.xp)+
            "    POWER "+std::to_string(s.tier)+"    POINT "+std::to_string(s.selector)).c_str());
    if (s.inventory) inventory(c,s);
}
}

void draw_stage(Canvas &c, const StageView &v, const Settings &look)
{
    const auto &s = *v.state;
    c.wash({0,0},{1280,720},0x000000ff,0x000000ff);
    if (s.ended) {
        const style::Style s{c, nullptr, look.text == TEXT_CLEAR, 0};
        s.title({640,330},64,"Game over",.5f,1);
        const style::Style::Key keys[] = {{"R or low punch","Restart"},{"Esc","Quit"}};
        s.keys(keys,2,1);
    } else if (v.queue) campaign(c,v,look);
    else if (v.scene) temple(c,v);
    else {
        c.label({640,288},24,AMBER,"ABSOLUTE ZERO   /   I");
        c.label({640,332},48,WHITE,s.stage<0 ? "GAME OVER" : s.stage ? "TEMPLE COMPLETE" : "TEMPLE");
        if (s.stage<0) c.label({640,417},20,ICE,"R OR LOW PUNCH   RESTART     /     ESC   QUIT");
        if (s.stage>0) c.label({640,417},20,ICE,"TEMPLE REFERENCE COMPLETE     -     R OR LOW PUNCH   RESTART");
    }
}
