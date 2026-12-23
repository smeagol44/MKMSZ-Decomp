#ifndef AURORA_IMAGE_H
#define AURORA_IMAGE_H
#include "media.h"

static inline uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] * 256u + p[1]); }
static inline uint32_t be32(const uint8_t *p) { return ((uint32_t)be16(p) << 16) | be16(p + 2); }
static inline unsigned channel(unsigned v) { return (v & 31) * 255 / 31; }

/* Source palettes are BGR555 with the control bit at the top. */
static inline uint32_t color(uint16_t v)
{
    return channel(v) | channel(v >> 5) << 8 | channel(v >> 10) << 16 |
           (v & 0x8000 ? 0xff000000u : 0);
}

/* Called only after full image authentication. */
bool media_images(FighterMedia *media, const uint8_t *file, uint32_t size, uint32_t offset);
bool temple_load(FighterMedia *m, const uint8_t *rom);
#endif
