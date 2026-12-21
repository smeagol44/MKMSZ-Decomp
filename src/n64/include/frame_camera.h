#ifndef MKMSZ_FRAME_CAMERA_H
#define MKMSZ_FRAME_CAMERA_H

#include "scene_trigger.h"

/* The frame loop uses a single base and several independently relocated
 * interior labels. Stages address the same storage from different bases.
 * These are overlapping views of one camera, never adjacent allocations. */
typedef struct {
    int width, height, bias_x, bias_y;
    int unknown10, unknown14, fade, step;
    int min_x, max_x, lock_x, min_y, max_y;
    int lock_y, min_angle, max_angle;
    int locked, pad44[4], x, y, z;
    int pad60[5], tx, ty, tz;
} FrameCamera;
typedef char check_frame_camera[sizeof(FrameCamera) == 0x80 ? 1 : -1];
extern FrameCamera field_80111DF0;

/* +4 in Fortress and Water. The window starts at +0x18. */
typedef struct {
    int height, bias_x, bias_y, fieldC, field10;
    TriggerWindow window;
} CameraHeightView;
extern CameraHeightView field_80111DF4;

/* +8 in Temple. Window limits begin at +0x20. */
typedef struct {
    int offset;
    unsigned char pad4[0x14];
    int left, right, lock_x, top, bottom, lock_y;
} CameraOffsetView;
extern CameraOffsetView field_80111DF8;

#endif
