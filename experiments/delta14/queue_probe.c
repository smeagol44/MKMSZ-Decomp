/* Delta XIV queue probe.
 *
 * Runs Temple twice in lockstep from the owner's image. The reference
 * instance re-enables the original sprite, shadow and scene producers so
 * the game fills its own 1,024 draw buckets. The comparison instance keeps
 * Aurora's production hooks and feeds visual.c exactly as the application
 * does. Bucket emission (draw_emit_buckets) stays hooked, so the queue can
 * be read after each step and no display list or texture upload is made.
 *
 * Output is JSON lines of coordinates, keys and identifiers only. No
 * pixels, palettes or decoded media are written.
 *
 *   queue_probe ROM [--every N] [--steps a,b,c] [--retry R] [--check] [--classic]
 *               [--more-producers]
 *
 * --classic (patched build only) orders just the faces that the 320x240
 * game submits, for a node-by-node comparison with the queue.
 */
#include "machine.h"
#include "visual.h"
#include <stdio.h>
#include <stdlib.h>

enum { BUCKETS = 1024, NODE = 0x58, MAX_PICK = 256 };
#define HEADS 0x802d0e40u

/* Entries that the production stage skips and the probe restores. The
 * names are from config/functions.tsv. Emission, uploads, lighting and
 * frame setup stay hooked. */
static const struct { Word entry; const char *name; } producers[] = {
    {0x8001dc00, "draw_project_sprite_bands"},
    {0x8001eae4, "draw_submit_by_texture"},
    {0x8001ebb8, "draw_prepend_node"},
    {0x80019c24, "scene_draw_camera_leaf"},
    {0x80019114, "scene_draw_model_in_range"},
    {0x8001a60c, "scene_draw_layer_sprites"},
    {0x8001a8e0, "actor_draw_flat_black_quad"},
    {0x8001aae8, "actor_draw_inverted_quad"},
};

/* --more-producers also restores text and stage lighting. The default
 * queue is the eight entries above; this is a separate run. */
static const struct { Word entry; const char *name; } more[] = {
    {0x8001ca88, "glyph_draw_aligned_text"},
    {0x8001d1bc, "glyph_draw_fixed_text"},
    {0x8001d3f0, "text_draw_repeated_digit"},
    {0x8001d474, "text_draw_repeated_digit_aligned"},
    {0x8001d520, "glyph_draw_at_cursor"},
    {0x80024f74, "actor_apply_stage_lighting"},
};

static void unhook(Stage *s, bool extra)
{
    for (unsigned i = 0; i < sizeof(producers) / sizeof(producers[0]); ++i)
        s->hooks[(producers[i].entry - 0x80000000u) / 4] = 0;
    for (unsigned i = 0; extra && i < sizeof(more) / sizeof(more[0]); ++i)
        s->hooks[(more[i].entry - 0x80000000u) / 4] = 0;
}

/* draw_begin_frame is hooked: clear the heads as it does. */
static void clear_heads(Stage *s)
{
    for (unsigned i = 0; i < BUCKETS; ++i) {
        put32(s, HEADS + i * NODE, 0);
        put16(s, HEADS + i * NODE + 0x4a, 0xffff);
    }
}

static int shalf(Stage *s, Word a) { return (int16_t)half_at(s, a); }
static int sword(Stage *s, Word a) { return (Signed)word_at(s, a); }

static void dump_globals(Stage *s, FILE *o)
{
    fprintf(o, "\"camera\":[%d,%d,%d],\"offset\":[%d,%d,%d],\"view\":[", sword(s, 0x80111e44),
            sword(s, 0x80111e48), sword(s, 0x80111e4c), sword(s, 0x802c0f6c), sword(s, 0x802c0f70),
            sword(s, 0x802c0f74));
    for (int i = 0; i < 9; ++i)
        fprintf(o, "%s%d", i ? "," : "", shalf(s, 0x8009a930 + 2 * i));
    fprintf(o, ",%d,%d,%d],\"sprite_shift\":%d,\"scene_shift\":%d,\"view_path\":[%d,%d],\"near\":%d,"
            "\"focal\":%.3f,\"layers_off\":%d,\"alpha_faces\":%d,\"brightness\":%d,\"strip_key\":%d",
            sword(s, 0x8009a930 + 0x14), sword(s, 0x8009a930 + 0x18), sword(s, 0x8009a930 + 0x1c),
            sword(s, 0x8009f714), sword(s, 0x8009f718), sword(s, 0x8009f720), sword(s, 0x8009a90c),
            sword(s, 0x800bf304), real32(word_at(s, 0x802c1a08)), sword(s, 0x8009fbf0),
            shalf(s, 0x8009f71c), sword(s, 0x800c1f80), sword(s, 0x800b7590));
}

static void dump_actors(Stage *s, FILE *o)
{
    fprintf(o, ",\"actors\":[");
    int n = 0;
    for (Word a = word_at(s, 0x80111c98); a && n < 256; a = word_at(s, a), ++n)
        fprintf(o, "%s{\"a\":%u,\"kind\":%d,\"flags\":%u,\"render\":%u,\"layer\":%d,\"ec\":%u,"
                "\"tex\":%u,\"pal\":%u,\"pos\":[%d,%d,%d],\"saved\":[%d,%d,%d],\"floor\":%d,"
                "\"wh\":[%u,%u],\"d8\":%d,\"ae\":%u,\"tag\":%u,\"angle\":%d}",
                n ? "," : "", a, shalf(s, a + 8), word_at(s, a + 0x64), half_at(s, a + 0x8c), shalf(s, a + 0x5c),
                half_at(s, a + 0xec), half_at(s, a + 0x9c), half_at(s, a + 0x9e), sword(s, a + 0x2c),
                sword(s, a + 0x30), sword(s, a + 0x34), sword(s, a + 0x38), sword(s, a + 0x3c),
                sword(s, a + 0x40), sword(s, a + 12), half_at(s, a + 0x6e), half_at(s, a + 0x70),
                sword(s, a + 0xd8), half_at(s, a + 0xae), half_at(s, a + 0x78), sword(s, a + 0x4c));
    fprintf(o, "]");
}

/* Emission order is bucket 1023 down to 0, each list head first. */
static unsigned dump_queue(Stage *s, FILE *o)
{
    unsigned n = 0;
    fprintf(o, ",\"queue\":[");
    for (int b = BUCKETS - 1; b >= 0; --b) {
        unsigned guard = 0;
        for (Word p = word_at(s, HEADS + b * NODE); p && guard < 1000; p = word_at(s, p), ++guard) {
            fprintf(o, "%s{\"b\":%d,\"k\":%u,\"tex\":%u,\"pal\":%u,\"mode\":%u,\"tiles\":%u,\"v\":[", n++ ? "," : "",
                    b, half_at(s, p + 0x48), half_at(s, p + 0x4a), half_at(s, p + 0x4c), word_at(s, p + 0x50),
                    word_at(s, p + 4) ? 1u : 0u);
            for (int i = 0; i < 4; ++i) {
                Word v = p + 8 + 16 * i;
                fprintf(o, "%s[%d,%d,%d,%d,%d,%u,%u,%u,%u]", i ? "," : "", shalf(s, v), shalf(s, v + 2),
                        shalf(s, v + 4), shalf(s, v + 8), shalf(s, v + 10), byte_at(s, v + 12),
                        byte_at(s, v + 13), byte_at(s, v + 14), byte_at(s, v + 15));
            }
            fprintf(o, "]}");
        }
    }
    fprintf(o, "]");
    return n;
}

static void dump_aurora(const StageView *v, FILE *o)
{
    fprintf(o, ",\"aurora\":{\"sprites\":[");
    for (unsigned i = 0; i < v->count; ++i) {
        const SpriteView *p = &v->actors[i];
        fprintf(o, "%s{\"image\":%u,\"wh\":[%d,%d],\"x\":%.3f,\"y\":%.3f,\"w\":%.3f,\"h\":%.3f,\"ground\":%.3f,"
                "\"shadow\":%d,\"rope\":%d,\"flip\":[%d,%d]}",
                i ? "," : "", p->image, p->w, p->h, p->x, p->y, p->width, p->height, p->ground, p->shadow,
                p->rope, p->flip_x, p->flip_y);
    }
    fprintf(o, "],\"quads\":[");
    if (v->scene)
        for (unsigned i = 0; i < v->scene->count; ++i) {
            const TempleQuad *q = &v->scene->quads[i];
            fprintf(o, "%s{\"d\":%d,\"o\":%d,", i ? "," : "", q->depth, q->order);
#ifdef AURORA_V
            fprintf(o, "\"key\":%u,\"tex\":%u,\"classic\":%d,", q->key, q->texture, q->classic);
#endif
            fprintf(o, "\"p\":[");
            for (int j = 0; j < 4; ++j)
                fprintf(o, "%s[%.3f,%.3f]", j ? "," : "", q->p[j].x, q->p[j].y);
            fprintf(o, "]}");
        }
    fprintf(o, "]");
#ifdef AURORA_V
    fprintf(o, ",\"layers_drawn\":%d,\"dropped\":%u,\"keys\":[", v->layers_drawn, v->dropped);
    for (unsigned i = 0; i < v->count; ++i)
        fprintf(o, "%s[%u,%u]", i ? "," : "", v->actors[i].key, v->actors[i].texture);
    fprintf(o, "],\"silhouettes\":[");
    for (unsigned i = 0; i < v->silhouette_count; ++i) {
        const SpriteView *p = &v->silhouettes[i];
        fprintf(o, "%s{\"x\":%.3f,\"y\":%.3f,\"w\":%.3f,\"h\":%.3f,\"tex\":%u}", i ? "," : "", p->x, p->y,
                p->width, p->height, p->texture);
    }
    fprintf(o, "],\"order\":[");
    for (unsigned i = 0; i < v->order_count; ++i)
        fprintf(o, "%s[%u,%u]", i ? "," : "", v->order[i].kind, v->order[i].index);
    fprintf(o, "]");
#endif
    fprintf(o, "}");
}

static bool same_state(const StageState *a, const StageState *b)
{
    if (a->step != b->step || a->selector != b->selector || a->gates != b->gates || a->lives != b->lives ||
        a->stage != b->stage || a->xp != b->xp || a->mana != b->mana || a->enemy_count != b->enemy_count ||
        memcmp(&a->player, &b->player, sizeof(a->player)) || memcmp(a->columns, b->columns, sizeof(a->columns)))
        return false;
    for (int i = 0; i < a->enemy_count; ++i)
        if (memcmp(&a->enemies[i], &b->enemies[i], sizeof(a->enemies[i]))) return false;
    return true;
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: queue_probe ROM [--every N] [--steps a,b] [--retry R] [--check] [--classic] "
                        "[--more-producers]\n");
        return 2;
    }
    unsigned every = 0, retry = 0, picks[MAX_PICK], npick = 0;
    bool check = false, classic = false, extra = false;
    for (int i = 2; i < argc; ++i) {
        if (!strcmp(argv[i], "--every") && i + 1 < argc) every = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--retry") && i + 1 < argc) retry = (unsigned)atoi(argv[++i]);
        else if (!strcmp(argv[i], "--check")) check = true;
        else if (!strcmp(argv[i], "--classic")) classic = true;
        else if (!strcmp(argv[i], "--more-producers")) extra = true;
        else if (!strcmp(argv[i], "--steps") && i + 1 < argc) {
            for (char *p = argv[++i]; *p && npick < MAX_PICK;) {
                picks[npick++] = (unsigned)strtoul(p, &p, 10);
                if (*p == ',') ++p;
            }
        } else {
            fprintf(stderr, "unknown argument %s\n", argv[i]);
            return 2;
        }
    }
    FILE *f = fopen(argv[1], "rb");
    uint8_t *rom = malloc(ROM_SIZE + 1);
    if (!f || !rom || fread(rom, 1, ROM_SIZE + 1, f) != ROM_SIZE) {
        fprintf(stderr, "cannot read image\n");
        return 1;
    }
    fclose(f);
    Stage *ref = stage_open(rom, ROM_SIZE, retry), *app = stage_open(rom, ROM_SIZE, retry);
    if (!ref || !app || *stage_error(ref) || *stage_error(app)) {
        fprintf(stderr, "stage: %s / %s\n", stage_error(ref), stage_error(app));
        return 1;
    }
    unhook(ref, extra);
    Visual *visual = visual_open(app);
    if (!visual) {
        fprintf(stderr, "visual_open failed\n");
        return 1;
    }
#ifdef AURORA_V
    visual_classic(visual, classic);
#else
    if (classic) {
        fprintf(stderr, "--classic needs the patched build\n");
        return 2;
    }
#endif
    unsigned length = retry ? 420 : TAPE_LENGTH, divergent = 0, frames = 0;
    unsigned long long nodes = 0;
    for (unsigned i = 0; i < length; ++i) {
        uint16_t pad = retry ? (i < 180 || i >= 360 ? 0 : i < 300 ? 0x8004 : 0x1010) : stage_pad(i);
        clear_heads(ref);
        if (!stage_step(ref, pad) || !stage_step(app, pad)) {
            fprintf(stderr, "step %u: %s / %s\n", i, stage_error(ref), stage_error(app));
            return 1;
        }
        if (!same_state(stage_state(ref), stage_state(app))) {
            if (!divergent) fprintf(stderr, "first state divergence at step %u\n", i + 1);
            ++divergent;
        }
        if (!visual_sample(visual, app)) {
            fprintf(stderr, "visual_sample failed at %u\n", i + 1);
            return 1;
        }
        bool want = every && (i + 1) % every == 0;
        for (unsigned k = 0; k < npick; ++k) want |= picks[k] == i + 1;
        if (!want || check) continue;
        const StageView *v = visual_present(visual, 1.0);
        printf("{\"step\":%u,", i + 1);
        dump_globals(ref, stdout);
        dump_actors(ref, stdout);
        nodes += dump_queue(ref, stdout);
        dump_aurora(v, stdout);
        puts("}");
        ++frames;
    }
    fprintf(stderr, "steps %u, divergent steps %u, frames %u, nodes %llu, final step %u stage %d\n", length,
            divergent, frames, nodes, stage_state(ref)->step, stage_state(ref)->stage);
    visual_close(visual);
    stage_close(ref);
    stage_close(app);
    free(rom);
    return divergent ? 3 : 0;
}
