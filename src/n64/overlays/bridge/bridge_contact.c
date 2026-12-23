#include "action_calls.h"
#include "encounter_pose.h"
#include "contact_bounds.h"
extern byte D_802F220C;
extern int bridge_802F1E64;
extern Controller *bridge_802F2228;
extern Actor *field_802C1900;
extern Actor *field_802C19C8;
extern void sfx_play_panned(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern signed char sfx_pan_at_fixed_x(int x);
extern void bridge_boss_light_hit(void);
extern void bridge_boss_heavy_hit(void);

#define SCALE(v) ((int)((u32)(v) << 7) >> 9)

int bridge_process_pose_strike(short *box)
{
    Actor *saved;
    int result, second, sound;

    g_player_controller->opponent_actor = player_actor;
    g_player_controller->opponent = g_current_controller;
    if (bridge_802F2228->action == 0x503)
        return 0x4000;
    second = 0;
    saved = field_802C1900;
    field_802C1900 = field_802C19C8;
    result = strike_overlaps_encounter_region(box, SCALE(field_801AE460[2].x) - 20,
                           SCALE(field_801AE460[1].x) - 30, SCALE(field_801AE460[1].y), 0);
    field_802C1900 = saved;
    if (result == 0x4000) {
        second = 1;
        field_802C1900 = field_802C19C8;
        result = strike_overlaps_encounter_region(box, SCALE(field_801AE460[0].x) + 40,
                               SCALE(field_801AE460[0].x), SCALE(field_801AE460[0].y), 0);
        field_802C1900 = saved;
        if (result == 0x4000)
            return 0x4000;
    }
    if ((short)bridge_802F2228->health <= 0)
        goto play;
    switch (g_player_controller->action) {
    case 0x101:
        D_802F220C = 1;
    play:
        sound = random_permille(500) == 0x8000 ? 3 : 4;
        sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(field_802C19C8->x));
        break;
    case 0x105:
    case 0x10B:
    case 0x10C:
    case 0x10E:
    case 0x200:
    case 0x201:
        if (second)
            install_action(bridge_802F2228, bridge_boss_heavy_hit);
        else
            install_action(bridge_802F2228, bridge_boss_light_hit);
        break;
    default:
        D_802F220C = 1;
    }
    bridge_802F1E64 = 0;
    sfx_stop_descriptor(0x21C);
    return 0x8000;
}
