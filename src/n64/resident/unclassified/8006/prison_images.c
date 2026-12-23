#include "action_calls.h"
#include "stage_sound.h"

struct Img;
extern int field_8009A8DC, field_802C1010;
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern void queue_texture_frame(byte *);
extern void index_texture_frames(struct Img **);
extern signed char sfx_pan_at_fixed_x(int);
extern void wess_stop_tag(int);

void prison_bridge_boss_animate_texture(void)
{
    struct Img *frames[3];
    StageSound sound;
    short i;

    index_texture_frames(frames);
    if (field_802C1900->field78 == 0x20) {
        for (;;) {
            if (field_802C1010) {
                for (i = 0; i < 3; i++) {
                    queue_texture_frame((byte *)frames[i]);
                    controller_wait(2);
                }
                field_802C1010 = 0;
            } else {
                controller_wait(2);
            }
        }
    }
    while (field_802C1900->z) controller_wait(2);
    sound.trigger.flags = 0;
    sfx_play_tagged(0x12F, 0x31, sfx_pan_at_fixed_x(field_802C1900->x), &sound.trigger);
    while (field_8009A8DC && *(short *)&field_800C11DC->field654) {
        for (i = 0; i < 3; i++) {
            queue_texture_frame((byte *)frames[i]);
            controller_wait(2);
        }
        sound.trigger.pan = sfx_pan_at_fixed_x(field_802C1900->x);
        wess_queue_tag_update(0x31, &sound);
    }
    wess_stop_tag(0x31);
    controller_exit_current();
}
