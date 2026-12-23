#include "trigger_switch.h"
#include "fire.h"

extern int backdrop_hidden;
extern byte field_800B12A0[];
extern short stage_reload_pending, saved_player_health;
extern u16 usable_key_mask, g_stage_selector;
extern u32 stage_awards;
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern void stage_reload_with_fade(void), pickup_action(void), controller_wait(int);
extern void effect_create_actor(int, byte *, int, int, int, int);
extern void sfx_play_panned(int slot, int arg, int value);
/* Direct call at 802EE5F0 in Fire. */
void fire_dispatch_trigger_event(Trigger *p)
{
    /* The 0x48 frame has no accesses between the last outgoing word
     * at +0x14 and saved s0 at +0x38. The gap's original use is unknown. */
    byte unused[0x20];
    int n;
    switch (TRIGGER_SUBTYPE(p->flags)) {
    case 0:
        backdrop_hidden = 1;
        break;
    case 1:
        usable_key_mask = 7;
        if (stage_awards == 7) {
            fire_gate_request = 1;
            p->active = 0;
        }
        break;
    case 2:
        g_current_controller->arg0 = 0;
        g_stage_selector = 5;
        stage_reload_pending = 1;
        saved_player_health = g_player_controller->health;
        stage_reload_with_fade();
        install_action(g_player_controller, pickup_action);
        p->active = 0;
        break;
    case 3:
        fire_jet_count = p->arg0;
        fire_jet_triggers[0] = p->arg1;
        fire_jet_triggers[1] = p->arg2;
        fire_jet_triggers[2] = p->arg3;
        fire_jet_triggers[3] = p->arg4;
        break;
    case 4:
        fire_on_hot_floor = 1;
        if (!(++fire_hot_floor_passes & 3) && random_uniform(128) >= 70u) {
            g_current_controller->actor = 0;
            n = random_uniform(21);
            /* Preserve the overlapping tests even though the first
             * branch catches every input with either low bit set. */
            if (n & 3)
                n = 0x30;
            else if (n & 2)
                n = 0x10;
            else
                n = (n & 1) << 5;
            sfx_play_panned(0x145, 0, 0x40);
            effect_create_actor(3, field_800B12A0, player_actor->x + ((u32)random_spread(32) << 8),
                          player_actor->y - ((u32)random_uniform(16) << 8), player_actor->layer - 1, n);
        }
        if (!(fire_hot_floor_passes & 7) && g_player_controller->health &&
            !(g_player_controller->trait_flags & 0x4000) && !--g_player_controller->health) {
            install_action(g_player_controller, pickup_action);
            controller_wait(1000);
        }
        break;
    case 5:
        fire_flame_cycle_enabled = 1;
        break;
    case 6:
        backdrop_hidden = -1;
        break;
    }
}
