#pragma once
#include "frontend.h"
#include "hud.h"
#include "decor.h"
#include "picture.h"
#include <byward/artwork.h>
#include <byward/canvas.h>

// The parts of a picture. draw_frame in draw.cpp chooses among them.
void draw_stage(Canvas &canvas, const StageView &view, const Settings &look);
void draw_practice(Canvas &canvas, const Frame &frame);
void draw_night_signal(Canvas &canvas, const View &view);
void draw_front_end(Canvas &canvas, const Front &front);
void draw_gallery(Canvas &canvas, const Front &front, float alpha);
void draw_hub(Canvas &canvas, const Hub &hub, const Front &front, float alpha);
// shape is the game's picture in the window.
void draw_run(Canvas &canvas, const RunPicture &run, const Shape &shape, const Settings &look);
void draw_diagnostics(Canvas &canvas, const Frame &frame);

// Texture slots. A session shows a stage or a practice mode, never both.
enum { SCENERY = SPRITE_LIMIT, ATLAS, PLAYER, OPPONENT, TOASTY, PORTRAIT, DECOR, AFTER_DECOR = DECOR + DECOR_COUNT };
static_assert(int(AFTER_DECOR) <= int(Canvas::TEXTURES));
// The bank data's own atlas, which both the Temple renderer and practice use.
void load_scenery(Canvas &canvas, const TempleView &temple);
void add_quad(std::vector<Corner> &corners, const TempleView &temple, unsigned quad, float unit);
