#ifndef AZ_VISUAL_H
#define AZ_VISUAL_H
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
/* Before the first sample that it is meant for. */
void visual_look(Visual *v, QueueLook look);
bool visual_sample(Visual *v, Stage *s);
const StageView *visual_present(Visual *v, double alpha);
#endif
