/* Wind: trigger watchers. */
#include "stage_sound.h"
#include "actors.h"
#include "scene_trigger.h"
#include "action_calls.h"
#include "event_region.h"

extern void controller_wait(int);
extern void scene_advance_frame(int);
extern void wess_queue_tag_update(int value, void *record);
extern Trigger *scene_trigger;
extern signed char wind_802F60A0;
extern short D_802F6074[];
typedef struct {
    int field0;
    signed char volume;
    byte pad5[0x13];
} SoundRecord;
extern short wind_dust_alpha;
extern int random_uniform(int);
extern signed char sfx_pan_at_world_x(int);
typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x14];
} Region;
extern int trigger_window_fade_step;
extern int gust_strength;
extern int gust_ticks;
typedef struct { byte pad0[0x6D0]; int field6D0; } Stage729C;
extern Stage729C *scene_blocks;
extern short field_802F5C30[];
extern byte field_802F69A8[];
extern void camera_shake_unit_amplitude(void);
extern void wess_play_tagged_event_with_params(int, int, int);
/* Same 0xB8 record stride as wind_c.c. */
typedef struct { int x, y, z; byte padC[0xAC]; } RecordB8;
extern RecordB8 *scene_floors;
extern void wind_activate_trigger_37_with_sound(void);
extern void wind_run_avalanche(void);
extern short g_stage_selector;
extern u32 stage_awards;
/* Seven tables of five pairs. The first table supplies the sentinel. */
typedef struct { short index, arg; } RegionPair;
extern RegionPair field_802F5F60[];
extern RegionPair field_802F5F74[];
extern RegionPair field_802F5F88[];
extern RegionPair field_802F5F9C[];
extern RegionPair field_802F5FB0[];
extern RegionPair field_802F5FC4[];
extern RegionPair field_802F5FD8[];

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
                sfx_stop_descriptor(0x79);
                playing = 0;
            } else if (vol > 0 && !playing) {
                sfx_play_tagged(0x79, 0xF, 0, &rec);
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
                sfx_play_tagged(0x79, 0xF, 0, &rec);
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

void wind_start_avalanche(void)
{
    int unused[36];
    byte buf[0x18];
    int *p;
    int saved, i, j, step;

    scene_trigger[64].active = 0;
    *(int *)&g_current_controller->actor = 2;
    g_current_controller->args[6] = 6;
    controller_clone_alloc(0x15, camera_shake_unit_amplitude);
    gust_strength = 0x30000;
    gust_ticks = 0x1C2;
    *(int *)buf = 0x100;
    buf[11] = 1;
    wess_play_tagged_event_with_params(0x216, 1, (int)buf);
    sfx_play_tagged(0x6C, 0xC, 0, field_802F69A8);
    gameplay_sfx_wrapper(0x6A, 0, 0x40);
    controller_wait(0x3C);
    scene_blocks->field6D0 += 0x200;
    scene_trigger[62].active = 0;
    p = &trigger_window_fade_step;
    saved = *p;
    *p = 0x100;
    for (i = 0; i < 30; i++) {
        for (j = 0; field_802F5C30[j] != -1; j++)
            scene_advance_frame(field_802F5C30[j]);
        controller_wait(2);
    }
    step = 0x10;
    for (i = 0; i < 45; i++) {
        for (j = 0; field_802F5C30[j] != -1; j++)
            scene_objects[field_802F5C30[j]].y += step;
        step += 4;
        controller_wait(2);
    }
    trigger_window_fade_step = saved;
    controller_exit_current();
}

void wind_activate_trigger_37_with_sound(void)
{
    int i, r;

    for (i = 0; i < 0x80; i++) {
        wind_dust_alpha = i;
        if (i == 40)
            scene_trigger[37].active = 1;
        if (!(i & 0xF))
            gameplay_sfx_wrapper(random_uniform(2) + 0x6F, 0, 0x40);
        controller_wait(4);
    }
    for (;;) {
        if (((player_actor->x >> 8) - scene_trigger[37].x < 0 ?
             scene_trigger[37].x - (player_actor->x >> 8) :
             (player_actor->x >> 8) - scene_trigger[37].x) < 0x5DC) {
            r = random_uniform(2);
            gameplay_sfx_wrapper(r + 0x6F, 0, sfx_pan_at_world_x(scene_trigger[37].x));
        }
        controller_wait(30);
    }
}

void wind_restore_selector_triggers(void)
{
    int i;

    if (g_stage_selector >= 8) {
        for (i = 0; field_802F5F60[i].index != -1; i++) {
            scene_objects[field_802F5F60[i].index].y += 32000;
            scene_objects[field_802F5F74[i].index].y += 32000;
            scene_objects[field_802F5F88[i].index].y += 32000;
            scene_objects[field_802F5F9C[i].index].y += 32000;
            scene_objects[field_802F5FB0[i].index].y += 32000;
            scene_objects[field_802F5FC4[i].index].y += 32000;
            scene_objects[field_802F5FD8[i].index].y += 32000;
        }
        scene_floors[42].y += 32000;
        scene_floors[43].y += 32000;
        scene_floors[44].y += 32000;
        scene_floors[45].y += 32000;
        scene_floors[46].y += 32000;
        scene_floors[47].y += 32000;
        scene_floors[48].y += 32000;
        return;
    }
    if (stage_awards & 1) {
        scene_trigger[42].active = 0;
        controller_clone_alloc(0x15, wind_activate_trigger_37_with_sound);
    }
    if ((u32)((u16)g_stage_selector - 5) < 4U) {
        g_current_controller->args[6] = (u32)&scene_trigger[11];
        controller_clone_alloc(0x15, wind_run_avalanche);
        scene_trigger[11].active = 0;
    }
}
