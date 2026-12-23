/* Bridge: moving parts of the stage. */
#include "actors.h"
#include "bridge_state.h"
#include "action_calls.h"

typedef struct {
    byte pad[0x2114];
    int field2114;
    byte pad2118[0x8C];
    int field21A4;
    byte pad21A8[0xB4];
    int field225C;
} Field800C2568;
extern Field800C2568 *scene_floors;
extern void controller_exit_current(void);
extern void scene_advance_frame(int);

void bridge_lower_floor_with_object(void)
{
    int i;
    gameplay_sfx_wrapper(0x207, 0, 0x40);
    for (i = 0; i < scene_objects[552].frame_count; i++) {
        scene_advance_frame(0x228);
        D_802E729C->field1A4 += 8;
        controller_wait(2);
    }
    D_802E729C->field1A4 += 0xA0;
    controller_exit_current();
}

void bridge_place_lowered_floor(void)
{
    scene_objects[678].y += 0xAE;
    scene_objects[679].y += 0xAE;
    scene_floors->field2114 += 0xAE;
    scene_floors->field21A4 = 0x800;
    scene_floors->field225C = 0x800;
    D_802E729C->fieldCAC += 0xAE;
    controller_exit_current();
}
