/* No cartridge input. A draw queue made by hand: what the console drops
 * leaves nothing behind, and a face that moves is found again. */
#include "guest.h"
#include "queue.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            fprintf(stderr, "%d: %s\n", __LINE__, #test);                                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

enum { FOCAL = 256, TEXTURE = 5 };
static const Word NODE = 0x80200000, BUCKET = 0x802d0e40, PIXELS = 0x80210000, COLORS = 0x80211000;

/* At twice the focal length and 20 high. */
static void face(Machine *s, unsigned index, int x, int width, bool last)
{
    static const int corner[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    const Word node = NODE + index * 0x58;
    put32(s, index ? node - 0x58 : BUCKET, node);
    if (last) put32(s, node, 0);
    for (Word j = 0; j < 4; ++j) {
        const Word p = node + 8 + 16 * j;
        put16(s, p, x + corner[j][0] * width);
        put16(s, p + 2, corner[j][1] * 20);
        put16(s, p + 4, 2 * FOCAL);
        put16(s, p + 8, corner[j][0] * 96);
        put16(s, p + 10, corner[j][1] * 96);
        put32(s, p + 12, 0x808080ff);
    }
    put16(s, node + 0x4a, TEXTURE);
}

int main(void)
{
    Stage *stage = calloc(1, sizeof(*stage));
    Queue *q = queue_open();
    CHECK(stage && q && machine_open(&stage->machine, &mkmsz_host, &stage->host, sizeof(stage->host)));
    Machine *s = &stage->machine;
    if (setjmp(s->trap)) {
        fprintf(stderr, "%s\n", stage_error(stage));
        return 1;
    }
    for (Word i = 0; i < 9; i += 4) put16(s, 0x802c0f58 + 2 * i, 0x1000);
    put32(s, 0x800bf304, FOCAL);
    put32(s, 0x802e73dc, 0x80220000);
    put16(s, 0x800c1f80, 128);
    put16(s, 0x802e83f0 + TEXTURE * 16, 0x80);
    put16(s, 0x802e83f0 + TEXTURE * 16 + 8, 4);
    put16(s, 0x802e83f0 + TEXTURE * 16 + 10, 4);
    put32(s, 0x800ed940 + TEXTURE * 4, PIXELS);
    put32(s, 0x802e73e0, COLORS);
    put16(s, COLORS, 0xffff);

    /* The first and the third cross the picture and reach beyond four screens. */
    for (int step = 0; step < 3; ++step) {
        face(s, 0, -2000, 4000, false);
        face(s, 1, 10 + 4 * step, 20, false);
        face(s, 2, -100, 3000, false);
        face(s, 3, -80, 20, true);
        queue_sample(q, stage);
        const QueueView *view = queue_present(q, 0.5);
        CHECK(view->count == 2 && !view->missing && view->textures == 1);
        CHECK(view->cut == (step == 0) && view->interpolated == (step ? 2u : 0u));
        /* Halfway from where it was. */
        CHECK(fabsf(view->quads[0].corner[0].x - (float)(10 + 4 * step - (step ? 2 : 0))) < 0.01f);
        CHECK(fabsf(view->quads[1].corner[0].x + 80) < 0.01f);
    }
    queue_close(q);
    machine_close(&stage->machine);
    free(stage);
    return puts("The queue holds"), 0;
}
