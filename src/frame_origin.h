#ifndef MKMSZ_FRAME_ORIGIN_H
#define MKMSZ_FRAME_ORIGIN_H

/* Control reset writes both signed halfwords with a single word store.
 * The frame loop stores X and Y separately. */
typedef union {
    unsigned int word;
    struct { short x, y; } xy;
} FrameOrigin;
extern FrameOrigin field_802C1968;

#endif
