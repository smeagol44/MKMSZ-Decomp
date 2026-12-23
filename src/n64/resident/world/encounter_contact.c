#include "action_calls.h"
#include "contact_bounds.h"
#include "encounter_pose.h"

extern int D_800BF280, field_800EEB84, field_802C0CE8;
extern int stage_id, bridge_802F1E64;
extern short field_800C11BE, field_802C1AB0, field_802E8298;
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern void sfx_play_panned(int, int, int), sfx_stop_descriptor(int);
extern signed char sfx_pan_at_fixed_x(int);
extern void prison_bridge_boss_apply_damage(int);
extern void prison_bridge_boss_light_hit(void), prison_bridge_boss_medium_hit(void), prison_bridge_boss_heavy_hit(void);

#define SCALE(value) ((int)((u32)(value) * 0x70) >> 9)
#define SOUND() \
    sound = random_permille(500) == 0x8000 ? 3 : 4; \
    sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(field_802C1900->x))

#define TIMED_RESPONSE() \
    if (field_800C11DC->action == 0x701) { \
        SOUND(); \
    } else { \
        reset = 1; \
    } \
    if ((int)((u32)field_802C0CE8 - D_800BF280) < 100) { \
        install_action(field_800C11DC, prison_bridge_boss_light_hit); \
    } else { \
        field_800C11BE = 0; \
        install_action(field_800C11DC, prison_bridge_boss_medium_hit); \
    }

#define RESPONSE() \
    if (field_800C11DC->action == 0x700) { \
        SOUND(); \
    } else if ((field_800C11DC->action == 0x503) | (field_800C11DC->action == 0x300)) { \
        prison_bridge_boss_apply_damage(1); \
        SOUND(); \
        second = 0xB0; \
        if (random_permille(500) == 0x8000) second = 0xAF; \
        sfx_play_panned(second, 6, sfx_pan_at_fixed_x(field_802C1900->x)); \
    } else { \
        reset = 1; \
        install_action(field_800C11DC, prison_bridge_boss_heavy_hit); \
    }

int encounter_process_pose_strike(short *rect)
{
    int sound, second;
    short reset;

    g_player_controller->opponent_actor = player_actor;
    g_player_controller->opponent = g_current_controller;
    reset = 0;
    if (field_802C1900->z == 0) {
        if (strike_overlaps_encounter_region(rect, SCALE(field_802ECD70[12].x), SCALE(field_802ECD70[6].x),
                          SCALE(field_802ECD70[1].y), 0) == 0x4000)
            goto failed;
        if ((short)field_800C11DC->health <= 0)
            goto sound_only;

        /* Keep separate cases for the stock switch comparisons. */
        switch (g_player_controller->action) {
        case 0x10D:
            SOUND();
            prison_bridge_boss_apply_damage(1);
            break;
        case 0x105:
            TIMED_RESPONSE();
            break;
        case 0x10E:
            TIMED_RESPONSE();
            break;
        case 0x101:
            if (field_800C11DC->action == 0x701) {
                SOUND();
                break;
            }
            if (field_802C1AB0 != -1 && ((int)((u32)field_802C0CE8 - field_800EEB84) < 20 || !field_802C1AB0)) {
                field_802C1AB0++;
            } else {
                field_802C1AB0 = -1;
                reset = 1;
                install_action(field_800C11DC, prison_bridge_boss_light_hit);
                break;
            }
            field_800EEB84 = field_802C0CE8;
            reset = 1;
            if (field_802C1AB0 >= 4) {
                field_802C1AB0 = 0;
                if (!field_800C11BE) {
                    field_800C11BE = -1;
                    install_action(field_800C11DC, prison_bridge_boss_heavy_hit);
                } else {
                    install_action(field_800C11DC, prison_bridge_boss_light_hit);
                }
            } else if (!field_802E8298) {
                install_action(field_800C11DC, prison_bridge_boss_medium_hit);
            } else {
                install_action(field_800C11DC, prison_bridge_boss_light_hit);
            }
            break;
        case 0x103:
            TIMED_RESPONSE();
            break;
        case 0x10C:
            RESPONSE();
            break;
        case 0x10B:
            RESPONSE();
            break;
        case 0x200:
            if (field_800C11DC->action == 0x700) {
                SOUND();
            } else {
                reset = 1;
                install_action(field_800C11DC, prison_bridge_boss_heavy_hit);
            }
            break;
        case 0x201:
            if (field_800C11DC->action == 0x700) {
sound_only:
                SOUND();
            } else {
                reset = 1;
                install_action(field_800C11DC, prison_bridge_boss_heavy_hit);
            }
            break;
        default:
            return 0x4000;
        }
    } else {
failed:
        return 0x4000;
    }
    if (stage_id == 8) {
        if (reset) {
            bridge_802F1E64 = 0;
            sfx_stop_descriptor(0x211);
        }
    }
    return 0x8000;
}
