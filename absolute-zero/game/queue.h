#ifndef AURORA_QUEUE_H
#define AURORA_QUEUE_H
#include "stage.h"

/* No guest pointers cross the presentation boundary. The atlas belongs to
 * the simulation sample and survives all presentations of that sample. */
enum { QUEUE_SIDE = 2048, QUEUE_LIMIT = 1000 };
typedef struct {
    float x, y, u, v;
    uint32_t tint;
} QueueVertex;
typedef struct {
    QueueVertex vertex[4];
} QueueQuad;
typedef struct {
    const uint32_t *pixels;
    unsigned rows, count, textures, missing, interpolated;
    bool cut;
    QueueQuad quads[QUEUE_LIMIT];
} QueueView;
typedef struct Queue Queue;
Queue *queue_open(void);
void queue_close(Queue *q);
void queue_sample(Queue *q, Stage *s);
const QueueView *queue_present(Queue *q, double alpha);
#endif
