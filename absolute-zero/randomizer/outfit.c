#include "outfit.h"
#include "stage.h"
#include <byward/sha256.h>
#include <math.h>
#include <string.h>

/* The fighter's file and the palette in it; where the game keeps the file,
 * its palettes in use by source, and their colors. */
enum { CLOTHED_FILE = 0x87, PALETTE = 0x4584c, FIGHTER_RESOURCE = 0x291c10, IN_USE = 0xb7a50, COLORS = 0x2e73e0, PALETTES = 0x240,
       PHASES = 64 };

const Clothes subzero_clothes = {
    {0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30,
     0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f},
    31, OWN_SUBZERO};

/* The color that a seed stands for, as the MKMSZ-Randomizer picks it. */
double outfit_seed_hue(const char *seed)
{
    static const char prefix[] = "mkmszr:subzero-outfit:";
    uint8_t digest[32];
    Sha sha;
    sha_init(&sha);
    sha_add(&sha, (const uint8_t *)prefix, sizeof prefix - 1);
    sha_add(&sha, (const uint8_t *)seed, (uint32_t)strlen(seed));
    sha_end(&sha, digest);
    double value = 0;
    for (int i = 0; i < 8; ++i) value = value * 256 + digest[i];
    return value / 18446744073709551616. * 360;
}

/* The same saturation and brightness, another hue. The steps are the
 * reference's, so that halves round to the same side. */
static uint16_t with_hue(uint16_t color, double degrees)
{
    const double r = (color & 31) / 31., g = (color >> 5 & 31) / 31., b = (color >> 10 & 31) / 31.;
    const double v = fmax(r, fmax(g, b)), low = fmin(r, fmin(g, b)), s = v > low ? (v - low) / v : 0;
    const double turn = fmod(fmod(degrees, 360) + 360, 360) / 360 * 6;
    const int sector = (int)turn;
    const double f = turn - sector, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    const double out[6][3] = {{v, t, p}, {q, v, p}, {p, v, t}, {p, q, v}, {t, p, v}, {v, p, q}};
    unsigned c = color & 0x8000u;
    for (int i = 0; i < 3; ++i) c |= (unsigned)rint(out[sector % 6][i] * 31) << 5 * i;
    return (uint16_t)c;
}

uint16_t outfit_color(const Outfit *outfit, OwnColor own, uint16_t color)
{
    static const double hues[] = {[1] = 0, [2] = 120, [3] = 285, [4] = 30, [5] = 55, [6] = 185, [7] = 330};
    const unsigned r = color & 31, g = color >> 5 & 31, b = color >> 10 & 31, top = color & 0x8000u;
    const int mode = outfit->mode;
    if (mode == OUTFIT_OWN || mode == OUTFIT_RAINBOW || (mode <= OWN_GREEN && mode == (int)own)) return color;
    if (mode == OUTFIT_SEED || mode == OUTFIT_HUE) return with_hue(color, outfit->hue);
    if (mode <= 2 && own != OWN_BLUE) { /* red or green, by two swapped channels */
        if (own != OWN_SUBZERO) return (uint16_t)(top | b << 10 | r << 5 | g);
        return (uint16_t)(mode == 1 ? top | r << 10 | g << 5 | b : top | g << 10 | b << 5 | r);
    }
    return with_hue(color, hues[mode]);
}

static uint8_t *palette(const Image *image)
{
    uint32_t start, end;
    image_file(image, CLOTHED_FILE, &start, &end);
    return image->data + start + PALETTE;
}

void image_outfit(Image *image, const Outfit *outfit, const Clothes *clothes)
{
    uint8_t *colors = palette(image);
    for (unsigned i = 0; i < clothes->count; ++i) {
        uint8_t *p = colors + 2 * clothes->entry[i];
        const uint16_t now = outfit_color(outfit, clothes->own, (uint16_t)(p[0] << 8 | p[1]));
        p[0] = (uint8_t)(now >> 8);
        p[1] = (uint8_t)now;
    }
}

void outfit_step(Machine *s, const Image *image, const Clothes *clothes)
{
    const Word file = word_at(s, FIGHTER_RESOURCE);
    const uint8_t *own = palette(image);
    const Outfit now = {OUTFIT_HUE, 225 + (stage_state((const Stage *)(const void *)s)->step % PHASES) * 360. / PHASES};
    if (!file) return;
    for (Word i = 0; i < PALETTES; ++i) {
        const Word entry = IN_USE + 8 * i;
        if (word_at(s, entry) != file + PALETTE || !half_at(s, entry + 4)) continue;
        const Word colors = word_at(s, COLORS + 4 * i);
        for (unsigned k = 0; colors && k < clothes->count; ++k) {
            const uint8_t *p = own + 2 * clothes->entry[k];
            const unsigned c = outfit_color(&now, clothes->own, (uint16_t)(p[0] << 8 | p[1]));
            /* The game has turned the channels around for the console. */
            put16(s, colors + 2 * clothes->entry[k], (c & 31) << 11 | (c >> 5 & 31) << 6 | (c >> 10 & 31) << 1 | 1);
        }
    }
}
