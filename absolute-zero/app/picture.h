#ifndef AZ_PICTURE_H
#define AZ_PICTURE_H
#include "session.h"
#include "arena.h"
#include "settings.h"
#include "visual.h"
#include <byward/pacing.h>
#include <byward/renderer.h>

/* All that a picture of this game is drawn from. No device, backend or guest
 * pointer crosses this boundary. */
struct Front;
struct RunPicture;
typedef struct {
    View view;
    bool local;
    Duel duel;
    struct { char name[64]; unsigned hp, full, energy, impact, hits, xp; } players[2];
    const struct Front *front; /* menus, over the game if there is one */
    const Settings *look;      /* NULL for the standard ones */
    Shape shape;               /* of the picture with that look, now */
    float density;             /* pixels to a unit of the window */
    LetterSource letters;      /* for words of the game in full resolution */
    const PlayerPose *player;
    const TempleView *temple;
    const StageView *stage;
    const struct RunPicture *run; /* what a run shows beside its stage, or NULL */
    const uint32_t *pixels, *opponent_pixels;
    double foe_x, foe_y;
    uint64_t late, frames;
    uint32_t digest;
    unsigned cap;
    bool overlay, blend, pad, can_drop;
    Meter meter;
    const char *toast;
} Frame;

#ifdef __cplusplus
extern "C" {
#endif
/* A Picture whose frame is a Frame. */
void draw_frame(Canvas *canvas, const void *frame);
extern const Asset app_mark;
#ifdef __cplusplus
}
#endif
#endif
