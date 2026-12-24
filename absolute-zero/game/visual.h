#ifndef AURORA_VISUAL_H
#define AURORA_VISUAL_H
#include "stage.h"
#include "queue.h"
#include "temple.h"

enum { SPRITE_LIMIT = 32 };
typedef struct {
    int w, h;
    uint32_t image, palette;
    const uint32_t *rgba;
    float x, y, width, height, ground;
    bool flip_x, flip_y, shadow, rope;
} SpriteView;
typedef struct {
    const TempleView *scene;
    const QueueView *queue;
    const StageState *state;
    Backdrop layers[LAYER_PIECES];
    SpriteView actors[SPRITE_LIMIT];
    unsigned count, decoded, misses;
    bool cut;
} StageView;
typedef struct Visual Visual;
Visual *visual_open(Stage *s);
void visual_close(Visual *v);
bool visual_sample(Visual *v, Stage *s);
const StageView *visual_present(Visual *v, double alpha);
#endif
