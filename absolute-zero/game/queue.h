#ifndef AZ_QUEUE_H
#define AZ_QUEUE_H
#include "letters.h"
#include "stage.h"
#include "arena.h"
#include <byward/scene.h>

/* No guest pointers cross the presentation boundary. The atlas belongs to
 * the simulation sample and survives all presentations of that sample. */
enum { QUEUE_SIDE = 2048, NODE_LIMIT = 1000, QUEUE_LIMIT = 5000 };
typedef struct {
    const uint32_t *pixels;
    unsigned rows, count, textures, missing, interpolated;
    bool cut;
    /* At distance `focal` the picture shows this much to both sides of the
     * middle, 160 on the console, and 120 up and down. */
    float focal, half_width;
    struct { float x, y; bool shown; unsigned index; } mark[2];
    float center, floor, unit; /* arena origin and projected pixel scale */
    SceneQuad quads[QUEUE_LIMIT];
} QueueView;
typedef struct ArenaArt ArenaArt;
ArenaArt *arena_art(const uint8_t *rom, size_t size, unsigned number);
ArenaArt *arena_build(const uint8_t *rom, size_t size, const Duel *start);
void arena_snapshot(ArenaArt *art, const Duel *d);
void arena_art_close(ArenaArt *art);
typedef struct Queue Queue;
Queue *queue_open(void);
void queue_close(Queue *q);
/* What to make of the samples from now on. The console's picture is 160
 * wide to both sides and nothing else. */
typedef struct {
    float half_width;
    bool scenery; /* draw it again (scenery.h) instead of taking what the game drew */
    const ArenaArt *art;
    bool landscape;
    bool local; /* replace stock meters and identify the two controlled actors */
    bool edges;   /* bars go to the edges of a wider picture */
    TextLook text;
    float scale;  /* pixels of the window to one of the console's lines */
    LetterSource letters; /* what draws them for a text other than the original */
} QueueLook;
bool queue_looks_equal(const QueueLook *a, const QueueLook *b);
void queue_look(Queue *q, QueueLook look);
void queue_sample(Queue *q, Stage *s);
const QueueView *queue_present(Queue *q, double alpha);
#endif
