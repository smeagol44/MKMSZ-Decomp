#ifndef AZ_BUILD_H
#define AZ_BUILD_H
/* A character as the game's own data: what a package holds becomes pictures,
 * scripts, commands and sounds in the forms that the game reads, and the
 * numbers that the runtime of moves goes by (act.h). Most of it lies in the
 * character's part of memory; his file in the image only changes its palettes. */
#include "character.h"
#include "image.h"

/* His file in the cartridge and the parts of it. */
enum { FIGHTER_FILE = 0x87, FIGHTER_FILE_ROM = 0x748920, FIGHTER_FILE_SIZE = 0x459e0, FIGHTER_PALETTE = 0x4584c, DOUBLE_PALETTE = 0x458d0 };

/* The game counts from the start of his file, whose place in memory a stage
 * decides. These words are written when it's known. */
typedef struct {
    Word at; /* an address in the character's part, or an offset in the file */
    Word to;
} BuildWord;
typedef struct Build {
    Cast cast;
    uint8_t *region; /* what lies from CAST_AT on */
    BuildWord *word;
    unsigned size, words, words_room;
    Word next_sound; /* where the image has room for the next one */
    Word image[SPRITES_MOST], blank; /* the pictures of his poses, and the one with nothing on it */
    unsigned sprites;
    bool full;
} Build;

/* Everything that a character changes, into an image that a plan may already
 * have changed. A reason is in image->error if it can't be. */
void character_build(Build *out, const Character *character, Image *image, const uint8_t *clean);
void build_free(Build *build);
/* His file has just been loaded to `address`, or a stage begins (0). */
void build_arrives(Machine *s, const Build *build, Word address);

/* Which of his sprites an actor shows, or one of these. For tests. */
enum { SHOWS_NOTHING = -1, SHOWS_THE_GAMES = -2, SHOWS_AN_EFFECT = -3 };
int build_shows(Machine *s, const Build *build, Word actor);

/* ---- Parts of it --------------------------------------------------------- */

/* All pictures of the body, each at at[i] in the result. free() it. */
uint8_t *body_encode(const CharacterPicture *pictures, unsigned count, uint32_t *at, size_t *size);
bool character_icons(Image *image, const Character *character, const uint8_t *clean);
/* The sounds, his voice, and the descriptor that a script's sound has. */
void character_sounds(Build *out, const Character *character, Image *image, uint8_t descriptor[SOUNDS_MOST]);
#endif
