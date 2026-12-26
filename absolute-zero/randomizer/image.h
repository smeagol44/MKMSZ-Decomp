#ifndef AZ_IMAGE_H
#define AZ_IMAGE_H
/* The seed's own copy of the owner's image, in memory only. It carries what a
 * plan changes about data and instructions: which picture and reward each
 * pickup has, the stages' picture files with the added ones, enemies, the
 * order and price of powers. What happens during play belongs to run.c. */
#include "plan.h"
#include <stddef.h>

/* The console's largest cartridge is twice the game's. Added files go into
 * the second half, one megabyte for each stage. */
enum { IMAGE_SIZE = 0x2000000, IMAGE_FILES = 0x1000000 };
/* Where the game calls the Randomizer. The console's exception vectors lie
 * here, which the engine doesn't use, so no code of the game is there.
 * Offsets in its memory. */
enum { AWARD_PC = 0x200, TEMPLE_AWARD_PC = 0x208 };

typedef struct {
    uint8_t *data;
    char error[96]; /* empty while all is well */
} Image;
/* From a clean image. NULL data: no memory. free(data) in the end. */
Image image_open(const uint8_t *rom);
void image_training(Image *image, const uint8_t *rom, uint32_t pictures[REWARDS]);
void image_plan(Image *image, const PlanOptions *options, const Plan *plan);

/* The words that decide which power comes first, second and so on, for another
 * order during play. They are resident code. `words` has room for all. */
enum { POWER_WORDS = 11, POWER_ICONS = 0xa6bb0, POWER_HELP = 0xa78a0 };
typedef struct {
    uint32_t at, now; /* offset in the image */
} PowerWord;
void image_power_words(const uint8_t *order, PowerWord *words);
/* Where the game finds the colors of the drawn pictures (drawn.h): in its
 * memory below its own code, behind what the console keeps there. */
enum { DRAWN_PALETTES = 0x340, DRAWN_PALETTE_SIZE = 0x28 };

/* For the parts of the module that edit an image. A guard that fails leaves
 * the first reason in `error`, and nothing is written after that. */
uint32_t image_word(const Image *image, uint32_t at);
void image_expect(Image *image, uint32_t at, uint32_t old, uint32_t now);
void image_put(Image *image, uint32_t at, uint32_t now);
void image_fail(Image *image, const char *reason, uint32_t at);
/* No stage has a limit of experience of its own any more. */
void image_open_levels(Image *image);
/* A file of the image's table, by number. */
void image_file(const Image *image, uint32_t file, uint32_t *start, uint32_t *end);
/* Recode one of the four files of the Lin Kuei-type enemies with 16 colours,
 * so that two of them fit where Water keeps its own (compact.c). */
void image_compact(Image *image, uint32_t file);
#endif
