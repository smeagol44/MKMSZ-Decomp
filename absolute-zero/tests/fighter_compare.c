/* Private driver: each imported fighter and voice against what the Python
 * reference makes (fighters/recipe.py --images FOLDER). Never run with media in CI.
 *   fighter_compare CLEAN MKT FOLDER */
#include "cartridge.h"
#include "fighter.h"
#include "voice.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static bool differ(const Image *image, const uint8_t *want, const char *name)
{
    unsigned regions = 0, bytes = 0;
    for (uint32_t at = 0, last = 0; at < ROM_SIZE; ++at) {
        if (image->data[at] == want[at]) continue;
        ++bytes;
        if ((!regions || at > last + 64) && ++regions <= 12) printf("  %x: %02x, not %02x\n", (unsigned)at, image->data[at], want[at]);
        last = at;
    }
    printf("%s: %u bytes differ in %u places. %s\n", name, bytes, regions, *image->error ? image->error : "ok");
    return bytes || *image->error;
}

int main(int argc, char **argv)
{
    static const char *const names[IMPORTS] = {"sektor", "reptile", "rayden", "cyber-smoke"};
    if (argc != 4) return 2;
    uint8_t *clean = load(argv[1], ROM_SIZE), *donor = load(argv[2], DONOR_SIZE);
    const char *problem = donor_check(donor, DONOR_SIZE);
    int bad = problem != NULL;
    if (problem) puts(problem);
    for (unsigned i = 0; i < IMPORTS; ++i) {
        char path[1024];
        snprintf(path, sizeof path, "%s/%s.z64", argv[3], names[i]);
        uint8_t *want = load(path, ROM_SIZE);
        Image image = image_open(clean);
        image_fighter(&image, fighter_import(i), clean, donor);
        bad |= differ(&image, want, names[i]);
        free(image.data);
        free(want);
    }
    for (int voice = 0; voice < VOICES; ++voice) {
        char path[1024], name[16];
        snprintf(name, sizeof name, "voice-%d", voice);
        snprintf(path, sizeof path, "%s/%s.z64", argv[3], name);
        uint8_t *want = load(path, ROM_SIZE);
        Image image = image_open(clean);
        image_toasty(&image, clean, donor);
        image_voice(&image, clean, donor, voice);
        bad |= differ(&image, want, name);
        free(image.data);
        free(want);
    }
    free(clean);
    free(donor);
    return bad;
}
