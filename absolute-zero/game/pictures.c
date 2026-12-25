/* Reads what src/n64/resident/render/load_image_package.c installs, straight
 * from the owner's image and without a running game. */
#include "pictures.h"
#include "cartridge.h"
#include "temple.h"
#include <stdlib.h>
#include <string.h>

struct Pictures {
    Drawing drawings[PICTURE_SLOTS];
    uint8_t bytes[];
};

static uint32_t big32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static unsigned big16(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }

Pictures *pictures_open(const uint8_t *rom, unsigned package)
{
    enum { FILES = 0xa5010, LARGEST = 0x200000, HEADER = 12 };
    const uint8_t *row = rom + FILES + 12 * package;
    const uint32_t start = big32(row), end = big32(row + 4);
    if (package > 0xff || start < 0x1000 || end < start + 8 || end > ROM_SIZE) return NULL;
    const uint32_t size = big32(rom + start);
    if (size < 8 || size > LARGEST) return NULL;
    Pictures *p = calloc(1, sizeof(*p) + size);
    if (!p) return NULL;
    temple_unpack(rom, start, end - start, p->bytes);
    size_t at = 8;
    for (uint32_t i = big32(p->bytes); i; --i) {
        if (at + HEADER > size) break;
        const uint8_t *h = p->bytes + at;
        const unsigned width = big16(h + 4), slot = big16(h + 8);
        Drawing d = {.texels = h + HEADER, .row = (uint16_t)(width & 0xff ? width & 0xff : 256),
                     .height = (uint16_t)big16(h + 6), .packed = (h[0] & 0x80) != 0};
        d.width = (uint16_t)(width >> 8 ? width >> 8 : d.row);
        const size_t bytes = (size_t)(d.packed ? d.row / 2 : d.row) * d.height;
        at += HEADER + bytes;
        if (at > size) break;
        if (slot < PICTURE_SLOTS && d.width <= d.row) p->drawings[slot] = d;
        at = (at + 3) & ~(size_t)3;
    }
    return p;
}

void pictures_close(Pictures *p) { free(p); }

const Drawing *pictures_find(const Pictures *p, unsigned slot)
{
    return p && slot < PICTURE_SLOTS && p->drawings[slot].texels ? &p->drawings[slot] : NULL;
}

unsigned drawing_texel(const Drawing *d, int x, int y)
{
    if (x < 0 || y < 0 || x >= d->width || y >= d->height) return 0;
    const int at = y * d->row + x;
    return d->packed ? (d->texels[at / 2] >> (at & 1 ? 0 : 4)) & 15 : d->texels[at];
}

void sheet_colors(const uint8_t *rom, uint32_t address, uint32_t colors[256])
{
    /* Two words of size, then colors with blue on top. */
    const uint8_t *p = rom + (address - 0x7ffff400u) + 4;
    for (int i = 0; i < 256; ++i) {
        const unsigned c = big16(p + 2 * i), r = c & 31, g = c >> 5 & 31, b = c >> 10 & 31;
        colors[i] = c ? 0xff000000u | (b * 255 / 31) << 16 | (g * 255 / 31) << 8 | r * 255 / 31 : 0;
    }
}
