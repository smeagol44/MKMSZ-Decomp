#include "action_calls.h"
#include "fire.h"
#include "scene_floor.h"
#include "scene_playback.h"

extern SceneFloor *scene_floors;

extern signed char sfx_pan_at_world_x(int);

#define ABS(d) ((d) < 0 ? -(d) : (d))
#define FLOOR scene_floors[id]
#define OBJECT scene_objects[index]

void fire_run_bobbing_platform(void)
{
    StageSound sound;
    int distance;
    short slot;
    int step;
    int phase;
    int id;
    int *offset;
    short *objects;
    int block;
    int baseY, i;
    int index, x;

    id = g_current_controller->arg0;
    offset = (int *)g_current_controller->records;
    objects = (short *)g_current_controller->args[0];
    block = g_current_controller->args[2];
    slot = g_current_controller->args[3];
    controller_wait(12);
    sfx_play_tagged(0x17B, slot + 0x20, 0, &sound.trigger);
    sound.trigger.level = 0;
    wess_queue_tag_update(slot + 0x20, &sound);
    phase = *offset;
    step = g_current_controller->args[1];
    baseY = FLOOR.y;
    for (i = 0; (index = objects[i]) != -1; i++)
        OBJECT.origin_y = OBJECT.transform[SCENE_Y];
    for (;;) {
        phase += step;
        *offset += step;
        if (*offset < -0x500 || *offset > -0x200) {
            step = -step;
            *offset += step;
            phase += step;
        }
        for (i = 0; (index = objects[i]) != -1; i++)
            OBJECT.transform[SCENE_Y] = OBJECT.origin_y + *offset;
        x = FLOOR.x;
        distance = ABS(x - (player_actor->x >> 8));
        distance >>= 4;
        if (distance > 127)
            distance = 127;
        distance = 127 - distance;
        sound.trigger.pan = sfx_pan_at_world_x(x);
        sound.trigger.level = distance;
        wess_queue_tag_update(slot + 0x20, &sound);
        FLOOR.y = phase + baseY;
        scene_blocks[block].y = FLOOR.y + 0x3F;
        FLOOR.step = step;
        FLOOR.flags |= 0x77;
        controller_wait(2);
    }
}
