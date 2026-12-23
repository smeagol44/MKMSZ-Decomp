#include "action_calls.h"
#include "trigger_switch.h"

/* Same particle inputs as wind_event.c and wind_c.c. */
typedef struct {
    byte pad0[0x44];
    int threshold, capacity, x, y, z;
    byte pad58[0x28];
} Particle;

extern int gust_active, gust_ticks;
extern byte field_800B19D8[];
extern short field_802F6870;
/* First two slots of field_802F6878. Keep direct reloads on each update. */
extern int wind_802F6878, field_802F687C;
extern int field_802F6878[4], field_802F69C4, field_802F69E0[16];
extern Particle wind_source_1, wind_source_2, wind_source_3;
extern Particle wind_source_4, wind_source_5, wind_source_6;
extern int palette_new(byte *, short, short);
extern Trigger *scene_trigger;
extern int scene_trigger_count;

#define PLACE(record) { \
    record.x = scene_trigger[index].x; \
    record.y = scene_trigger[index].y; \
    record.z = scene_trigger[index].z; \
    record.threshold = 7; \
}

void wind_place_nearby_trigger_sources(void)
{
    int count = 0;
    int i, n, dx;
    int index;
    register u32 tick __asm__("$23");

    field_802F69C4 = palette_new(field_800B19D8, 0x100, 0);
    if (field_802F69C4 < 0)
        controller_exit_current();
    for (i = 15; i >= 0; i--)
        field_802F69E0[i] = 0;
    /* Initial phase comes from the resumed context. */
    __asm__("" : "=r"(tick));
    for (;;) {
        if (field_802F6870) {
            controller_wait(60);
            continue;
        }
        if (!(tick & 3)) {
            n = 0;
            i = 0;
            if (scene_trigger_count > 0) do {
                if (scene_trigger[i].flags & 0x400) {
                    dx = scene_trigger[i].x - (player_actor->x >> 8);
                    if (dx < 0)
                        dx = (player_actor->x >> 8) - scene_trigger[i].x;
                    if (dx < 2000)
                        field_802F6878[n++] = i;
                    if (n >= 4)
                        break;
                }
            } while (++i < scene_trigger_count);
            count = n;
            if (count < 4)
                field_802F6878[count] = -1;
        }
        if (gust_active && gust_ticks > 150) {
            if (count > 0) {
                index = wind_802F6878;
                PLACE(wind_source_1);
                PLACE(wind_source_2);
                PLACE(wind_source_3);
                if (count > 1) {
                    index = field_802F687C;
                    PLACE(wind_source_4);
                    PLACE(wind_source_5);
                    PLACE(wind_source_6);
                }
            }
        } else {
            wind_source_1.threshold = 0;
            wind_source_2.threshold = 0;
            wind_source_3.threshold = 0;
            wind_source_4.threshold = 0;
            wind_source_5.threshold = 0;
            wind_source_6.threshold = 0;
        }
        {
            /* Keep a0 ready before the increment in the wait delay slot. */
            register int delay __asm__("$4") = 4;
            __asm__("" : : "r"(delay));
            tick++;
            controller_wait(delay);
        }
    }
}
