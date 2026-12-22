#include "trigger_switch.h"

extern int field_8009FBF0;
extern byte field_800B12A0[];
extern short field_800C11F8, field_801AE4C0;
extern u16 field_800C2406, g_stage_selector;
extern byte field_802F18C0[];
extern u32 stage_awards;
extern int random_uniform(unsigned int n);
extern int random_spread(int limit);
extern void stage_reload_with_fade(void), pickup_action(void), controller_wait(int);
extern void func_8005EF5C(int, byte *, int, int, int, int);
extern void func_80064C18(int slot, int arg, int value);
/* Five consecutive halfword stores. Grouping the last four reproduces
 * their scheduling. The original array boundaries are unknown. */
extern short fire_802F18C4, fire_802F18C6[4];
extern u16 fire_802F18F0;
extern short fire_802F1900;
extern int fire_802F191C;

/* Direct call at 802EE5F0 in Fire. */
void fire_dispatch_trigger_event(Trigger *p)
{
    /* The 0x48 frame has no accesses between the last outgoing word
     * at +0x14 and saved s0 at +0x38. The gap's original use is unknown. */
    byte unused[0x20];
    int n;
    switch (TRIGGER_SUBTYPE(p->flags)) {
    case 0:
        field_8009FBF0 = 1;
        break;
    case 1:
        field_800C2406 = 7;
        if (stage_awards == 7) {
            fire_802F191C = 1;
            p->active = 0;
        }
        break;
    case 2:
        g_current_controller->arg0 = 0;
        g_stage_selector = 5;
        field_800C11F8 = 1;
        field_801AE4C0 = g_player_controller->field654;
        stage_reload_with_fade();
        install_action(g_player_controller, pickup_action);
        p->active = 0;
        break;
    case 3:
        fire_802F18C4 = p->field1C;
        fire_802F18C6[0] = p->field20;
        fire_802F18C6[1] = p->field24;
        fire_802F18C6[2] = p->field28;
        fire_802F18C6[3] = p->field2C;
        break;
    case 4:
        fire_802F1900 = 1;
        if (!(++fire_802F18F0 & 3) && random_uniform(128) >= 70u) {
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
            func_80064C18(0x145, 0, 0x40);
            func_8005EF5C(3, field_800B12A0, player_actor->x + ((u32)random_spread(32) << 8),
                          player_actor->y - ((u32)random_uniform(16) << 8), player_actor->layer - 1, n);
        }
        if (!(fire_802F18F0 & 7) && g_player_controller->field654 &&
            !(g_player_controller->field6BC & 0x4000) && !--g_player_controller->field654) {
            install_action(g_player_controller, pickup_action);
            controller_wait(1000);
        }
        break;
    case 5:
        *(short *)field_802F18C0 = 1;
        break;
    case 6:
        field_8009FBF0 = -1;
        break;
    }
}
