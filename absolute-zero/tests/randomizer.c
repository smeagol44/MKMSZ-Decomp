/* The seeds of the Randomizer against those of the reference, without any
 * game data. The digests come from tests/randomizer_reference.py. With
 * --print this writes the same lines for it to compare, and with --image the
 * image that a seed makes of the owner's, which has to stay private. */
#include "cartridge.h"
#include "image.h"
#include <byward/sha256.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    unsigned options, first, count;
    const char *digest;
} Known;
static const Known known[] = {
#include "randomizer_known.inc"
};
#define CHECK(x) \
    if (!(x)) return fprintf(stderr, "line %d: %s\n", __LINE__, #x), 1

/* The bits of `options` name every combination that a plan depends on. */
static PlanOptions combination(unsigned options, unsigned number)
{
    PlanOptions o = {.powers = options & 1, .clears = options & 2, .beatable = options & 4,
                     .shuffle_powers = options & 8, .enemies = options & 16,
                     .required = (int)(options >> 5) - 1};
    Sha s;
    uint8_t digest[32];
    char text[32];
    snprintf(text, sizeof text, "seed %u", number);
    sha_init(&s);
    sha_add(&s, (const uint8_t *)text, (uint32_t)strlen(text));
    sha_end(&s, digest);
    for (int i = 0; i < 8; ++i) snprintf(o.seed + 2 * i, 3, "%02X", digest[i]);
    return o;
}

static unsigned line(const PlanOptions *o, const Plan *p, char *text, unsigned size)
{
    unsigned n = (unsigned)snprintf(text, size, "%s %u %d", o->seed, p->attempt, p->required_xp);
    for (unsigned i = 0; i < p->count; ++i) n += (unsigned)snprintf(text + n, size - n, " %s", reward_info[p->at[i]].key);
    for (unsigned i = 0; i < p->count; ++i) n += (unsigned)snprintf(text + n, size - n, " %u", p->sphere[i] > 0);
    for (unsigned i = 0; i < POWERS; ++i) n += (unsigned)snprintf(text + n, size - n, " %u", p->order[i]);
    for (unsigned i = 0; i < ENEMY_RECORDS; ++i) n += (unsigned)snprintf(text + n, size - n, " %u", p->enemy[i]);
    return n + (unsigned)snprintf(text + n, size - n, "\n");
}

static int write_image(const char *rom, unsigned options, unsigned number, const char *out)
{
    FILE *f = fopen(rom, "rb");
    uint8_t *clean = malloc(ROM_SIZE);
    CHECK(f && clean && fread(clean, 1, ROM_SIZE, f) == ROM_SIZE);
    fclose(f);
    CHECK(cartridge_authentic(clean, ROM_SIZE));
    const PlanOptions o = combination(options, number);
    Plan plan;
    CHECK(plan_make(&o, &plan));
    Image image = image_open(clean);
    CHECK(image.data);
    image_plan(&image, &o, &plan);
    if (*image.error) fprintf(stderr, "%s\n", image.error);
    CHECK(!*image.error && (f = fopen(out, "wb")));
    CHECK(fwrite(image.data, 1, IMAGE_SIZE, f) == IMAGE_SIZE && !fclose(f));
    free(image.data);
    free(clean);
    return 0;
}

int main(int argc, char **argv)
{
    static char text[8192];
    if (argc == 6 && !strcmp(argv[1], "--image"))
        return write_image(argv[2], (unsigned)atoi(argv[3]), (unsigned)atoi(argv[4]), argv[5]);
    if (argc == 5 && !strcmp(argv[1], "--print")) {
        unsigned options, first, count;
        if (sscanf(argv[2], "%u", &options) != 1 || sscanf(argv[3], "%u", &first) != 1 || sscanf(argv[4], "%u", &count) != 1) return 2;
        for (unsigned i = first; i < first + count; ++i) {
            const PlanOptions o = combination(options, i);
            Plan plan;
            CHECK(plan_make(&o, &plan));
            line(&o, &plan, text, sizeof text);
            fputs(text, stdout);
        }
        return 0;
    }
    for (unsigned k = 0; k < sizeof known / sizeof *known; ++k) {
        Sha s;
        uint8_t digest[32];
        char hex[65];
        sha_init(&s);
        for (unsigned i = known[k].first; i < known[k].first + known[k].count; ++i) {
            const PlanOptions o = combination(known[k].options, i);
            Plan plan;
            CHECK(plan_make(&o, &plan));
            sha_add(&s, (const uint8_t *)text, line(&o, &plan, text, sizeof text));
            CHECK(plan_describe(&o, &plan, text, sizeof text) < sizeof text);
        }
        sha_end(&s, digest);
        for (int i = 0; i < 32; ++i) snprintf(hex + 2 * i, 3, "%02x", digest[i]);
        if (strcmp(hex, known[k].digest)) {
            fprintf(stderr, "options %u: %s\n", known[k].options, hex);
            return 1;
        }
    }
    char seed[SEED_LENGTH + 1];
    seed_from_text("0123456789abcdef", seed);
    CHECK(!strcmp(seed, "0123456789ABCDEF"));
    seed_from_text("Kuai Liang", seed);
    CHECK(strlen(seed) == SEED_LENGTH && strspn(seed, "0123456789ABCDEF") == SEED_LENGTH);
    CHECK(clear_place(9) < 0 && places[clear_place(4)].stage == 4);
    for (int i = 0; i < REWARDS; ++i) CHECK(reward_info[i].item < 0 || reward_of_item(reward_info[i].item) == (Reward)i);
    puts("randomizer: seeds as in the reference");
    return 0;
}
