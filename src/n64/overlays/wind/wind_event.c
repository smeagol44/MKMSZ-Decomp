#include "action_calls.h"
#include "matrix_ops.h"
#include "trigger_switch.h"
#include "event_region.h"
#include "stage_sound.h"

/* A single word. Keep the same shared int declaration as stage_triggers.c.
 * The member access schedules its store before the three stack halfwords. */
typedef struct { int value; } TriggerFlag;

/* 0x3C-byte wall entries, distinct from the scene triggers. */
typedef struct {
    byte pad0[0x14];
    int active;
    byte pad18[0x24];
} Wall;

/* Same setup records as wind_c.c. */
typedef struct {
    byte pad0[0x44];
    int threshold, capacity, x, y, z;
    byte pad58[0x28];
} Particle;

/* Only the mask and byte 11 are consumed by 0x100 setup. */
typedef struct {
    int mask;
    byte pad4[7];
    byte fieldB;
    byte padC[8];
} Setup;

extern int *D_800BF378;
extern signed char D_800EED7A, D_802C11B0, D_802ECE28;
extern int gust_active, backdrop_hidden, view_divisor_default, trigger_window_y_mode;
extern short stage_reload_pending, saved_player_health;
extern u16 usable_key_mask;
extern int view_position[3];
extern int field_802F60A4, field_802F60A8;
extern void stage_reload_with_fade(void);
extern void sfx_stop_all(void);
extern void transform_install_rotation(void *);
extern void wess_play_tagged_event_with_params(int, int, int);
extern void wind_start_avalanche(void), wind_run_avalanche(void), wind_activate_trigger_37_with_sound(void);
extern void pickup_presentation_spawn(void);
extern Trigger *scene_trigger;
extern short g_stage_selector;
extern u32 stage_awards;
extern int view_divisor;
extern Transform view_matrix;
extern signed char wind_802F60A0;
extern void wind_drop_platform(void);
extern Wall *scene_blocks;
extern short field_802F5FEC[], wind_player_lifted, field_802F6870;
extern int field_802F62E8;
extern Particle wind_source_1, wind_source_2, wind_source_3;
extern byte field_802F6990[20], field_802F69A8[20], field_802F69C8[20];

#define ABS(x) ((x) < 0 ? -(x) : (x))
#define X_VELOCITY_COPY(a) ((a)->saved_velocity_x)

void wind_dispatch_trigger_event(Trigger *p)
{
    short angles[3];
    Setup msg;
    /* The same working word holds the vertical impulse, sound distance
     * and horizontal displacement in separate arms. */
    int i, amount, scale, volume, position;
    Actor *air, *actor, *player;

    switch (TRIGGER_SUBTYPE(p->flags)) {
    case 0:
        backdrop_hidden = 1;
        break;
    case 2:
        player_actor->flags |= 0x20;
        ((TriggerFlag *)&trigger_window_y_mode)->value = 1;
        angles[0] = angles[1] = angles[2] = 0;
        g_stage_selector = 9;
        stage_reload_pending = 1;
        saved_player_health = g_player_controller->health;
        stage_reload_with_fade();
        break;
    case 3:
        angles[0] = angles[1] = angles[2] = 0;
        transform_rotation_xyz(angles, &view_matrix);
        transform_install_rotation(&view_matrix);
        stage_view_mode = 2;
        view_scale = 0x320;
        view_divisor = 0x190;
        view_divisor_default = 0x190;
        sfx_stop_all();
        msg.mask = 0x100;
        msg.fieldB = 1;
        wess_play_tagged_event_with_params(0x217, 1, (int)&msg);
        g_player_controller->actor->path_position = 0x22000;
        g_player_controller->actor->previous_path_position = 0x22000;
        g_player_controller->actor->x = g_player_controller->actor->previous_x =
            (u32)scene_trigger[p->arg0].x << 8;
        g_player_controller->actor->y = g_player_controller->actor->previous_y =
            (u32)scene_trigger[p->arg0].y << 8;
        g_player_controller->actor->z = g_player_controller->actor->previous_z =
            (u32)scene_trigger[p->arg0].z << 8;
        break;
    case 4:
        g_current_controller->args[6] = p->arg0;
        g_current_controller->args[7] = (u32)p;
        controller_clone_alloc(0x15, wind_drop_platform);
        p->active = 0;
        break;
    case 5:
        g_current_controller->args[6] = (u32)p;
        controller_clone_alloc(0x15, wind_run_avalanche);
        p->active = 0;
        break;
    case 6:
        if (g_player_controller->action != 0x50A) {
            g_player_controller->in_updraft = 1;
            air = g_player_controller->actor;
            amount = p->arg0;
            if (air->acceleration_y && !air->path_id && gust_active && !(*g_player_controller->input & 0x4000))
                air->velocity_y = amount;
        }
        break;
    case 7:
        if (p->arg3 > 0) {
            if (p->y < p->arg2) {
                p->arg3 = 0;
            } else {
                p->y -= 12;
                for (i = 0; field_802F5FEC[i] > 0; i++)
                    scene_objects[field_802F5FEC[i]].y -= 12;
            }
        } else if (p->arg3 < 0) {
            if (p->y > p->arg1) {
                p->arg3 = 0;
            } else {
                p->y += 12;
                for (i = 0; field_802F5FEC[i] > 0; i++)
                    scene_objects[field_802F5FEC[i]].y += 12;
            }
        }
        scene_trigger[p->arg4].y = p->y;
        break;
    case 10:
        D_800BF378 = (int *)p;
        break;
    case 11:
        scene_trigger[p->arg0].arg3 = -1;
        break;
    case 12:
        scene_trigger[p->arg0].arg3 = 1;
        break;
    case 13:
        /* Both action comparisons run. Preserve the phase delta and the
         * fallback when the action passes but the motion test fails. */
        g_player_controller->in_updraft = 1;
        actor = g_player_controller->actor;
        amount = p->arg0;
        amount -= actor->velocity_y;
        if ((g_player_controller->action != 0x502) & (g_player_controller->action != 0x50A)) {
            if (actor->acceleration_y && !actor->path_id && !(*g_player_controller->input & 0x4000))
                actor->velocity_y += amount;
            else
                g_player_controller->actor->velocity_y = 0x30000;
        }
        break;
    case 14:
        p->active = 0;
        controller_clone_alloc(0x15, wind_start_avalanche);
        break;
    case 15:
        field_802F60A4 = 1;
        break;
    case 16:
        field_802F60A8 = 1;
        break;
    case 19:
        usable_key_mask |= 1;
        if (stage_awards & 1) {
            controller_clone_alloc(0x15, wind_activate_trigger_37_with_sound);
            p->active = 0;
        }
        break;
    case 20:
        angles[0] = angles[1] = angles[2] = 0;
        transform_rotation_xyz(angles, &view_matrix);
        transform_install_rotation(&view_matrix);
        view_divisor = 0xC8;
        view_divisor_default = 0xC8;
        stage_view_mode = 2;
        view_scale = 0x200;
        sfx_stop_all();
        msg.mask = 0x100;
        msg.fieldB = 1;
        wess_play_tagged_event_with_params(0x216, 1, (int)&msg);
        g_player_controller->actor->x = g_player_controller->actor->previous_x =
            (u32)scene_trigger[p->arg0].x << 8;
        g_player_controller->actor->y = g_player_controller->actor->previous_y =
            (u32)scene_trigger[p->arg0].y << 8;
        g_player_controller->actor->z = g_player_controller->actor->previous_z =
            (u32)scene_trigger[p->arg0].z << 8;
        break;
    case 21:
        angles[0] = angles[1] = angles[2] = 0;
        transform_rotation_xyz(angles, &view_matrix);
        transform_install_rotation(&view_matrix);
        scale = p->arg1;
        view_position[0] = g_player_controller->actor->x = g_player_controller->actor->previous_x =
            (u32)scene_trigger[p->arg0].x << 8;
        view_scale = view_scale_default = scale;
        g_player_controller->actor->z = g_player_controller->actor->previous_z =
            (u32)scene_trigger[p->arg0].z << 8;
        scene_blocks[57].active = 1;
        break;
    case 22:
        /* The second divide reloads width after the byte store. */
        amount = ABS(p->x + (p->width >> 1) - (player_actor->x >> 8));
        volume = (u32)amount << 8;
        field_802F69A8[4] = ((u32)(volume / p->width) * 45) >> 7;
        field_802F6990[4] = ((u32)(volume / p->width) * 15) >> 5;
        wess_queue_tag_update(12, field_802F69A8);
        wess_queue_tag_update(13, field_802F6990);
        break;
    case 23:
        amount = p->width - ABS(p->x - (player_actor->x >> 8));
        field_802F69C8[4] = ((u32)((int)((u32)amount << 8) / p->width) * 45) >> 7;
        wess_queue_tag_update(14, field_802F69C8);
        break;
    case 24:
        /* Assign the selector from the trigger in each accepted arm. */
        switch (p->arg0) {
        case 2:
            if (g_stage_selector < 2) {
                g_stage_selector = p->arg0;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
            }
            break;
        case 4:
            if ((stage_awards & 1) && g_stage_selector < 4) {
                g_stage_selector = p->arg0;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
            }
            break;
        case 6:
            if (wind_802F60A0 && g_stage_selector < 6) {
                g_stage_selector = p->arg0;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
            }
            break;
        case 7:
            if ((stage_awards & 7) == 7 && g_stage_selector < 7) {
                g_stage_selector = p->arg0;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
            }
            break;
        }
        break;
    case 25:
        field_802F6870 = 1;
        wind_source_1.x = p->x;
        wind_source_1.y = p->y;
        wind_source_1.z = p->z;
        wind_source_1.threshold = 7;
        wind_source_2.x = p->x;
        wind_source_2.y = p->y;
        wind_source_2.z = p->z;
        wind_source_2.threshold = 7;
        wind_source_3.x = p->x;
        wind_source_3.y = p->y;
        wind_source_3.z = p->z;
        wind_source_3.threshold = 7;
        break;
    case 26:
        if (g_player_controller->action != 0x50A) {
            g_player_controller->in_updraft = 1;
            air = g_player_controller->actor;
            amount = p->arg0;
            if (air->acceleration_y && !(*g_player_controller->input & 0x4000))
                air->velocity_y = amount;
        }
        break;
    case 27:
        usable_key_mask |= 2;
        break;
    case 28:
        usable_key_mask |= 4;
        break;
    case 29:
        if (g_stage_selector < 8) {
            field_802F62E8 = 0;
            g_stage_selector = 8;
            controller_clone_alloc(0x15, pickup_presentation_spawn);
        }
        break;
    case 64:
        if (g_player_controller->action == 0x302 && D_800EED7A) {
            D_802ECE28 = -1;
            player_actor->x = (u32)(p->x + 0xC4) << 8;
            p->active = 0;
        }
        break;
    case 65:
        if (g_player_controller->action == 0x302 && D_800EED7A) {
            D_802ECE28 = 1;
            player_actor->x = (u32)(p->x - 0xC4) << 8;
            p->active = 0;
        }
        break;
    case 66:
        if (D_800EED7A && !D_802C11B0) {
            g_player_controller->actor->acceleration_y = 0x7851;
            g_player_controller->actor->velocity_x = 0;
            player = player_actor;
            X_VELOCITY_COPY(g_player_controller->actor) = 0;
            position = player->y;
            wind_player_lifted = 1;
            if ((position >> 8) > p->y - ((p->height >> 1) + (p->height >> 2)))
                g_player_controller->actor->velocity_y = -0x150000;
            player_actor->x = (u32)p->x << 8;
        }
        break;
    case 67:
        /* Retain the individual multiply and shifts. GCC then reloads
         * the player separately in each branch, as it does for case 68. */
        if (D_800EED7A && !D_802C11B0) {
            amount = ABS(p->x + (p->width >> 1) - (player_actor->x >> 8)) >> 1;
            amount = 0x400 - amount;
            if (amount < 0)
                amount = 0;
            amount *= 0x1600;
            amount >>= 10;
            amount <<= 8;
            if (amount > 0x100000) {
                player_actor->velocity_x = 0x180000;
                X_VELOCITY_COPY(player_actor) = 0x180000;
            } else {
                player_actor->x += (amount >> 8) + (amount >> 7);
            }
        }
        break;
    case 68:
        if (D_800EED7A && !D_802C11B0) {
            amount = ABS(p->x - (p->width >> 1) - (player_actor->x >> 8)) >> 1;
            amount = 0x400 - amount;
            if (amount < 0)
                amount = 0;
            amount *= 0x1600;
            amount >>= 10;
            amount <<= 8;
            if (amount > 0x100000) {
                player_actor->velocity_x = -0x180000;
                X_VELOCITY_COPY(player_actor) = -0x180000;
            } else {
                player_actor->x -= (amount >> 8) + (amount >> 7);
            }
        }
        break;
    }
}
