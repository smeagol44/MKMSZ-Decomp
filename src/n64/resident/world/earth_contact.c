#include "action_calls.h"
#include "contact_bounds.h"
#include "encounter_pose.h"

extern short field_800ED938;
extern Controller *field_800C11CC, *earth_controller_reload;
extern Actor *field_802C1900;
extern void sfx_play_panned(int, int, int);
extern signed char sfx_pan_at_fixed_x(int);
extern void earth_boss_apply_damage(int), earth_boss_light_hit(void), earth_boss_heavy_hit_still(void);
extern void earth_check_throw_window(void), earth_boss_heavy_hit(void);

#define SOUND() \
    sound = random_permille(500) == 0x8000 ? 3 : 4; \
    sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(field_802C1900->x))

#define DIRECT() \
    earth_boss_apply_damage(1); \
    SOUND(); \
    second = 0xB0; \
    if (random_permille(500) == 0x8000) second = 0xAF; \
    sfx_play_panned(second, 6, sfx_pan_at_fixed_x(field_802C1900->x))

/* Both switch helpers break out of the case when they handle the action. */
#define CHECK_700() \
    if (field_800C11CC->action == 0x700) { \
        SOUND(); \
        if (field_8010BCA0->frame == 5) \
            install_action(field_800C11CC, earth_check_throw_window); \
        break; \
    }

#define CONTACT(entry) \
    if ((field_800C11CC->action == 0x503) | (field_800C11CC->action == 0x300)) { \
        DIRECT(); \
        break; \
    } \
    install_action(field_800C11CC, entry)

int earth_process_pose_strike(short *rect)
{
    int sound, second;

    g_player_controller->opponent_actor = player_actor;
    g_player_controller->opponent = g_current_controller;
    if (strike_overlaps_encounter_region(rect, -10, -10, (int)((u32)field_8010BCA0[1].y * 0xE0) >> 9, 20) == 0x4000)
        return 0x4000;
    if (field_800ED938 && ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215)))
        return 0x4000;
    if ((short)field_800C11CC->health <= 0 || field_800ED938) {
        SOUND();
        return 0x8000;
    }
    if (field_800C11CC->action == 0x300) {
        DIRECT();
        return 0x8000;
    }

    switch (g_player_controller->action) {
    case 0x10E:
        CONTACT(earth_boss_light_hit);
        break;
    case 0x105:
        CONTACT(earth_boss_light_hit);
        break;
    case 0x103:
        CONTACT(earth_boss_light_hit);
        break;
    case 0x10C:
        CHECK_700();
        CONTACT(earth_boss_light_hit);
        break;
    case 0x10B:
        CHECK_700();
        CONTACT(earth_boss_heavy_hit_still);
        break;
    case 0x201:
        CHECK_700();
        /* Case 0x201 reloads 800C11CC at 80066D9C. */
        install_action(earth_controller_reload, earth_boss_heavy_hit);
        break;
    case 0x200:
        CHECK_700();
        install_action(field_800C11CC, earth_boss_heavy_hit);
        break;
    case 0x10D:
    case 0x101:
        SOUND();
        earth_boss_apply_damage(1);
        break;
    default:
        return 0x4000;
    }
    return 0x8000;
}
