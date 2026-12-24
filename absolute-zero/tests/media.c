#include "cartridge.h"
#include "media.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { fprintf(stderr, "media check at %d\n", __LINE__); return 1; } } while (0)

int main(void)
{
    FighterMedia m;
    uint8_t *wrong = calloc(1, ROM_SIZE);
    CHECK(wrong && !media_open(&m, wrong, ROM_SIZE-1));
    CHECK(!media_open(&m, wrong, ROM_SIZE));
    free(wrong);

    /* Fabricated two-row block followed by a run of one transparent tile.
     * Model 0, code 0, pattern 1. Then code 13 and extra bit 0. */
    uint32_t words[8] = {0x05000000, 0x14ac, 0x00020008, 0x003a0000};
    uint16_t model[60] = {2, 1};
    model[2+2] = 2;   /* bits per index */
    model[2+3] = 1;
    model[2+16] = 1;
    uint8_t *dict = (uint8_t *)model + 4 + 104;
    dict[2] = 0x1b;
    dict[3] = 0xe4;
    m.models = malloc(sizeof(model));
    CHECK(m.models);
    memcpy(m.models, model, sizeof(model));
    m.size = sizeof(words);
    m.model_offset = 0x14ac;
    m.words = words;
    for (int i = 0; i < 4; ++i) m.palette[i] = i * 9;
    uint32_t out[16];
    const uint32_t expected[16] = {0,9,18,27,0,0,0,0,27,18,9,0,0,0,0,0};
    CHECK(media_frame(&m, 0, 8, 2, out));
    CHECK(!memcmp(out, expected, sizeof(out)));
    CHECK(!media_frame(&m, 1, 8, 2, out));
    CHECK(!media_frame(&m, 0, 9, 2, out));
    CHECK(!media_frame(&m, UINT32_MAX-3, 8, 2, out));
    free(m.models);
    return 0;
}
