#ifndef AZ_DONOR_H
#define AZ_DONOR_H
/* The owner's image of Mortal Kombat Trilogy for the Nintendo 64, USA Rev. 2,
 * and the pictures and sounds in it. Nothing of it is ever written to disk. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { DONOR_SIZE = 12 << 20 };
/* Put the bytes of a .v64 or .n64 image in the order of a .z64 one. */
void donor_order(uint8_t *rom, size_t size);
/* Why an image can't be used, or NULL when it is the right one. */
const char *donor_check(const uint8_t *rom, size_t size);

typedef enum {
    ART_FRAME, /* of a fighter: his frame record, all of its parts together */
    ART_PART,  /* of a fighter: one picture record */
    ART_SHARED /* of the game's effects: a picture record by its address */
} ArtKind;
typedef struct {
    int width, height, x, y; /* x, y: from the left and upper edge to his origin */
    int stride, rows;        /* whole blocks of 4 by 2 for a frame */
    uint32_t own_colors;     /* the address of its palette, or 0 for the fighter's */
    uint8_t *pixels;         /* free() it; NULL when something is wrong */
} DonorPicture;
/* `at` is an offset in the fighter's data, or an address for ART_SHARED,
 * which also says where its table of pairs lies in the image. */
DonorPicture donor_picture(const uint8_t *rom, unsigned fighter, ArtKind kind, uint32_t at, uint32_t pairs);
/* `part` drawn over `body`, both by their origins. Takes and frees both. */
DonorPicture picture_over(DonorPicture body, DonorPicture part);
/* A color of the donor (the console's order) as the game keeps them. */
uint16_t donor_color(const uint8_t *rom, uint32_t palette, unsigned index);
unsigned donor_colors(const uint8_t *rom, uint32_t palette);

/* The donor's sounds are packed: the bank's records, and the notes of each
 * event. free() what they return; NULL when something is wrong. */
uint8_t *donor_sound_bank(const uint8_t *rom, size_t *size);
uint8_t *donor_event(const uint8_t *rom, unsigned event, size_t *size);
/* The plain form of a deflate stream, up to `room` bytes. Returns how many,
 * or 0 if it is damaged. */
size_t unpack(const uint8_t *in, size_t size, uint8_t *out, size_t room);
#endif
