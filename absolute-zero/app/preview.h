#ifndef AZ_PREVIEW_H
#define AZ_PREVIEW_H
#include "queue.h"

/* A local disposable thumbnail, separate from the replay and its inputs. */
enum { STILL_W = 240, STILL_H = 144 };
typedef struct {
    uint32_t pixels[STILL_H][STILL_W];
} Still;
Still *preview_take(const QueueView *q);
Still *preview_read(const char *path);
void preview_save(const char *path, const Still *still);
void preview_remove(const char *path);
#endif
