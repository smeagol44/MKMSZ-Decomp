#include "action_calls.h"
#include "stage_sound.h"

typedef struct {
    int x, y;
    byte pad8[0x8C];
    int flags;
    byte pad98[0x1C];
    int step;
} Floor;
typedef struct {
    byte pad0[0x10];
    int initialY;
    byte pad14[0x1C];
    int y;
    byte pad34[0x14];
} Region;
typedef struct {
    int x, y;
    byte pad8[0x34];
} Record3C;
extern Floor *field_800C2568;
extern Region *field_80111FF8;
extern Record3C *field_802E729C;
extern signed char func_800650EC(int);

#define ABS(d) ((d) < 0 ? -(d) : (d))
#define FLOOR field_800C2568[id]
#define REGION field_80111FF8[index]

void func_802EDA64(void)
{
    StageSound sound;
    int distance;
    short slot;
    int step;
    int phase;
    int id;
    int *offset;
    short *regions;
    int record;
    int baseY, i;
    int index, x;

    id = g_current_controller->arg0;
    offset = (int *)g_current_controller->records;
    regions = (short *)g_current_controller->args[0];
    record = g_current_controller->args[2];
    slot = g_current_controller->args[3];
    controller_wait(12);
    sfx_play_tagged(0x17B, slot + 0x20, 0, &sound.trigger);
    sound.trigger.level = 0;
    wess_queue_tag_update(slot + 0x20, &sound);
    phase = *offset;
    step = g_current_controller->args[1];
    baseY = FLOOR.y;
    for (i = 0; (index = regions[i]) != -1; i++)
        REGION.initialY = REGION.y;
    for (;;) {
        phase += step;
        *offset += step;
        if (*offset < -0x500 || *offset > -0x200) {
            step = -step;
            *offset += step;
            phase += step;
        }
        for (i = 0; (index = regions[i]) != -1; i++)
            REGION.y = REGION.initialY + *offset;
        x = FLOOR.x;
        distance = ABS(x - (player_actor->x >> 8));
        distance >>= 4;
        if (distance > 127)
            distance = 127;
        distance = 127 - distance;
        sound.trigger.pan = func_800650EC(x);
        sound.trigger.level = distance;
        wess_queue_tag_update(slot + 0x20, &sound);
        FLOOR.y = phase + baseY;
        field_802E729C[record].y = FLOOR.y + 0x3F;
        FLOOR.step = step;
        FLOOR.flags |= 0x77;
        controller_wait(2);
    }
}
