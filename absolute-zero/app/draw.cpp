#include "draw.h"

const RendererConfig renderer_config = {font_regular, font_medium, {0.02f, 0.05f, 0.12f, 1}, false};

void load_scenery(Canvas &c, const TempleView &temple)
{
    c.load(SCENERY, 0, temple.atlas, ATLAS_SIDE, ATLAS_SIDE, ATLAS_SIDE, ATLAS_SIDE);
}

void add_quad(std::vector<Corner> &corners, const TempleView &temple, unsigned quad, float unit)
{
    for (auto &p : temple.quads[quad].p)
        corners.push_back({{640+unit*p.x,360+unit*p.y},(p.u+.5f)/ATLAS_SIDE,(p.v+.5f)/ATLAS_SIDE,p.tint});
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
        draw_run(c, *f.run, picture_shape(&look, window.x, window.y), look.hud == HUD_EDGES);
    }
    if (f.front) draw_front_end(c, *f.front);
    if (f.overlay && !(f.stage && f.stage->state->inventory)) draw_diagnostics(c, f);
}
