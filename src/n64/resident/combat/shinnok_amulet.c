#include "actors.h"
#include "inventory.h"

extern void controller_wait(int);
extern short difficulty;
extern u16 amulet_window[];
extern u16 pickup_state;
extern u16 view_limits_locked;
extern u16 amulet_flag;
extern int view_scale;
extern int trigger_window_x_mode;
extern int gameplay_hold;
extern u32 saved_entry_count;
extern Process saved_entries[];
extern void controller_remove_masked(u16, u16);
extern void pickup_action(void);
extern void actor_apply_normal_palette(void);
extern void fighter_play_landing_sound(void);
extern void animation_repeat_get_up_phase(u16, u16);
extern void continue_amulet_take(void);
extern void func_8007CB84(Process *, Process);

void shinnok_amulet(void)
{
    int i = 0;
    short take = 0;
    /* GCC 2.7.2 allocation constraints only. See tools/rtl.py for the ablation. */
    register short taken __asm__("$17");
    Actor *actor = g_current_controller->actor;
    int limit = amulet_window[difficulty];
    Controller *c;
    do {
        register Actor *player __asm__("$6") = g_player_controller->actor;
        register int ax __asm__("$4") = actor->x;
        register int px __asm__("$5") = player->x;
        int dx = (int)((u32)px - ax);
        if (dx < 0) dx = (int)((u32)ax - px);
        if ((((*g_player_controller->input & 2) != 0) & (dx < 0x6E00)) &&
            player_floor_test() == 0x4000)
            take = 1;
        i++;
        controller_wait(1);
    } while ((i < limit) & !(taken = take));

    if (taken == 1) {
        controller_remove_masked(0x51, 0xFFFF);
        view_scale = 0x200;
        pickup_state = 0x30C;
        view_limits_locked = 0;
        trigger_window_x_mode = 0;
        g_player_controller->request = 0x16;
        install_action(g_player_controller, pickup_action);
        amulet_flag = 1;
        /* This direct award does not test the insertion result. */
        inventory_insert(ITEM_AMULET);
        g_current_controller->freeze_count = 0;
        g_current_controller->actor->flags |= 0x100;
        actor_apply_normal_palette();
        fighter_play_landing_sound();
        animation_repeat_get_up_phase(3, 1);
        controller_wait(4);
        gameplay_hold = taken;
        c = g_current_controller;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
        /* Reload after writing the saved-entry array. */
        {
            Controller *resume = g_current_controller;
            resume->saved_entry = continue_amulet_take;
            resume->saved = resume->sp = (byte *)resume + 0x620;
            resume->entry = continue_amulet_take;
            func_8007CB84(&resume->entry, continue_amulet_take);
        }
    }
}
