#include "action_calls.h"

/* Separate restore tails and matching PS1 loop boundaries. Only the
 * waits and one local clear survive here. Frame sizes are observed,
 * with no PS1 graphics types inferred for the unused N64 storage. */
void func_80061F44(void)
{
    byte scratch[0x28];

    for (;;)
        controller_wait(2);
}

void func_80061F6C(void)
{
    struct {
        byte unknown[0x28];
        short triple[3];
        byte rest[0x12];
    } scratch;

    controller_wait(30);
    scratch.triple[0] = scratch.triple[1] = scratch.triple[2] = 0;
    for (;;)
        controller_wait(2);
}

/* A closed jump to its own entry. No yield, no demonstrated caller. */
void func_80061FA8(void)
{
    for (;;) {}
}
