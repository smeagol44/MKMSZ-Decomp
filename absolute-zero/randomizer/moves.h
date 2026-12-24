#ifndef AZ_MOVES_H
#define AZ_MOVES_H
/* Other ways to control the player, each on its own: automatic turning and
 * running, attacks and special moves from one button and a direction, and
 * jumping with the kick buttons. They sit where the game's own code reads
 * its input, so every move stays the game's. */
#include "extension.h"

typedef struct {
    bool turn, attack, specials, jump, run;
} Moves;
enum { MOVE_HOOKS = 32 };
/* The places that these choices need, at most MOVE_HOOKS. */
unsigned moves_hooks(const Moves *moves, ExtensionHook *hooks);
/* The service at one of them. */
bool moves_service(Machine *s, Word pc, const Moves *moves);
#endif
