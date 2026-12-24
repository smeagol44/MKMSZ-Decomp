#ifndef AURORA_RENDER_H
#define AURORA_RENDER_H
#include "simulation.h"
#include "visual.h"

/* Only presentation crosses this boundary. No device, backend or OS types. */
struct Front;
typedef struct {
    View view;
    const struct Front *front; /* menus, over the game if there is one */
    const PlayerPose *player;
    const TempleView *temple;
    const StageView *stage;
    const uint32_t *pixels, *opponent_pixels;
    double foe_x, foe_y;
    uint64_t late, frames;
    uint32_t digest;
    unsigned cap;
    bool overlay, blend, pad, can_drop;
    float fps, mean_ms, peak_ms;
    float intervals[120];
    unsigned cursor, samples;
} Frame;

typedef enum { PRESENT_FAILED, PRESENT_SKIPPED, PRESENT_OK } Present;
typedef struct Renderer Renderer;

#ifdef __cplusplus
extern "C" {
#endif
Present present(Renderer *renderer, const Frame *frame, const char *capture);
#ifdef __cplusplus
}
#endif
#endif
