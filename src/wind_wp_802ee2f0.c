#include "actors.h"
#include "scene_trigger.h"
extern void controller_wait(int);
extern void scene_advance_frame(int);
extern void func_80064D78(int);
extern void func_80064EC8(int, int, int, void *);
extern void wess_queue_tag_update(int value, void *record);
extern Trigger *scene_trigger;
extern signed char wind_802F60A0;
extern short D_802F6074[];

typedef struct {
    int field0;
    signed char volume;
    byte pad5[0x13];
} SoundRecord;

void wind_update_trigger_sound(void)
{
    SoundRecord rec;
    int active = 0;
    int counter = 0;
    int timer = 0x1E;
    int playing = 0;
    int vol;
    int i;

    for (;;) {
        if (active) {
            vol = (player_actor->x >> 8) - scene_trigger[30].x;
            if (vol < 0)
                vol = scene_trigger[30].x - (player_actor->x >> 8);
            vol = 0x7F - (vol >> 5);
            if (scene_trigger[30].y < (player_actor->y >> 8) - 100)
                vol = 0;
            if (vol <= 0 && playing) {
                func_80064D78(0x79);
                playing = 0;
            } else if (vol > 0 && !playing) {
                func_80064EC8(0x79, 0xF, 0, &rec);
                playing = 1;
                rec.volume = vol;
                wess_queue_tag_update(0xF, &rec);
            } else if (vol > 0) {
                rec.volume = vol;
                wess_queue_tag_update(0xF, &rec);
            }
            if (counter++ >= 0x10)
                counter = 1;
            for (i = 0; D_802F6074[i] != -1; i++)
                scene_advance_frame(D_802F6074[i]);
        }
        controller_wait(2);
        if (wind_802F60A0) {
            scene_trigger[29].active = 1;
            if (!playing) {
                func_80064EC8(0x79, 0xF, 0, &rec);
                playing = 1;
            }
            active = 1;
        }
        if (!active)
            continue;
        if (timer > 0 && --timer == 0)
            scene_trigger[30].active = 1;
    }
}
