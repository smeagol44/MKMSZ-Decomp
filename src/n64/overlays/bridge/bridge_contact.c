#include "action_calls.h"
#include "encounter_pose.h"
#include "contact_bounds.h"
extern byte D_802F220C;
extern int bridge_802F1E64;
extern Controller *bridge_boss;
extern Actor *encounter_actor;
extern Actor *bridge_boss_actor;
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
    if (bridge_boss->action == 0x503)
        return 0x4000;
    second = 0;
    saved = encounter_actor;
    encounter_actor = bridge_boss_actor;
    result = strike_overlaps_encounter_region(box, SCALE(bridge_boss_pose[2].x) - 20,
                           SCALE(bridge_boss_pose[1].x) - 30, SCALE(bridge_boss_pose[1].y), 0);
    encounter_actor = saved;
    if (result == 0x4000) {
        second = 1;
        encounter_actor = bridge_boss_actor;
        result = strike_overlaps_encounter_region(box, SCALE(bridge_boss_pose[0].x) + 40,
                               SCALE(bridge_boss_pose[0].x), SCALE(bridge_boss_pose[0].y), 0);
        encounter_actor = saved;
        if (result == 0x4000)
            return 0x4000;
    }
    if ((short)bridge_boss->health <= 0)
        goto play;
    switch (g_player_controller->action) {
    case 0x101:
        D_802F220C = 1;
    play:
        sound = random_permille(500) == 0x8000 ? 3 : 4;
        sfx_play_panned(sound, 0, sfx_pan_at_fixed_x(bridge_boss_actor->x));
        break;
    case 0x105:
    case 0x10B:
    case 0x10C:
    case 0x10E:
    case 0x200:
    case 0x201:
        if (second)
            install_action(bridge_boss, bridge_boss_heavy_hit);
        else
            install_action(bridge_boss, bridge_boss_light_hit);
        break;
    default:
        D_802F220C = 1;
    }
    bridge_802F1E64 = 0;
    sfx_stop_descriptor(0x21C);
    return 0x8000;
}
