#include "action_calls.h"
#include "bridge_state.h"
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
