#include "action_calls.h"
#include "encounter_pose.h"
#include "restart.h"
extern Controller *field_800C11CC;
extern EncounterRegion D_800A4C80;
extern void earth_player_throw_reaction(void);
extern void earth_boss_run(void);
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void earth_check_throw_window(void)
{
    byte *stream = g_current_controller->stream;
    int done = 0;
    int frame;
    u32 word;
    field_8010BCA0->frame = 0x13;
    do {
        frame = encounter_pose_step_forward();
        if ((!done & (frame >= 20)) && frame < 23 && earth_test_pose_region(&D_800A4C80) == 0x8000) {
            done = 1;
            g_player_controller->args[6] = 0;
            g_player_controller->saved_entry = earth_player_throw_reaction;
            actor_install_reaction((int)earth_player_throw_reaction, g_player_controller);
        }
        controller_wait(2);
        word = *(u32 *)(stream + 4);
    } while (frame < (int)SWAP32(word) - 1);
    field_800C11CC->args[0] = 10;
    RESUME_WITH_TARGET(earth_boss_run);
}
