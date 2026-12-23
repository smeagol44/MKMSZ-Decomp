#ifndef MKMSZ_ANIMATION_FRAMES_H
#define MKMSZ_ANIMATION_FRAMES_H
#include "actors.h"

/* Animation uses the controller's +6A6 word as a period. Other processes
 * borrow it as scratch storage, e.g. 80006FB4 for an explicit wait. */
#define ANIMATION_PERIOD(c) ((c)->animation_period)

enum {
    ACTOR_SCRIPTED_ANIMATION = 0x02,
    ACTOR_FLIP_X = 0x10,
    ACTOR_FLIP_Y = 0x20,
    ACTOR_FLIP_MASK = ACTOR_FLIP_X | ACTOR_FLIP_Y,
    ANIMATION_LONG_PERIOD = 0xFFF,
    ANIMATION_PRIMARY = 0,
    ANIMATION_SECONDARY = 1,
    ANIMATION_SECOND_TABLE = 0x104
};

/* Alternate stream format. These signed offsets at +8/+A overlap the
 * flip word in descriptor-backed Bounds. Do not read Bounds.dx/dy here. */
typedef struct {
    byte *pixels;
    short width, height;
    short anchor_x, anchor_y;
} FrameView;

extern int animation_step_bounds_stream(Actor *);
extern void animation_store_frame_anchor(FrameView *, u16);
extern void animation_bind_bounds_frame(u16, Bounds *, u16);
extern void actor_render_descriptor_bind(Actor *, u32 *);
#endif
