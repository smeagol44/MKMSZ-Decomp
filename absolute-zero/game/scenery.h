#ifndef AZ_SCENERY_H
#define AZ_SCENERY_H
/* The scenery of a stage, drawn again from what a step left in memory.
 *
 * The game keeps 320 x 240 pixels of it: it picks the objects listed for the
 * camera's place, drops faces outside of that screen, cuts positions to whole
 * units and pulls whatever lies behind the camera to its front. This reads
 * the same objects, faces and layers and changes nothing in the machine, but
 * covers any width, keeps fractions and leaves the cutting to the renderer.
 * Order in the draw queue stays that of the original. */
#include <byward/machine.h>

/* From the world to the space of the corners, and its focal length. */
typedef struct {
    float turn[3][3], move[3], focal;
} View;
void view_turn(const View *v, const float world[3], float out[3]);

enum { FACE_LIMIT = 6000, SCENERY_OBJECTS = 1024, SCENERY_LAYERS = 17, BUCKETS = 1024, COVER_ROWS = 60 };
typedef struct {
    float at[4][3], was[4][3]; /* now and one step ago, in view space */
    int16_t s[4], t[4];        /* 32 to a texel */
    uint8_t rgb[4][3], alpha;
    Word tiles, mode, palette;
    uint16_t texture;
    bool layer;    /* a piece of the sky, one texel per unit from s, t = 0 */
    Word time;     /* address of the draw node that it comes right after */
    unsigned next; /* in its bucket, plus one */
} Face;
/* Where an object was, to find it again a step later. */
typedef struct {
    Word object, actor;
    float turn[3][3], at[3];
} Placed;
typedef struct {
    Placed placed[2][SCENERY_OBJECTS];
    unsigned count[2];
    struct {
        Word table;
        int32_t x[SCENERY_LAYERS], y[SCENERY_LAYERS];
    } sky[2];
    unsigned now;
    float room; /* how far the camera may lean to either side */
    uint8_t plain[COVER_ROWS]; /* rows of the picture with a sky of one color */
    unsigned first[BUCKETS], faces;
    bool full;
    Face face[FACE_LIMIT];
} Scenery;

/* What the game itself put into the queue in this step: draw nodes of
 * scenery and of the sky are replaced, and tell when each was drawn. */
/* Read one installed stage model in local space, including faces outside
 * the source camera. The caller supplies its placement in a new layout. */
bool scenery_model(Scenery *scenery, Machine *s, unsigned id);
bool scenery_visible(float at[4][3], const View *view, float half_width);
bool scenery_owns(Machine *s, Word node, unsigned bucket);
/* half_width: of the picture, at the focal length. before: the view one step
 * ago, NULL after a cut. */
void scenery_walk(Scenery *scenery, Machine *s, const View *now, const View *before, float half_width);
/* A stage often ends right outside of the original picture. Returns how far
 * the camera has to move to its right (negative: left) for a wider picture to
 * be filled, at most as far as the original picture stays inside of it. */
float scenery_lean(const Scenery *scenery, const View *now, float half_width);
#endif
