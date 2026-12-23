#include "action_calls.h"
#include "encounter_pose.h"

extern byte *decode_buffer;
extern int *field_802C1A00[], *field_802E82A0[];

void bridge_swap_encounter_parts(void)
{
    /* Keep the two distinct temporaries in the original copy-out registers. */
    register int tmp __asm__("$5");
    register int other __asm__("$4");
    byte *scratch = decode_buffer;
    int *first, *second;

    __builtin_memcpy(scratch, &prison_bridge_boss_pose[9], sizeof(EncounterPose));
    __builtin_memcpy(&prison_bridge_boss_pose[9], &prison_bridge_boss_pose[31], sizeof(EncounterPose));
    __builtin_memcpy(&prison_bridge_boss_pose[31], scratch, sizeof(EncounterPose));
    first = field_802C1A00[0];
    second = field_802E82A0[0];
    tmp = first[9];
    first[9] = first[31];
    first[31] = tmp;
    other = second[9];
    second[9] = second[31];
    second[31] = other;
}
