#ifndef AZ_QUEUE_H
#define AZ_QUEUE_H
#include "stage.h"
#include <byward/scene.h>

/* No guest pointers cross the presentation boundary. The atlas belongs to
 * the simulation sample and survives all presentations of that sample. */
enum { QUEUE_SIDE = 2048, QUEUE_LIMIT = 1000 };
typedef struct {
    const uint32_t *pixels;
    unsigned rows, count, textures, missing, interpolated;
    bool cut;
    float focal; /* the console shows 160 x 120 units around the middle at this distance */
    SceneQuad quads[QUEUE_LIMIT];
} QueueView;
typedef struct Queue Queue;
Queue *queue_open(void);
void queue_close(Queue *q);
void queue_sample(Queue *q, Stage *s);
const QueueView *queue_present(Queue *q, double alpha);
#endif
