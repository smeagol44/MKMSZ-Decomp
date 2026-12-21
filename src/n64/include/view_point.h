#ifndef MKMSZ_VIEW_POINT_H
#define MKMSZ_VIEW_POINT_H

/* Only the first three floats of each separately supplied buffer are used.
 * The distance between buffers is a property of the caller. */
typedef struct { float x, y, z; } ViewPoint;

#endif
