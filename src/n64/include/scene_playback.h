#ifndef MKMSZ_SCENE_PLAYBACK_H
#define MKMSZ_SCENE_PLAYBACK_H

/* Playback view of the 0x48-byte records linked by 80002588. Only the
 * 32-byte frame variant applies here. Keep the first five words opaque
 * when copying. They cover all nine rotation coefficients and padding.
 * Playback starts at frame 1, whose translation anchors relative motion. */
enum {
    SCENE_FRAME_WORDS = 8,
    FIRST_FRAME_X = SCENE_FRAME_WORDS + 5,
    FIRST_FRAME_Y,
    FIRST_FRAME_Z
};

enum { SCENE_X = SCENE_FRAME_WORDS - 3, SCENE_Y, SCENE_Z }; /* words of transform */

typedef struct {
    int pad0[3];
    int origin_x, origin_y, origin_z;
    int transform[SCENE_FRAME_WORDS];
    unsigned short flags;
    short frame_count;
    int *frames;
    int color_source;
    int frame_index;
} ScenePlayback;

extern ScenePlayback *field_80111FF8;

#endif
