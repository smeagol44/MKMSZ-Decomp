#ifndef AZ_FIGHTER_H
#define AZ_FIGHTER_H
/* Another fighter in place of Sub-Zero, made in memory from the owner's two
 * images. The recipes in fighters/ say how, and recipe.py there writes them. */
#include "donor.h"
#include "image.h"
#include "outfit.h"

typedef struct {
    uint8_t to[32]; /* the donor's colors to the 16 of the body */
} FighterMap;
/* A pose of the body: the donor's record, for some with a second one drawn
 * over it, in one of the groups that share a code. */
typedef struct {
    uint16_t body, over;
    uint8_t group, left, top; /* blank columns and rows, so that blocks repeat */
    int8_t shift;             /* of the origin */
    uint8_t map, over_map;
} FighterFrame;
typedef struct {
    uint32_t to;
    ArtKind kind;
    uint32_t from, pairs;
    uint8_t shift, mirror, packed; /* shift: added to every color but 0 */
} FighterArt;
typedef struct {
    uint32_t to, from, count;
} FighterColors;
typedef struct {
    uint32_t to;
    enum { COPY_GAME, COPY_DONOR, COPY_SOUNDS, COPY_TRACK } kind;
    uint32_t from, size; /* from: for a track, event << 16 | place */
} FighterCopy;

typedef struct {
    ArtKind kind;
    uint8_t mirror, outline, skip; /* skip: a color that isn't drawn */
    uint32_t from, pairs, palette;
    int x, y;
    double shade;
} IconLayer;
enum { NO_OUTLINE = -1 };
typedef struct {
    enum { ICON_STOCK, ICON_EMPTY, ICON_DRAWN } look;
    int first, count; /* layers */
    int size[2];
    double x, y, radius; /* of the glow behind them */
    uint32_t inner, outer;
    int crop[3];
    int32_t outline;
} IconPlan;

typedef struct {
    const char *title;
    unsigned donor, merge, groups;
    uint32_t body, body_end;
    uint32_t code_size;
    uint64_t sum; /* the start of the SHA-256 of his finished file */
    uint32_t tier[2]; /* a power that needs another one's place in the order */
    Clothes clothes;
    const FighterMap *maps;
    const FighterFrame *frames;
    const FighterArt *art;
    const FighterColors *colors;
    const FighterCopy *copies;
    size_t maps_count, frames_count, art_count, colors_count, copies_count;
    const uint8_t *order;
    const uint32_t *words; /* place, count, the words, and so on until 0 */
    const IconLayer *layers;
    const IconPlan *icons; /* one for each power */
    const char *const *help;
} Fighter;

/* His file in the cartridge and the parts of it. */
enum { FIGHTER_FILE = 0x87, FIGHTER_FILE_ROM = 0x748920, FIGHTER_FILE_SIZE = 0x459e0, FIGHTER_POSES = 0x14ac, FIGHTER_POSES_END = 0x41684, FIGHTER_PALETTE = 0x4584c };
/* His code, where it waits in the image and where it runs: past the
 * console's memory, in a part that the engine leaves alone (stage.c). */
enum { FIGHTER_CODE_ROM = 0xf10000, FIGHTER_CODE = 0x640000 };
enum { IMPORTS = 4 };
/* In the order of the menu: Sektor, Reptile, Rayden, Cyber Smoke. */
const Fighter *fighter_import(unsigned index);

/* Everything that he changes, into an image that a plan may already have
 * changed. `clean` and `donor` have passed their checks. */
void image_fighter(Image *image, const Fighter *f, const uint8_t *clean, const uint8_t *donor);
/* Parts of it. The file's palette has to be there before the poses. */
bool fighter_body(uint8_t *file, const Fighter *f, const uint8_t *donor);
bool fighter_icons(Image *image, const Fighter *f, const uint8_t *clean, const uint8_t *donor);
#endif
