/* Private driver: play a scripted stage with an extension and take pictures
 * without a window. Never run with media in CI.
 *   probe ROM [--image FILE] [--stage N] [--retry N] [--run STEPS:PAD,...]
 *         [--shot STEP,STEP,...] [--out FOLDER] [--state STEP,...]
 *         [--set STEP:ADDRESS=VALUE,...] a word of guest memory, for test setups
 * PAD is a hexadecimal mask as in campaign_pad. */
#include "cartridge.h"
#include "extension.h"
#include "visual.h"
#include <byward/lift.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { W = 640, H = 480 };

static uint8_t *load(const char *path, size_t size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *data = malloc(size + 1);
    if (!f || !data || fread(data, 1, size + 1, f) != size) {
        fprintf(stderr, "cannot read %s\n", path);
        exit(1);
    }
    fclose(f);
    return data;
}

static void triangle(uint8_t *out, const QueueView *q, const QueueVertex *a, const QueueVertex *b, const QueueVertex *c)
{
    const float x[] = {W / 2 + 2 * a->x, W / 2 + 2 * b->x, W / 2 + 2 * c->x};
    const float y[] = {H / 2 + 2 * a->y, H / 2 + 2 * b->y, H / 2 + 2 * c->y};
    const float area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
    if (fabsf(area) < 1e-4f) return;
    int x0 = (int)fmaxf(0, floorf(fminf(x[0], fminf(x[1], x[2])))), x1 = (int)fminf(W - 1, ceilf(fmaxf(x[0], fmaxf(x[1], x[2]))));
    int y0 = (int)fmaxf(0, floorf(fminf(y[0], fminf(y[1], y[2])))), y1 = (int)fminf(H - 1, ceilf(fmaxf(y[0], fmaxf(y[1], y[2]))));
    for (int j = y0; j <= y1; ++j)
        for (int i = x0; i <= x1; ++i) {
            const float px = (float)i + .5f, py = (float)j + .5f;
            const float u = ((x[1] - px) * (y[2] - py) - (x[2] - px) * (y[1] - py)) / area;
            const float v = ((x[2] - px) * (y[0] - py) - (x[0] - px) * (y[2] - py)) / area, w = 1 - u - v;
            if (u < 0 || v < 0 || w < 0) continue;
            const int s = (int)((u * a->u + v * b->u + w * c->u) * QUEUE_SIDE), t = (int)((u * a->v + v * b->v + w * c->v) * QUEUE_SIDE);
            const uint32_t texel = q->pixels[(t & (QUEUE_SIDE - 1)) * QUEUE_SIDE + (s & (QUEUE_SIDE - 1))];
            const float alpha = (float)(texel >> 24) * (float)(a->tint >> 24) / 65025.f;
            if (alpha <= 0) continue;
            uint8_t *p = out + 3 * (j * W + i);
            for (int k = 0; k < 3; ++k) {
                const float shade = u * (float)(a->tint >> 8 * k & 255) + v * (float)(b->tint >> 8 * k & 255) +
                                    w * (float)(c->tint >> 8 * k & 255);
                p[k] = (uint8_t)((float)p[k] * (1 - alpha) + alpha * (float)(texel >> 8 * k & 255) * shade / 255.f);
            }
        }
}

static void picture(const StageView *v, const char *folder, unsigned step)
{
    static uint8_t out[W * H * 3];
    char name[512];
    memset(out, 0, sizeof out);
    for (unsigned i = 0; i < v->queue->count; ++i) {
        const QueueVertex *q = v->queue->quads[i].vertex;
        triangle(out, v->queue, &q[0], &q[1], &q[2]);
        triangle(out, v->queue, &q[0], &q[2], &q[3]);
    }
    snprintf(name, sizeof name, "%s/%06u.ppm", folder, step);
    FILE *f = fopen(name, "wb");
    if (!f) return;
    fprintf(f, "P6 %d %d 255\n", W, H);
    fwrite(out, 1, sizeof out, f);
    fclose(f);
}

static bool listed(const char *list, unsigned step)
{
    while (list && *list) {
        char *end;
        const unsigned long from = strtoul(list, &end, 10);
        if (*end == '/') { /* every nth */
            const unsigned long n = strtoul(end + 1, &end, 10);
            if (step >= from && n && (step - from) % n == 0) return true;
        } else if (step == from)
            return true;
        list = *end ? end + 1 : end;
    }
    return false;
}

static void poke(Machine *s, const char *list, unsigned step)
{
    unsigned at, address, value;
    int used;
    while (list && sscanf(list, "%u:%x=%x%n", &at, &address, &value, &used) == 3) {
        if (at == step) put32(s, address, value);
        list += used;
        if (*list++ != ',') break;
    }
}

int main(int argc, char **argv)
{
    const char *image = NULL, *run = "300:0", *shots = NULL, *out = ".", *states = NULL, *sets = NULL;
    unsigned number = 0, retry = 0;
    for (int i = 2; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--image")) image = argv[i + 1];
        else if (!strcmp(argv[i], "--stage")) number = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--retry")) retry = (unsigned)atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--run")) run = argv[i + 1];
        else if (!strcmp(argv[i], "--shot")) shots = argv[i + 1];
        else if (!strcmp(argv[i], "--out")) out = argv[i + 1];
        else if (!strcmp(argv[i], "--state")) states = argv[i + 1];
        else if (!strcmp(argv[i], "--set")) sets = argv[i + 1];
        else return 2;
    }
    if (argc < 2) return 2;
    uint8_t *rom = load(argv[1], ROM_SIZE), *other = image ? load(image, ROM_SIZE) : NULL;
    const Extension extension = {.image = other};
    Stage *s = campaign_extend(rom, ROM_SIZE, number, retry, 2, NULL, false, &extension);
    if (!s || *stage_error(s)) {
        fprintf(stderr, "open: %s\n", stage_error(s));
        return 1;
    }
    Visual *v = visual_open(s);
    const LiftStats begin = lift_stats(stage_machine(s));
    printf("native functions %u of %u\n", begin.live, begin.functions);
    unsigned step = 0;
    int result = 0;
    while (*run && !result) {
        char *end;
        unsigned long steps = strtoul(run, &end, 10), pad = strtoul(*end == ':' ? end + 1 : "0", &end, 16);
        run = *end ? end + 1 : end;
        while (steps--) {
            ++step;
            poke(stage_machine(s), sets, step);
            if (!stage_step(s, (uint16_t)pad) || !visual_sample(v, s)) {
                fprintf(stderr, "step %u: %s\n", step, stage_error(s));
                result = 1;
                break;
            }
            const StageState *t = stage_state(s);
            if (listed(states, step)) {
                printf("%u stage %d act %x x %d y %d hp %d mana %d xp %d lives %d lock %d", step, t->stage, t->player.action,
                       t->player.x, t->player.y, t->player.health, t->mana, t->xp, t->lives, t->lock);
                for (int k = 0; k < t->enemy_count; ++k)
                    printf(" [%d %d hp %d act %x]", t->enemies[k].kind, t->enemies[k].x, t->enemies[k].health, t->enemies[k].action);
                puts("");
            }
            if (listed(shots, step)) picture(visual_present(v, 1), out, step);
        }
    }
    const LiftStats stats = lift_stats(stage_machine(s));
    printf("steps %u calls %llu unproven %llu missing %u\n", step, stats.calls, stats.leftovers, visual_present(v, 1)->misses);
    visual_close(v);
    stage_close(s);
    free(rom);
    free(other);
    return result;
}
