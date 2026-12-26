#ifndef AZ_CHARACTER_H
#define AZ_CHARACTER_H
/* A character package of this game, read and checked, with everything in it
 * as numbers. docs/soul.md describes the files. No image of a cartridge is
 * needed for this part; build.h puts a character into the game. */
#include "act.h"
#include "outfit.h"

enum {
    SPRITES_MOST = 512, PICTURES_MOST = 128, TOKENS_MOST = 4096, ROWS_MOST = 512, PALETTES_MOST = 24, WAVES_MOST = 28,
    PHASES_MOST = 24, ANY_MOST = 4, LAYERS_MOST = 4, PLAYS_MOST = 8, OPTIONS_MOST = 40, ICON_SIDE = 28, HELP_SIZE = 200,
    BODY_COLORS = 32, ART_COLORS_MOST = 32
};
typedef char CharacterName[SOUL_ID];

typedef struct {
    CharacterName name;
    int width, height, x, y; /* x, y: from the left and upper edge to his place */
    bool told;               /* his package says where that is */
    bool leans;              /* a picture of a move that is shown on his own place */
    uint8_t *pixels;         /* numbers of colors, 0 for none */
} CharacterPicture;
typedef struct {
    CharacterName name;
    int count; /* with 0 */
    uint16_t color[ART_COLORS_MOST]; /* as the game keeps them */
} CharacterPalette;

typedef enum { TOKEN_END, TOKEN_SHOW, TOKEN_QUICK, TOKEN_GO, TOKEN_FLIP, TOKEN_MOVE, TOKEN_RATE, TOKEN_SOUND } TokenKind;
typedef struct {
    uint8_t kind;
    int16_t a, b; /* SHOW, QUICK: the sprite and how far down; GO: a token */
} CharacterToken;
typedef struct {
    CharacterName name;
    int first, frames; /* the first token; pictures in the first phase */
    bool plain;        /* nothing but pictures there */
} CharacterAnimation;

typedef struct {
    int16_t first, count;
} RowList;
typedef struct {
    int16_t picture, steps, down;
} CharacterRow;
typedef struct {
    CharacterName name;
    int palette, impact_palette, loop;
    RowList flight, direction[ART_DIRECTIONS], held, tension, impact, away;
} CharacterArt;
typedef struct {
    CharacterName name;
    int palette, steps, reserve;
    RowList frames;
    bool keep;
    int32_t drift[2];
} CharacterEffect;

enum { NORMAL_STRIKES = 14 };
typedef struct {
    int wave, level, volume, plays, pitch; /* pitch: half tones above the recording */
    double play[PLAYS_MOST][2]; /* seconds: when, and how long */
} SoundLayer;
typedef struct {
    CharacterName name;
    int game;                   /* the game's own event, or -1 */
    int any_count, any[ANY_MOST];
    int layers;
    bool plain;
    SoundLayer layer[LAYERS_MOST];
} CharacterSound;
typedef struct {
    CharacterName file;
    SoulSound sound;
} CharacterWave;

typedef struct {
    CharacterName name, title;
    int32_t v[MOVE_VALUES];
} CharacterMove;
typedef enum { TABLE_HIGH_PUNCH, TABLE_LOW_PUNCH, TABLE_LOW_KICK, TABLE_HIGH_KICK, TABLES, TABLE_RUN = TABLES, TABLE_STICK, TABLE_RELEASE, TABLES_ALL } CommandTable;
enum { TOKENS_IN_COMMAND = 6 };
typedef struct {
    int move, table, window;
    uint16_t mask, held;
    uint8_t count, right[TOKENS_IN_COMMAND], left[TOKENS_IN_COMMAND]; /* the newest first */
} CharacterCommand;
typedef struct {
    uint8_t button, within, rate, strike, when;
    bool last;
    uint16_t hit, recover;
    int then, wait; /* then: an option, or -1 */
} ComboOption;
enum { VOICES_OF_PLAYER = 12 };
#define WALK_UNIT (65536.0 / 24) /* of the game, for one dot in a step */
enum { LOOK_OWN, LOOK_STOCK, LOOK_EMPTY };
/* Commands of the game's own that he can keep, by a bit each. */
enum { KEEP_SPINE_RIP, KEEP_POLAR_BLAST, KEEP_FREEZE_ON_CONTACT, KEEP_ICE_CLONE, KEEP_ICE_BLAST, KEEPS };

typedef struct Character {
    CharacterName id, name;
    CharacterPicture sprite[SPRITES_MOST], picture[PICTURES_MOST];
    CharacterPalette palette[PALETTES_MOST];
    CharacterToken token[TOKENS_MOST];
    CharacterRow row[ROWS_MOST];
    CharacterAnimation animation[ANIMATIONS_MOST];
    CharacterArt art[ARTS_MOST];
    CharacterEffect effect[EFFECTS_MOST];
    CharacterSound sound[SOUNDS_MOST];
    CharacterWave wave[WAVES_MOST];
    CharacterMove move[MOVES_MOST];
    CharacterCommand command[COMMANDS_MOST];
    ComboOption option[OPTIONS_MOST];
    CharacterName shot_name[SHOTS_MOST], reaction_name[REACTIONS_MOST];
    int32_t shot[SHOTS_MOST][SHOT_VALUES], reaction[REACTIONS_MOST];
    unsigned sprites, pictures, palettes, tokens, rows, animations, arts, effects, sounds, waves, moves, commands, options, shots, reactions;
    int body_colors; /* with 0 */
    uint16_t body_color[BODY_COLORS];
    int voice[VOICES_OF_PLAYER], throw_sound[THROW_STAGES], combo[2], knockback_damage, run_rate, stance_rate;
    int walk_speed[2], walk_rate[2]; /* forward and back: as the game counts it, and steps for each picture; 0 for the game's own */
    int16_t strike[NORMAL_STRIKES][4]; /* how far his own blows reach, or 0 wide */
    int ground;           /* how far his place lies above the ground in the package */
    unsigned keeps;       /* KEEP_* */
    int needs[POWERS];    /* the power whose place in the order counts instead, or -1 */
    int icon_look[POWERS];
    uint8_t icon[POWERS][ICON_SIDE * ICON_SIDE][3];
    char help[POWERS][HELP_SIZE]; /* "=": the game's own; else lines end with / and parts with | */
    Clothes clothes;
    struct {
        int time, fade;
        unsigned colors;
        uint32_t color[PULSE_COLORS];
    } overdrive;
    bool puffing;
    int32_t puffs[SOUL_VALUES];
    SoulBook book;
} Character;

/* NULL and a reason if anything in the package is wrong. */
Character *character_open(const char *path, char error[SOUL_REASON]);
void character_close(Character *c);
int character_animation(const Character *c, const char *name); /* or -1 */

/* The states of the player that an animation of that name takes, with their
 * places in the two tables of his file. */
typedef struct {
    const char *name;
    uint8_t table, slot;
} StateSlot;
extern const StateSlot state_slots[]; /* ends with a NULL name */

/* Every step of a program and what hangs on it. */
typedef void (*StepVisit)(void *context, SoulStep *step);
void character_steps(Character *c, int first, StepVisit visit, void *context);
#endif
