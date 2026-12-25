#ifndef BYWARD_SCENE_H
#define BYWARD_SCENE_H
/* A picture of textured quads in view space, drawn in the given order over
 * black. There is no depth buffer: the game sorts, as on the console. */
#include <stdbool.h>
#include <stdint.h>

/* x to the right, y down, z away. Texels count from 0 at the corner of the
 * texture. The tint multiplies them, red in the first byte. */
typedef struct {
    float x, y, z, u, v;
    uint32_t tint;
} SceneCorner;
/* Soft and hard is what the console does with the texels: blend them or not. */
typedef enum { SCENE_PLAIN, SCENE_SOFT, SCENE_HARD } SceneTexture;
typedef struct {
    SceneCorner corner[4];                /* the triangles are 1 0 3 and 1 3 2 */
    uint16_t left, top, right, bottom;    /* first and last texel in use */
    uint8_t texture;                      /* SceneTexture */
    uint8_t light;                        /* adds to what is behind */
    uint8_t fine;                         /* and all after it: with the window's lines, whatever `lines` says */
} SceneQuad;

/* As the console, square texels, everything blended, or square texels with
 * smooth borders. */
typedef enum { SCENE_AS_CONSOLE, SCENE_NEAREST, SCENE_BLENDED, SCENE_CLEAN } SceneFilter;
/* How fewer lines than the window has fill it: square pixels with smooth
 * borders (antialiased pixel scaling), blended, or square only. */
typedef enum { SCENE_SCALE_CLEAN, SCENE_SCALE_BLENDED, SCENE_SCALE_NEAREST } SceneScaling;
typedef struct {
    float half_width, half_height; /* what the picture shows at distance `focal` */
    float focal;
    unsigned lines;                /* 0 for those of the window */
    unsigned samples;              /* 1, 2, 4 or 8, less if the GPU has to */
    SceneFilter filter;
    SceneScaling scaling;
} SceneLook;
#endif
