#ifndef AZ_OUTFIT_H
#define AZ_OUTFIT_H
/* Another color for the player's clothing. The palette lies in the fighter's
 * file, 16 bits for each color, and only some of its entries are clothes. */
#include "extension.h"
#include "image.h"

enum { OUTFIT_COLORS = 31 };
/* The choices. From 1 to 7: red, green, purple, orange, yellow, cyan, pink. */
enum { OUTFIT_OWN, OUTFIT_YELLOW = 5, OUTFIT_SEED = 8, OUTFIT_RAINBOW, OUTFIT_HUE };
/* What the clothes are to begin with. Sub-Zero's blue takes red and green by
 * swapped channels, which keeps every shade; another's blue doesn't. */
typedef enum { OWN_SUBZERO, OWN_RED, OWN_GREEN, OWN_BLUE } OwnColor;
typedef struct {
    uint8_t entry[OUTFIT_COLORS], count; /* the clothes */
    OwnColor own;
} Clothes;
extern const Clothes subzero_clothes;

typedef struct {
    int mode;   /* OUTFIT_OWN and so on */
    double hue; /* degrees, for OUTFIT_HUE and OUTFIT_SEED */
} Outfit;
double outfit_seed_hue(const char *seed);
uint16_t outfit_color(const Outfit *outfit, OwnColor own, uint16_t color);
void image_outfit(Image *image, const Outfit *outfit, const Clothes *clothes);
/* The rainbow changes with every step: the colors that are in use now. */
void outfit_step(Machine *s, const Image *image, const Clothes *clothes);
#endif
