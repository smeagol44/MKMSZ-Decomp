#ifndef AZ_ACT_H
#define AZ_ACT_H
/* The native runtime of imported characters: it carries out the programs of
 * their moves inside the running game. A process of the game that belongs to
 * one of them runs a few fixed instructions that ask act_next for the next
 * call into the game; everything between two such calls happens here. The
 * place in a program and all that it remembers lie in the process's own
 * stack and in the notes at the start of the character's part of memory, so
 * nothing is lost when the game ends a process, and the same state always
 * goes on in the same way. */
#include "moves.h"
#include <byward/machine.h>

/* The character's part of the game's memory: past the console's own, where
 * the game never looks by itself (guest.h). */
enum { CAST_AT = 0x610000, CAST_END = 0x6bf000, CAST_STACK = 0x6c0000, CAST_VA = (int)0x80610000 };
enum { MOVES_MOST = 12, SHOTS_MOST = 8, REACTIONS_MOST = 7, ARTS_MOST = 16, EFFECTS_MOST = 16, ANIMATIONS_MOST = 160, SOUNDS_MOST = 48 };

/* Places are offsets in the fighter's file, or addresses in the part above. */
typedef struct {
    Word at;
    int frames; /* of its first phase */
} CastAnimation;
typedef struct {
    Word palette, entry; /* entry: a word with the place of the first script, as the game wants it */
    Word flight, impact, tension, held, direction[ART_DIRECTIONS];
    int width, height, impact_steps, tension_steps, tension_width, held_frames;
} CastArt;
typedef struct {
    Word script, palette;
    int width, height, steps, reserve;
    int32_t drift_x, drift_y;
    bool keep; /* its place in the texture memory between two uses */
} CastEffect;
typedef struct {
    uint8_t count;
    bool plain; /* with the event's own loudness */
    uint16_t event[4];
} CastSound;
typedef struct {
    int32_t v[MOVE_VALUES];
    bool moves, passes, steers; /* its program has such steps */
    Word gate;                  /* the instruction that tells the experience it needs */
    int selector;               /* in the game's table of actions */
} CastMove;
enum { PULSE_COLORS = 8 };
typedef struct Cast {
    CastMove move[MOVES_MOST];
    int32_t shot[SHOTS_MOST][SHOT_VALUES];
    CastArt art[ARTS_MOST];
    CastEffect effect[EFFECTS_MOST];
    CastAnimation animation[ANIMATIONS_MOST];
    CastSound sound[SOUNDS_MOST];
    int32_t reaction[REACTIONS_MOST]; /* places in `book` */
    unsigned moves, shots, arts, effects, animations, sounds, reactions;
    SoulStep *book;
    int32_t puffs[8];  /* PUFFS_* */
    int grab;          /* the move with a throw in the air, or -1 */
    int grab_sound, throw_sound, release_sound; /* of the usual throw, or -1 */
    Word grab_roots[32]; /* of the enemies' files, by the kind of the actor */
    struct {
        int steps, fade, colors; /* steps: 60 in a second; 0: he has none */
        uint32_t color[PULSE_COLORS];
    } overdrive;
    Word own_run; /* a command for Block and Run beside it */
    Word strikes; /* where the strike records lie, for strikes by their place in the book */
} Cast;

/* The starts of its processes and functions: 8 bytes for each. */
typedef enum {
    ACT_MOVE, ACT_TEST, ACT_TRANSFER, ACT_SHOT, ACT_REACTION, ACT_EFFECT, ACT_MARKER, ACT_HELD, ACT_BLINK, ACT_VANISH, ACT_AFTERIMAGE,
    ACT_QUAKE, ACT_JUMP, ACT_PULSE, ACT_PULSE_TEST, ACT_HIT, ACT_RUN, ACT_PUNCH, ACT_LETGO, ACT_BLOCK, ACT_GRAB, ACT_GRABBED,
    ACT_RELEASED, ACT_THROW_SOUND, ACT_FRAMES, ACT_ROPE_DRAW, ACTS
} ActKind;
enum { ACT_EACH = 16 }; /* the starts of one kind */
/* Where the parts lie in the character's memory. */
enum { ACT_NOTES = 0x200, ACT_CODE = ACT_NOTES, ACT_STARTS = ACT_NOTES + 0x40, ACT_DATA = ACT_STARTS + 8 * ACTS * ACT_EACH };
Word act_start(ActKind kind, unsigned index);
Word act_hook(void); /* the one place that act_next serves */
/* The notes, the fixed instructions and the starts: ACT_DATA bytes. */
void act_code(uint8_t *out);
void act_next(Machine *s, const Cast *cast);

/* Which records the last press of High Punch belongs to, for held moves. */
enum { STRIKE_PLACE = SOUL_VALUES - 1 }; /* in a strike's values: its record's address */
#endif
