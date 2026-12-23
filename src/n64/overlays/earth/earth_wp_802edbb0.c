#include "stage_sound.h"
#include "actors.h"
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern signed char sfx_pan_from_view(void);
extern int wess_tag_status(int);
extern void wess_queue_tag_update(int value, void *record);

typedef struct {
    int field0;
    byte field4, field5;
    byte pad6[0x12];
} Record;

void earth_track_monk_sound(void)
{
    Record rec;

    rec.field0 = 0;
    sfx_play_tagged(0xD8, 0x21, sfx_pan_from_view(), &rec);
    while (wess_tag_status(0x21) == 3) {
        rec.field5 = sfx_pan_from_view();
        wess_queue_tag_update(0x21, &rec);
        controller_wait(2);
    }
    controller_exit_current();
}
