#ifndef AZ_PICTURES_H
#define AZ_PICTURES_H
#include <stdbool.h>
#include <stdint.h>

/* The pictures of one of the image's packages, by the texture slot that
 * load_image_package gives them. */
enum { PICTURE_SLOTS = 0x48c };
/* Of the menus and the story, of a stage, and of the loading screen. */
enum { PACKAGE_STAGE = 0x5d, PACKAGE_MENUS = 0x5e, PACKAGE_LOADING = 0x5f };
typedef struct {
    const uint8_t *texels; /* a palette index each, or two if packed */
    uint16_t row;          /* texels from one row to the next */
    uint16_t width, height;
    bool packed;
} Drawing;
typedef struct Pictures Pictures;

/* rom is the clean image. NULL if it isn't or memory runs out. */
Pictures *pictures_open(const uint8_t *rom, unsigned package);
void pictures_close(Pictures *p);
/* NULL for a slot that the package leaves alone. */
const Drawing *pictures_find(const Pictures *p, unsigned slot);
unsigned drawing_texel(const Drawing *d, int x, int y);

/* A color sheet of the resident code, red in the first byte. The first color
 * of a sheet is clear. */
void sheet_colors(const uint8_t *rom, uint32_t address, uint32_t colors[256]);
#endif
