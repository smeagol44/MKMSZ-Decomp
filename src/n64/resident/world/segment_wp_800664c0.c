#include "action_calls.h"
#include "earth_regions.h"
#include "encounter_pose.h"

extern EncounterPose *earth_boss_pose;
extern int earth_boss_active;
extern short D_800C114E;
extern Controller *earth_boss;
extern Actor *encounter_actor;
extern void earth_boss_lift_reaction(void);

#define ABS(x) ((x) < 0 ? -(x) : (x))
/* Scale pose 1 Y by 224/256 and truncate to whole units before
 * adding it to actor Y. Preserve the low word of each operation. */
#define SCALED_Y(y) ((u32)((int)((u32)(y) * 0xE0) >> 8) << 8)
#define LIFT scene_objects[D_800C114E]

int earth_check_boss_lift_contact(void)
{
    if (earth_boss_active) {
        if (ABS((encounter_actor->x >> 8) - LIFT.x) < 166 &&
            LIFT.y > ((int)(SCALED_Y(earth_boss_pose[1].y) + encounter_actor->y) >> 8) - 20) {
            install_action(earth_boss, earth_boss_lift_reaction);
            return 1;
        }
        return 0;
    }
    return 0;
}
