#include "frame_camera.h"
#include "action_calls.h"

extern int actor_top_fixed(Actor *a);
extern short field_80111FB8;
extern int field_802F2E60;
extern int field_802F2E6C;
extern int field_802F2E8C;
extern int field_802F2E94;
extern int field_802F2EA0;
extern int field_802F2EA4;
extern void stage_begin_scene_change(int);
extern int angle_sine_q12(int a);
extern int angle_cosine_q12_alt(int a);
extern void water_player_drown(void);

/* Signed comparisons of 32-bit coordinate differences. */
#define DIFFERENCE(a, b) ((int)((u32)(a) - (b)))

static inline int above_threshold(void)
{
    return DIFFERENCE(actor_top_fixed(player_actor), 0x14000) > (int)((u32)field_802F2E8C << 8);
}

static inline void orbit(void)
{
    int radius, timer, target, y, center, px;
    u32 angle;

    field_80111FB8 = 1;
    center = (u32)field_802F2E94 << 8;
    y = (u32)player_actor->y - 0x6C00;
    px = player_actor->x >> 8;
    radius = DIFFERENCE(field_802F2E94, px);
    if (radius < 0)
        radius = DIFFERENCE(px, field_802F2E94);
    angle = field_802F2E94 >= px ? 0x800 : 0;
    install_action(g_player_controller, water_player_drown);
    player_actor->y = y;
    field_802F2EA0 &= ~0x2000;
    field_802F2E60 &= ~0x2000;
    field_802F2E6C &= ~0x2000;

    timer = 0;
    for (;;) {
        field_80111DF0.width = 0x400;
        target = (u32)field_802F2EA4 - (DIFFERENCE(field_802F2EA4, field_802F2E8C) >> 1);
        player_actor->velocity_y = -1;
        y = player_actor->y >> 8;
        player_actor->acceleration_y = 0;
        /* Stock tests both directions in sequence even after the first adjustment. */
        if (y > target)
            y -= 4;
        if (y < target)
            y += 4;
        player_actor->y = (u32)y << 8;
        player_actor->x = ((int)((u32)angle_cosine_q12_alt(angle) * radius) >> 4) + (u32)center;
        player_actor->z = (int)((u32)angle_sine_q12(angle) * radius) >> 4;
        angle += 0x80;

        if (radius < 0x1AC)
            radius += 4;
        if (radius > 0x1AC)
            radius -= 4;
        if ((DIFFERENCE(radius, 0x1AC) < 0
                ? DIFFERENCE(0x1AC, radius) : DIFFERENCE(radius, 0x1AC)) < 4)
            radius = 0x1AC;

        if (timer-- < 0) {
            stage_begin_scene_change(3);
            timer = 5000;
        }
        controller_wait(2);
    }
}

void water_run_player_orbit(void)
{
    int frames;

    for (;;) {
        if ((player_actor->render & 0x800) && above_threshold()) {
            frames = 0;
            while ((player_actor->render & 0x800)
                    && above_threshold()
                    && g_player_controller->health) {
                if (frames >= 7)
                    orbit();
                controller_wait(2);
                frames++;
            }
        }
        controller_wait(2);
    }
}
