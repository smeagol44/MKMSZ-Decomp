#include "action_calls.h"
#include "fire.h"
#include "scene_playback.h"

extern int scene_advance_frame(int id), scene_advance_from_source(int id, int other);

#define OBJECT(table) scene_objects[table[i]]
#define INIT(table) \
    for (i = 0; table[i] != -1; i++) { \
        OBJECT(table).frame_index = 1; \
        OBJECT(table).origin_x = OBJECT(table).transform[SCENE_X]; \
        OBJECT(table).origin_y = OBJECT(table).transform[SCENE_Y]; \
        OBJECT(table).origin_z = OBJECT(table).transform[SCENE_Z]; \
    }

void fire_animate_jets_and_rods(void)
{
    int i;

    INIT(fire_jet_objects)
    INIT(fire_rod_objects)
    for (;;) {
        g_current_controller->arg0 = 0xDEAF;
        g_current_controller->records = (struct Pickup *)0xDEAF;
        g_current_controller->args[0] = 0xDEAF;
        g_current_controller->args[1] = 0xDEAF;
        scene_advance_frame(0x5A);
        scene_advance_frame(0x88);
        for (i = 1; fire_jet_objects[i] != -1; i++)
            scene_advance_from_source(fire_jet_objects[i], 0x5A);
        for (i = 1; fire_rod_objects[i] != -1; i++)
            scene_advance_from_source(fire_rod_objects[i], 0x88);
        controller_wait(2);
    }
}
