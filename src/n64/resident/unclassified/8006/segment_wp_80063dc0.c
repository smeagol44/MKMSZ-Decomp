#include "actors.h"
typedef struct {
    int x, y, field8, width, height, active, flags;
    byte pad1C[0x20];
} Trigger;
extern Trigger *scene_trigger;
extern int scene_trigger_count;

int trigger_point_is_free(int x, int y)
{
    int i;
    x >>= 8;
    y >>= 8;
    for (i = 0; i < scene_trigger_count; i++) {
        if ((scene_trigger[i].flags & 0x1000) && scene_trigger[i].y >= y
            && y >= scene_trigger[i].y - scene_trigger[i].height
            && x >= scene_trigger[i].x - (scene_trigger[i].width >> 1)
            && x <= scene_trigger[i].x + (scene_trigger[i].width >> 1))
            return 0;
    }
    return 1;
}
