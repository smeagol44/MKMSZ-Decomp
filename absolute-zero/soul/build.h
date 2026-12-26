#ifndef AZ_BUILD_H
#define AZ_BUILD_H
/* A character as the game's own data: what a package holds becomes pictures,
 * scripts, commands and sounds in the forms that the game reads, and the
 * numbers that the runtime of moves goes by (act.h). Most of it lies in the
 * character's part of memory; his file in the image only changes its palettes. */
#include "character.h"
#include "image.h"

/* His file in the cartridge and the parts of it. */
enum { FIGHTER_FILE = 0x87, FIGHTER_FILE_ROM = 0x748920, FIGHTER_FILE_SIZE = 0x459e0, FIGHTER_PALETTE = 0x4584c, DOUBLE_PALETTE = 0x458d0,
       FROZEN_PALETTE = 0x45954, PALETTE_BYTES = 256 * 2 };

/* The game counts from the start of his file, whose place in memory a stage
 * decides. These words are written when it's known. */
typedef struct {
    Word at; /* an address in the character's part, or an offset in the file */
    Word to;
} BuildWord;
typedef struct Build {
    Cast cast;
    Regions *owner; /* the loadout, shared by every template in this layout */
    Region *region; /* immutable after construction, copied for each stage */
    Word at;        /* stable address, even while the host buffer grows */
    BuildWord *word;
    unsigned size, words, words_room;
    Word next_sound; /* where the image has room for the next one */
    Word image[SPRITES_MOST], blank; /* the pictures of his poses, and the one with nothing on it */
    unsigned sprites;
    Word retry_size; /* minimum needed if another allocation fenced this build */
    bool full;
} Build;

/* Everything that a character changes, into an image that a plan may already
 * have changed. A reason is in image->error if it can't be. */
uint32_t character_walk(const Character *character, unsigned backwards);
void character_build(Build *out, Regions *layout, const Character *character, Image *image, const uint8_t *clean);
void build_free(Build *build);
/* His file has just been loaded to `address`, or a stage begins (0). */
void build_arrives(Machine *s, const Build *build, Word address);

/* ---- The rival ------------------------------------------------------------ */

/* Scorpion, whom the player meets in Temple, has no file: the game shows the
 * player's body in other colors (kind 0x12). An imported player would meet
 * himself. So the rival gets a body in his own part of memory: that of the
 * game's own fighter, or if there is a `character` that one's. He is the
 * second fighter with pictures and scripts of his own at the same time. How
 * he fights depends on the selected simulation and control source. */
enum { RIVAL_HOOKS = 5, RIVAL_NORMALS = 16, RIVAL_STRIKES = RIVAL_NORMALS + 1, KNOCKBACK_RECORD = 0xb0e30 };
typedef struct {
    Build body;
    Word fall, fall_at[RIVAL_HOOKS]; /* the script of his fall, and the pictures that the game picks from it */
    Word normal[RIVAL_STRIKES], original[RIVAL_STRIKES]; /* independent strike records, indexed by the game selector */
    Word pointer;                    /* the word that tells the game where his file is */
} Rival;
/* Prepare as many independent bodies as needed. Binding the one that
 * replaces the original opponent is a separate game policy. */
bool rival_build(Rival *out, Regions *layout, const Character *character, const uint8_t *clean);
bool rival_fighter(Rival *rival, Regions *layout, const Character *character, Image *image, const uint8_t *clean, bool human);
void rival_bind(const Rival *rival, Image *image);
void rival_free(Rival *rival);
/* A stage has loaded the player's file, or begins. */
void rival_arrives(Machine *s, const Rival *rival);
unsigned rival_hooks(ExtensionHook *hooks);
/* False: go on with the game's own instruction. */
bool rival_service(Machine *s, Word pc, const Rival *rival);

/* Which of his sprites an actor shows, or one of these. For tests. */
enum { SHOWS_NOTHING = -1, SHOWS_THE_GAMES = -2, SHOWS_AN_EFFECT = -3 };
int build_shows(Machine *s, const Build *build, Word actor);

/* ---- Parts of it --------------------------------------------------------- */

/* All pictures of the body, each at at[i] in the result. free() it. */
uint8_t *body_encode(const CharacterPicture *pictures, unsigned count, uint32_t *at, size_t *size);
bool character_icons(Image *image, const Character *character, const uint8_t *clean);
/* The sounds and his voice. */
size_t rival_sounds(Build *body, const Character *character, Image *image);
void character_sounds(Build *out, const Character *character, Image *image);
/* The event that says what a character has for one of the occasions of his voice. */
unsigned character_voice(int occasion);
#endif
