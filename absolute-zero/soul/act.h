#ifndef AZ_ACT_H
#define AZ_ACT_H
/* The native runtime of imported characters: it carries out the programs of
 * their moves inside the running game. A process of the game that belongs to
 * one of them runs a few fixed instructions that ask act_next for the next
 * call into the game; everything between two such calls happens here. The
 * place in a program and all that it remembers lie in the process's own
 * stack and in native notes owned by the stage, so
 * nothing is lost when the game ends a process, and the same state always
 * goes on in the same way. */
#include "forms.h"
#include "extension.h"
#include "pools.h"

enum { MOVES_MOST = 12, COMMANDS_MOST = 16, SHOTS_MOST = 12, REACTIONS_MOST = 6, ARTS_MOST = 16, EFFECTS_MOST = 16, ANIMATIONS_MOST = 160, SOUNDS_MOST = 48 };

/* Private to the move runtime. Values shared by processes are plain
 * host fields, included in the stage's comparisons and rewind state.
 * References into the game still use its address and slot identities. */
enum { KEPT_TEXTURES = 8 };
typedef struct {
    int slot;
    Word address, size;
    bool busy;
} KeptTexture;
typedef struct {
    int32_t alive[MOVES_MOST], stamp[MOVES_MOST]; /* projectile live, cooldown start */
    int32_t punch, held, struck, leap, carry, stricken, shield;
    int32_t after[6], vanished, ice_left;
    int32_t rope_owner, rope_enemy, rope_pending, rope_drawn, rope_tension;
    int32_t outcome, beat, target, pulse_left, pulse_beat, pulse_at;
    int32_t puff_wait, puff_burst, floor, sway, sway_about;
    KeptTexture pool[KEPT_TEXTURES];
} ActNotes;
ActNotes *act_notes(Machine *s);
void act_press_punch(Machine *s, ActNotes *notes);
void act_request(Machine *s, PoolKind kind);

/* Places are offsets in the fighter's file, or addresses in allocated data. */
typedef struct {
    Word at;
    int frames; /* of its first phase */
} CastAnimation;
typedef struct {
    Word palette, entry; /* entry: a word with the place of the first script, as the game wants it */
    Word flight, impact, tension, held, away, direction[ART_DIRECTIONS];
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
/* Flag on a sound operand in a local animation script, never in the package. */
enum { QUIET_STRIDE = 0x10000 };
typedef struct {
    int32_t v[MOVE_VALUES];
    bool moves, passes; /* its program has such steps */
    Word gate;          /* the instruction that tells the experience it needs */
} CastMove;
/* One line in a table of commands: what has to be held beside its button, and
 * the line after it. */
typedef struct {
    int move;
    Word held, next;
} CastCommand;
enum { PULSE_COLORS = 8, GRAB_KINDS = 32, THROW_STAGES = 3 };
typedef struct Cast {
    CastMove move[MOVES_MOST];
    CastCommand command[COMMANDS_MOST];
    int32_t shot[SHOTS_MOST][SHOT_VALUES];
    CastArt art[ARTS_MOST];
    CastEffect effect[EFFECTS_MOST];
    CastAnimation animation[ANIMATIONS_MOST];
    CastSound sound[SOUNDS_MOST];
    int32_t reaction[REACTIONS_MOST]; /* places in `book` */
    unsigned moves, commands, shots, arts, effects, animations, sounds, reactions;
    SoulStep *book;
    int32_t puffs[SOUL_VALUES]; /* PUFFS_* */
    bool puffing;
    int grab;                      /* the move with a throw in the air, or -1 */
    Word grab_roots[GRAB_KINDS];   /* of the enemies' files, by the kind of the actor */
    int throw_sound[THROW_STAGES]; /* the usual throw: he reaches, throws, lets go; or -1 */
    struct {
        int time, fade; /* 60 in a second; steps from one color to the next */
        unsigned colors; /* 0: he has none */
        uint32_t color[PULSE_COLORS];
    } overdrive;
    Word combo[2];
    Word attacks[4]; /* HP, LP, LK, HK in command table order */
    Word run_table, release_table; /* commands for the press of Run and the release of High Punch; or 0 */
    Word stick_table;              /* and for a direction */
} Cast;

/* The starts of its processes and functions. */
typedef enum {
    ACT_MOVE, ACT_TEST, ACT_TRANSFER, ACT_SHOT, ACT_REACTION, ACT_EFFECT, ACT_MARKER, ACT_HELD, ACT_BLINK, ACT_VANISH, ACT_AFTERIMAGE,
    ACT_QUAKE, ACT_JUMP, ACT_PULSE, ACT_PULSE_TEST, ACT_RUN, ACT_STICK, ACT_PUNCH, ACT_LETGO, ACT_BLOCK, ACT_GRAB, ACT_GRABBED, ACT_RELEASED, ACT_SHIELD, ACT_SAY, ACT_FLIGHT, ACT_DRIVE, ACTS
} ActKind;
enum { ACT_EACH = 16 }; /* the starts of one kind */
/* Shared entry points are executable, at their original PCs. No
 * per-character data or state lives with the dispatch instructions. */
enum { ACT_DISPATCH = 0x610200, ACT_STARTS = 0x60, ACT_SIZE = ACT_STARTS + 8 * ACTS * ACT_EACH };
ActKind act_kind(Machine *s, Word pc);
Word act_start(ActKind kind, unsigned index);
void act_code(uint8_t out[ACT_SIZE], bool independent);

/* The places in the game that need the character beside his own processes. */
enum { ACT_HOOKS = 9 };
unsigned act_hooks(const Cast *cast, ExtensionHook *hooks);
/* False: go on with the game's own instruction. */
bool act_service(Machine *s, Word pc, const Cast *cast);

enum { STRIKE_PLACE = SOUL_VALUES - 1 }; /* in a strike's values: its record's address */
#endif
