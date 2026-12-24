#include "moves.h"

unsigned moves_hooks(const Moves *moves, ExtensionHook *hooks)
{
    (void)moves;
    (void)hooks;
    return 0;
}

bool moves_service(Machine *s, Word pc, const Moves *moves)
{
    (void)s;
    (void)pc;
    (void)moves;
    return false;
}
