/* Private driver: each imported fighter against what the Python reference
 * makes (fighters/recipe.py --images FOLDER). Never run with media in CI.
 *   fighter_compare CLEAN MKT FOLDER */
#include "cartridge.h"
#include "fighter.h"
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
        unsigned regions = 0, bytes = 0;
        for (uint32_t at = 0, last = 0; at < ROM_SIZE; ++at) {
            if (image.data[at] == want[at]) continue;
            ++bytes;
            if (!regions || at > last + 64) {
                if (++regions <= 12) printf("  %x: %02x, not %02x\n", (unsigned)at, image.data[at], want[at]);
            }
            last = at;
        }
        printf("%s: %u bytes differ in %u places. %s\n", names[i], bytes, regions, *image.error ? image.error : "ok");
        bad |= bytes || *image.error;
        free(image.data);
        free(want);
    }
    free(clean);
    free(donor);
    return bad;
}
